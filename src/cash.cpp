#include "cash.h"
#include "core.h"
#include "natives.h"

#include <windows.h>

#include <algorithm>
#include <csetjmp>
#include <cstddef>
#include <cstring>

namespace cash {

namespace {

constexpr uint32_t kKnownBuild = 1794606036u;
constexpr Hash kCurrencyCash = 0x7C407083u;
constexpr Hash kWalletSlot = 0xF8248DC6u;
constexpr Hash kInvRemoveReason = 0x518E5C1Cu;
constexpr Hash kCreditReason = 0xBC9403C8u;

constexpr uintptr_t kRvaInvalidTx        = 0x0AB3CD80u;
constexpr uintptr_t kRvaResolvePed       = 0x0526E340u;
constexpr uintptr_t kRvaGetPedInvComp    = 0x050AB0D0u;
constexpr uintptr_t kRvaInventoryReady   = 0x00129270u;
constexpr uintptr_t kRvaInventoryCash    = 0x00B7CA10u;
constexpr uintptr_t kRvaCreditWallet     = 0x011FC930u;
constexpr uintptr_t kRvaInvRemoveItem    = 0x0114A590u;
constexpr uintptr_t kRvaInvRemoveReqVtbl = 0x066E4B30u;

struct alignas(16) InvRemoveItemRequest {
    void*    vtable{};                  // +0x00 (gameBase + 0x066E4B30)
    uint32_t unk08{0};                  // +0x08
    uint32_t unk0C{0};                  // +0x0C
    uint32_t reason{kInvRemoveReason};  // +0x10 (0x518E5C1C)
    uint8_t  flag14{0};                 // +0x14
    uint8_t  pad15[3]{};                // +0x15
    uint64_t itemGuidLo{};              // +0x18 (itemNode + 0x20)
    uint64_t itemGuidHi{};              // +0x20 (itemNode + 0x28)
    int64_t  quantity{};                // +0x28
    uint32_t itemHash{kCurrencyCash};   // +0x30
    uint32_t pad34{};                   // +0x34
};
static_assert(offsetof(InvRemoveItemRequest, reason)     == 0x10);
static_assert(offsetof(InvRemoveItemRequest, itemGuidLo) == 0x18);
static_assert(offsetof(InvRemoveItemRequest, quantity)   == 0x28);
static_assert(offsetof(InvRemoveItemRequest, itemHash)   == 0x30);
static_assert(sizeof(InvRemoveItemRequest)               == 0x40);

struct Wallet {
    Ped owner{};
    uintptr_t inventory = 0;
    uintptr_t query = 0;
    int64_t balance = -1;
};

struct Pending {
    Wallet wallet{};
    int64_t expected = 0;
    ULONGLONG checkAt = 0;
    ULONGLONG deadline = 0;
    bool automatic = false;
} g_pending;

uint8_t* g_gameBase = nullptr;
uint8_t* g_gameEnd = nullptr;
bool g_ready = false;
bool g_creditReady = false;
bool g_debitReady = false;

thread_local volatile bool t_inSafeOp  = false;
thread_local DWORD   t_safeFault = 0;
thread_local jmp_buf t_safeJmp;

LONG CALLBACK cashVehHandler(PEXCEPTION_POINTERS info) {
    if (!t_inSafeOp) return EXCEPTION_CONTINUE_SEARCH;
    DWORD code = info->ExceptionRecord->ExceptionCode;
    if (code == EXCEPTION_ACCESS_VIOLATION ||
        code == EXCEPTION_ILLEGAL_INSTRUCTION ||
        code == EXCEPTION_INT_DIVIDE_BY_ZERO ||
        code == EXCEPTION_IN_PAGE_ERROR) {
        t_inSafeOp  = false;
        t_safeFault = code;
        longjmp(t_safeJmp, 1);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

bool isReadable(uint64_t addr, size_t len) {
    if (addr < 0x10000 || addr + len < addr) return false;
    MEMORY_BASIC_INFORMATION mbi{};
    for (uint64_t q = addr & ~0xFFFull; q < addr + len; q += 0x1000) {
        if (!VirtualQuery(reinterpret_cast<void*>(q), &mbi, sizeof(mbi))) return false;
        if (mbi.State != MEM_COMMIT) return false;
        if (mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) return false;
        if (!(mbi.Protect & 0xEE)) return false;
    }
    return true;
}

bool safeRead(uint64_t addr, void* out, size_t len) {
    if (!isReadable(addr, len)) return false;
    if (setjmp(t_safeJmp) == 0) {
        t_inSafeOp = true;
        memcpy(out, reinterpret_cast<const void*>(addr), len);
        t_inSafeOp = false;
        return true;
    }
    return false;
}

bool isExecutableRva(uintptr_t rva) {
    if (!g_gameBase || !rva) return false;
    uint8_t* p = g_gameBase + rva;
    if (p < g_gameBase || p >= g_gameEnd) return false;
    MEMORY_BASIC_INFORMATION mbi{};
    if (!VirtualQuery(p, &mbi, sizeof(mbi))) return false;
    if (mbi.State != MEM_COMMIT) return false;
    return (mbi.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) != 0;
}

void disableOnFault(const char* operation) {
    g_ready = false;
    core::log("cash: %s fault (0x%08lX), wallet disabled", operation, t_safeFault);
}

template <size_t Size>
bool matches(uintptr_t rva, const uint8_t (&bytes)[Size]) {
    if (!isExecutableRva(rva) || static_cast<size_t>(g_gameEnd - g_gameBase) < rva + Size) return false;
    uint8_t actual[Size]{};
    return safeRead(reinterpret_cast<uintptr_t>(g_gameBase) + rva, actual, Size) &&
           std::memcmp(actual, bytes, Size) == 0;
}

__attribute__((noinline)) bool readWallet(Wallet& w) {
    if (!g_ready) return false;
    w.owner = N::PLAYER_PED_ID();
    if (!w.owner.valid() || !N::DOES_ENTITY_EXIST(w.owner)) return false;
    alignas(16) const Ped ped = w.owner;
    auto resolve = reinterpret_cast<uintptr_t (*)(const Ped*)>(g_gameBase + kRvaResolvePed);
    auto inventory = reinterpret_cast<uintptr_t (*)(uint32_t)>(g_gameBase + kRvaGetPedInvComp);
    auto ready = reinterpret_cast<uint32_t (*)(uint32_t, uintptr_t)>(g_gameBase + kRvaInventoryReady);
    auto balance = reinterpret_cast<int64_t (*)(uintptr_t)>(g_gameBase + kRvaInventoryCash);
    if (setjmp(t_safeJmp) != 0) {
        disableOnFault("read");
        return false;
    }
    t_inSafeOp = true;
    uintptr_t entity = resolve(&ped);
    uint32_t handle = entity ? *reinterpret_cast<const uint32_t*>(entity + 0x9C) : 0;
    w.inventory = handle ? inventory(handle) : 0;
    if (w.inventory) {
        uint32_t id = *reinterpret_cast<const uint32_t*>(w.inventory + 0x0C);
        uintptr_t storage = *reinterpret_cast<const uintptr_t*>(w.inventory + 0x10);
        if (ready(id, storage)) {
            w.query = *reinterpret_cast<const uintptr_t*>(w.inventory + 0x198);
            w.balance = balance(w.inventory);
        }
    }
    t_inSafeOp = false;
    return w.balance >= 0 && w.balance <= 2000000000LL && isReadable(w.query, sizeof(void*));
}

__attribute__((noinline)) bool credit(const Wallet& w, int64_t amount, uint32_t invalidTx, uint32_t& tx) {
    using Pay = void (*)(uintptr_t, uint32_t*, Hash, int64_t, Hash, const uint8_t*);
    auto pay = reinterpret_cast<Pay>(g_gameBase + kRvaCreditWallet);
    const uint8_t flags = 0;
    if (setjmp(t_safeJmp) != 0) {
        disableOnFault("credit");
        return false;
    }
    t_inSafeOp = true;
    pay(w.query, &tx, kCurrencyCash, amount, kCreditReason, &flags);
    t_inSafeOp = false;
    return tx != invalidTx;
}

__attribute__((noinline)) bool submitRemoveItemByGuidSafe(uintptr_t invPtr,
                                                          uint64_t guidLo,
                                                          uint64_t guidHi,
                                                          int64_t amount,
                                                          uint32_t invalidTx,
                                                          uint32_t& outTxId) {
    outTxId = invalidTx;
    if (!g_gameBase || !invPtr || (!guidLo && !guidHi) || amount <= 0) return false;
    if (!isExecutableRva(kRvaInvRemoveItem)) return false;

    InvRemoveItemRequest req{};
    req.vtable     = g_gameBase + kRvaInvRemoveReqVtbl;
    req.reason     = kInvRemoveReason;
    req.itemGuidLo = guidLo;
    req.itemGuidHi = guidHi;
    req.quantity   = amount;
    req.itemHash   = kCurrencyCash;

    auto removeItemFn = reinterpret_cast<void (*)(void*, uint32_t*, InvRemoveItemRequest*, uint8_t)>(
        g_gameBase + kRvaInvRemoveItem);

    uint32_t tx = invalidTx;
    if (setjmp(t_safeJmp) == 0) {
        t_inSafeOp = true;
        removeItemFn(reinterpret_cast<void*>(invPtr), &tx, &req, 0);
        t_inSafeOp = false;
        outTxId = tx;
        return tx != invalidTx;
    }
    disableOnFault("debit");
    core::log("cash: InvRemoveItem faulted (0x%08lX) guid=0x%llX amount=%lld",
              t_safeFault, static_cast<unsigned long long>(guidLo), static_cast<long long>(amount));
    return false;
}

// Currency type alone also matches the bank and stash.
bool walletGuid(const Wallet& w, uint64_t& lo, uint64_t& hi) {
    const int inv = N::INVENTORY_GET_INVENTORY_ID_FROM_PED(w.owner);
    if (inv < 0) return false;
    alignas(16) uint64_t root[8]{}, id[8]{};
    alignas(16) uint32_t item[32]{};
    if (!N::INVENTORY_GET_GUID_FROM_ITEMID(inv, root, kCurrencyCash, kWalletSlot, id) ||
        !(id[0] || id[1]) || !N::INVENTORY_GET_INVENTORY_ITEM(inv, id, item, FALSE)) return false;
    if (std::memcmp(item, id, 16) != 0 || item[0x10 / 4] != kCurrencyCash ||
        item[0x24 / 4] != kWalletSlot || item[0x30 / 4] != w.balance) return false;
    lo = id[0];
    hi = id[1];
    return true;
}

}  // namespace

void init(uint8_t* gameBase) {
    if (!gameBase || core::gameBuild() != kKnownBuild) return;
    g_gameBase = gameBase;
    auto dos = reinterpret_cast<IMAGE_DOS_HEADER*>(gameBase);
    auto nt = reinterpret_cast<IMAGE_NT_HEADERS64*>(gameBase + dos->e_lfanew);
    if (nt->OptionalHeader.SizeOfImage < kRvaInvalidTx + sizeof(uint32_t)) return;
    g_gameEnd = gameBase + nt->OptionalHeader.SizeOfImage;
    if (!core::registerExceptionHandler(cashVehHandler)) return;

    // GTA VI 1.0.2.1 wallet entry points, checked against Kerosene's wallet.cpp.
    g_ready = matches(kRvaResolvePed, {0x56,0x48,0x83,0xEC,0x20,0xE8,0x86,0x8F,0x1C,0xFB,0x48,0x85}) &&
              matches(kRvaGetPedInvComp, {0x48,0x83,0xEC,0x28,0xE8,0x17,0x00,0x00,0x00,0x48,0x85,0xC0}) &&
              matches(kRvaInventoryReady, {0x48,0x89,0xD0,0x48,0x85,0xD2,0x74,0x0A,0x89,0xCA,0x48,0x89}) &&
              matches(kRvaInventoryCash, {0x48,0x85,0xC9,0x74,0x10,0xBA,0x83,0x70,0x40,0x7C,0x41,0xB8});
    g_creditReady = g_ready && matches(kRvaCreditWallet, {0x4D,0x85,0xC9,0x0F,0x8F,0xA7,0x7E,0xCC,0x01,
                                                        0x8B,0x05,0x41,0x04,0x94,0x09,0x89,0x02,0xC3});
    g_debitReady = g_ready && isExecutableRva(kRvaInvRemoveItem) &&
                   isReadable(reinterpret_cast<uintptr_t>(gameBase) + kRvaInvRemoveReqVtbl, sizeof(void*));
    core::log("cash: wallet read=%d credit=%d debit=%d", g_ready, g_creditReady, g_debitReady);
}

int64_t getCash() {
    Wallet w;
    return readWallet(w) ? w.balance : -1;
}

bool canRefill() {
    return g_ready && g_creditReady && !g_pending.deadline;
}

std::string request(int64_t delta, bool zh, bool automatic) {
    if (N::IS_PLAYER_SWITCH_IN_PROGRESS()) return zh ? "切换主角时无法调整现金" : "Cannot adjust cash during a character switch";
    if (g_pending.deadline) return zh ? "请等待上一笔现金调整完成" : "Wallet update in progress";
    if (!g_ready || (delta > 0 ? !g_creditReady : !g_debitReady))
        return zh ? "当前版本无法调整随身现金" : "Wallet operation unavailable";
    Wallet w;
    if (!readWallet(w)) return zh ? "当前角色的钱包未就绪" : "Wallet not ready";
    if (delta > 0 && w.balance >= kLimit) return zh ? "随身现金已达上限" : "Wallet is full";
    if (delta < 0 && !w.balance) return zh ? "随身现金已为 $0" : "Wallet is empty";
    delta = delta > 0 ? std::min(delta, kLimit - w.balance) : std::max(delta, -w.balance);
    if (!delta) return zh ? "调整金额无效" : "Invalid cash amount";

    uint32_t invalidTx = 0;
    if (!safeRead(reinterpret_cast<uintptr_t>(g_gameBase) + kRvaInvalidTx, &invalidTx, sizeof(invalidTx)))
        return zh ? "无法读取交易状态" : "Transaction state unavailable";
    uint32_t tx = invalidTx;
    bool queued = false;
    if (delta > 0) {
        queued = credit(w, delta, invalidTx, tx);
    } else {
        uint64_t lo = 0, hi = 0;
        if (!walletGuid(w, lo, hi)) return zh ? "无法确认随身现金，已取消扣款" : "Could not verify the wallet item";
        queued = submitRemoveItemByGuidSafe(w.inventory, lo, hi, -delta, invalidTx, tx);
    }
    if (!queued) return zh ? "游戏未接受现金调整" : "Wallet transaction rejected";
    const ULONGLONG now = GetTickCount64();
    g_pending = {w, w.balance + delta, now + 50, now + 2000, automatic};
    core::log("cash: queued %lld -> %lld tx=0x%08X", static_cast<long long>(w.balance),
              static_cast<long long>(g_pending.expected), tx);
    return "";
}

Result tick() {
    if (!g_pending.deadline) return {};
    const ULONGLONG now = GetTickCount64();
    if (now < g_pending.checkAt) return {};
    Wallet w;
    const auto& old = g_pending.wallet;
    const bool switching = N::IS_PLAYER_SWITCH_IN_PROGRESS();
    const bool available = !switching && readWallet(w);
    const bool same = available && w.owner == old.owner && w.inventory == old.inventory && w.query == old.query;
    const bool retryRead = !switching && !available && g_ready && (!w.owner.valid() || w.owner == old.owner);
    if (now < g_pending.deadline && (retryRead || (same && w.balance != g_pending.expected))) {
        g_pending.checkAt = std::min(g_pending.deadline, now + 100);
        return {};
    }
    Result result{true, g_pending.automatic, old.balance, g_pending.expected, same ? w.balance : -1};
    core::log("cash: expected=%lld actual=%lld", static_cast<long long>(result.expected),
              static_cast<long long>(result.actual));
    g_pending = {};
    return result;
}

}  // namespace cash
