#include "cash.h"
#include "core.h"
#include "natives.h"

#include <windows.h>
#include <intrin.h>

#include <algorithm>
#include <csetjmp>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace cash {

namespace {

constexpr uint32_t kKnownBuild   = 1794606036u;
constexpr uint32_t kLibProgram   = 0x08D17348u;
constexpr uint32_t kCheatProgram = 0xC3607FD5u;
constexpr uint32_t kCheatType    = 829u;
constexpr uint32_t kCashBodyOff  = 0x40FF1u;
constexpr uint32_t kCheatCtxOff  = 8u + 576u;
constexpr uint32_t kCtxTypes[2]  = {422u, 14017u};
constexpr uint64_t kHeaderMask   = 0x00FFFFFFFFFFFFFFull;
constexpr uint8_t  kThreadDone   = 2u;
constexpr Hash     kCurrencyCash = 0x7C407083u;

struct FnRef {
    uint32_t offset;
    uint32_t pad;
    uint64_t program;
};

using ScriptCallFn = void (*)(void* thread, FnRef* fn, uint32_t argc, const uint64_t* args, uint64_t* ret, uint32_t retc);

uint8_t* g_gameBase    = nullptr;
uint8_t* g_gameEnd     = nullptr;
uint8_t* g_scriptCall  = nullptr;
uint8_t* g_youngSpace  = nullptr;
uint8_t* g_oldSpace    = nullptr;
int      g_tlsSlot     = -1;
bool     g_vmSuspect   = false;

thread_local bool    t_inSafeOp  = false;
thread_local DWORD   t_safeFault = 0;
thread_local jmp_buf t_safeJmp;
PVOID g_veh = nullptr;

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

uint64_t q64(uint64_t addr) {
    uint64_t v = 0;
    return safeRead(addr, &v, 8) ? v : 0;
}

uint32_t q32(uint64_t addr) {
    uint32_t v = 0;
    return safeRead(addr, &v, 4) ? v : 0;
}

bool inGame(uint64_t p) {
    return g_gameBase && p >= reinterpret_cast<uint64_t>(g_gameBase) && p < reinterpret_cast<uint64_t>(g_gameEnd);
}

std::vector<uint8_t*> findPattern(uint8_t* base, const char* sig) {
    std::vector<int> pat;
    for (const char* s = sig; *s;) {
        if (*s == ' ') { ++s; continue; }
        if (*s == '?') { pat.push_back(-1); ++s; continue; }
        char hex[3] = {s[0], s[1], 0};
        pat.push_back(static_cast<int>(strtoul(hex, nullptr, 16)));
        s += 2;
    }
    if (pat.empty()) return {};

    size_t bestStart = 0, bestLen = 0;
    for (size_t i = 0; i < pat.size();) {
        size_t j = i;
        while (j < pat.size() && pat[j] >= 0) ++j;
        if (j - i > bestLen) { bestStart = i; bestLen = j - i; }
        i = (j == i) ? (i + 1) : j;
    }
    if (bestLen == 0) return {};

    std::vector<uint8_t> anchor(bestLen);
    for (size_t i = 0; i < bestLen; ++i) anchor[i] = static_cast<uint8_t>(pat[bestStart + i]);

    std::vector<uint8_t*> results;
    auto dos = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
    auto nt  = reinterpret_cast<IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
    auto sec = IMAGE_FIRST_SECTION(nt);
    for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++sec) {
        if (!(sec->Characteristics & IMAGE_SCN_MEM_EXECUTE)) continue;
        uint8_t* lo = base + sec->VirtualAddress;
        uint8_t* hi = lo + sec->Misc.VirtualSize;
        if (!isReadable(reinterpret_cast<uint64_t>(lo), static_cast<size_t>(hi - lo))) continue;
        for (uint8_t* p = lo; (p = std::search(p, hi, anchor.begin(), anchor.end())) != hi; ++p) {
            uint8_t* m = p - bestStart;
            if (m < lo || m + pat.size() > hi) continue;
            size_t k = 0;
            while (k < pat.size() && (pat[k] < 0 || m[k] == pat[k])) ++k;
            if (k == pat.size()) {
                results.push_back(m);
                if (results.size() >= 4) return results;
            }
        }
    }
    return results;
}

uint8_t* ripTarget(uint8_t* match, int dispOff) {
    int32_t disp = 0;
    memcpy(&disp, match + dispOff, 4);
    uint8_t* target = match + dispOff + 4 + disp;
    return (target >= g_gameBase && target < g_gameEnd) ? target : nullptr;
}

uint8_t* tlsBlockAt(int slot) {
    uint64_t tlsArr = __readgsqword(0x58);
    uint64_t blk = q64(tlsArr + static_cast<uint64_t>(slot) * 8ull);
    return reinterpret_cast<uint8_t*>(blk);
}

uint64_t probeProgramViaSlot(int slot) {
    uint8_t* blk = tlsBlockAt(slot);
    if (!blk) return 0;
    uint64_t ctx = q64(reinterpret_cast<uint64_t>(blk) + 0x1478);
    if (!ctx) return 0;
    uint64_t vt = q64(ctx);
    if (!inGame(vt)) return 0;
    uint64_t f4 = q64(vt + 0x20);
    if (!inGame(f4)) return 0;

    uint64_t prog = 0;
    if (setjmp(t_safeJmp) == 0) {
        t_inSafeOp = true;
        prog = reinterpret_cast<uint64_t (*)(uint64_t)>(f4)(ctx);
        t_inSafeOp = false;
    } else {
        return 0;
    }

    uint32_t cnt = q32(prog + 0x144);
    uint64_t tab = q64(prog + 0x148);
    if (!prog || cnt == 0 || !isReadable(tab, 24)) return 0;
    return prog;
}

uint8_t* gameTlsBlock() {
    if (g_tlsSlot >= 0 && probeProgramViaSlot(g_tlsSlot)) {
        return tlsBlockAt(g_tlsSlot);
    }
    for (int k = 0; k < 128; ++k) {
        if (probeProgramViaSlot(k)) {
            if (k != g_tlsSlot) core::log("cash: detected game TLS slot %d", k);
            g_tlsSlot = k;
            return tlsBlockAt(k);
        }
    }
    return nullptr;
}

uint64_t currentScriptThread() {
    uint8_t* blk = gameTlsBlock();
    if (!blk) return 0;
    uint64_t th = q64(reinterpret_cast<uint64_t>(blk) + 0x1478);
    return (th && isReadable(th + 0x20, 8)) ? th : 0;
}

uint64_t importOf(uint64_t prog, uint32_t nameHash) {
    uint64_t tab = q64(prog + 0x148);
    uint32_t n   = q32(prog + 0x144);
    for (uint32_t i = 0; tab && i < n && i < 512; ++i) {
        if (q32(tab + i * 24ull + 8) == nameHash) {
            uint64_t p = q64(tab + i * 24ull);
            return q32(p + 0x10) == nameHash ? p : 0;
        }
    }
    return 0;
}

uint64_t typeRecord(uint64_t prog, uint32_t idx) {
    uint64_t types = q64(prog + 0x30);
    return types ? (types + 0x88ull * idx) : 0;
}

bool isType(uint64_t obj, uint64_t rec) {
    return obj && rec && (q64(obj) & kHeaderMask) == rec;
}

uint64_t findCheatObject(uint64_t cheatRec, uint64_t libProg) {
    uint64_t ctxRecs[2] = {typeRecord(libProg, kCtxTypes[0]), typeRecord(libProg, kCtxTypes[1])};
    uint8_t* spaces[2]  = {g_oldSpace, g_youngSpace};
    std::vector<uint64_t> buf;
    uint64_t budget = 1ull << 30;

    for (uint8_t* spacePtr : spaces) {
        if (!spacePtr) continue;
        uint64_t p = q64(reinterpret_cast<uint64_t>(spacePtr));
        MEMORY_BASIC_INFORMATION mbi{};
        if (!p || !VirtualQuery(reinterpret_cast<void*>(p), &mbi, sizeof(mbi))) continue;
        void* alloc = mbi.AllocationBase;
        for (uint64_t q = reinterpret_cast<uint64_t>(alloc);
             VirtualQuery(reinterpret_cast<void*>(q), &mbi, sizeof(mbi)) && mbi.AllocationBase == alloc && budget;
             q += mbi.RegionSize) {
            if (mbi.State != MEM_COMMIT || !(mbi.Protect & (PAGE_READWRITE | PAGE_EXECUTE_READWRITE))) continue;
            uint64_t n = std::min<uint64_t>(mbi.RegionSize, budget);
            budget -= n;
            buf.resize(static_cast<size_t>(n / 8));
            if (!safeRead(q, buf.data(), static_cast<size_t>(n))) continue;
            for (size_t i = 0; i < buf.size(); ++i) {
                if ((buf[i] & kHeaderMask) != cheatRec) continue;
                uint64_t obj = q + i * 8ull;
                uint64_t ctx = q64(obj + kCheatCtxOff);
                if (isType(ctx, ctxRecs[0]) || isType(ctx, ctxRecs[1])) {
                    return obj;
                }
            }
        }
    }
    return 0;
}

}  // namespace

void init(uint8_t* gameBase) {
    if (!gameBase) return;
    g_gameBase = gameBase;
    auto dos = reinterpret_cast<IMAGE_DOS_HEADER*>(gameBase);
    auto nt  = reinterpret_cast<IMAGE_NT_HEADERS64*>(gameBase + dos->e_lfanew);
    g_gameEnd = gameBase + nt->OptionalHeader.SizeOfImage;

    if (!g_veh) {
        g_veh = AddVectoredExceptionHandler(0, cashVehHandler);
    }

    constexpr char kScriptCallSig[] =
        "41 57 41 56 41 54 56 57 55 53 48 83 EC 30 48 8B 41 08 48 89 CE ? ? ? ? ? ? ? ? ? 4C 89 CB 44 89 C5 49 89 D6 44 8B B8 48 03 00 00";
    constexpr char kGcCheckSig[] =
        "48 8B 05 ? ? ? ? 48 89 1E 48 8D 88 FF FF 1F 00 48 39 D8 0F 96 C0 48 39 D9 0F 93 C1 20 C1 80 F9 01 75 ? 48 2B 35 ? ? ? ?";

    auto mCall = findPattern(gameBase, kScriptCallSig);
    if (mCall.size() == 1) {
        g_scriptCall = mCall[0];
        core::log("cash: script_call at game+0x%llX", static_cast<unsigned long long>(g_scriptCall - gameBase));
    } else {
        core::log("cash: script_call pattern not unique (%zu matches)", mCall.size());
    }

    auto mGc = findPattern(gameBase, kGcCheckSig);
    if (mGc.size() == 1) {
        g_youngSpace = ripTarget(mGc[0], 3);
        g_oldSpace   = ripTarget(mGc[0], 39);
        core::log("cash: young_space=game+0x%llX old_space=game+0x%llX",
                  g_youngSpace ? static_cast<unsigned long long>(g_youngSpace - gameBase) : 0ull,
                  g_oldSpace   ? static_cast<unsigned long long>(g_oldSpace - gameBase) : 0ull);
    } else {
        core::log("cash: GC heap pattern not unique (%zu matches)", mGc.size());
    }
}

bool isAvailable() {
    return core::gameBuild() == kKnownBuild && g_scriptCall && g_youngSpace && g_oldSpace && !g_vmSuspect;
}

int64_t getCash() {
    Ped p = N::PLAYER_PED_ID();
    if (!p.valid()) return -1;
    int inv = N::INVENTORY_GET_INVENTORY_ID_FROM_PED(p);
    if (inv == 0) return -1;
    return static_cast<int64_t>(N::INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID(inv, kCurrencyCash, TRUE));
}

std::string addStoryCash() {
    if (core::gameBuild() != kKnownBuild) return "Unsupported game build";
    if (!g_scriptCall || !g_youngSpace || !g_oldSpace) return "Engine patterns not resolved";
    if (g_vmSuspect) return "VM call disabled after prior fault";

    uint64_t thread = currentScriptThread();
    if (!thread) return "No active script thread";

    uint64_t rootProg = q64(thread + 0x20);
    if (!rootProg) return "No script program on thread";

    uint64_t cheatProg = (q32(rootProg + 0x10) == kCheatProgram) ? rootProg : importOf(rootProg, kCheatProgram);
    uint64_t libProg   = (q32(rootProg + 0x10) == kLibProgram)   ? rootProg : importOf(rootProg, kLibProgram);
    if (!cheatProg || !libProg) return "Current script thread lacks cheat import";

    uint64_t cheatRec = typeRecord(cheatProg, kCheatType);
    uint64_t obj = findCheatObject(cheatRec, libProg);
    if (!obj) return "Cheat menu object not found in heap";

    core::log("cash: invoking playercash on obj=0x%llX", static_cast<unsigned long long>(obj));

    FnRef fn{kCashBodyOff, 0, cheatProg};
    uint64_t args[2] = {obj, 1ull};
    uint64_t ret[4]  = {};

    auto* statePtr = reinterpret_cast<uint8_t*>(thread + 0x10);
    volatile uint8_t savedState = 0;
    volatile bool hasSaved = false;

    if (setjmp(t_safeJmp) == 0) {
        t_inSafeOp = true;
        savedState = *statePtr;
        hasSaved   = true;
        *statePtr  = 1;
        reinterpret_cast<ScriptCallFn>(g_scriptCall)(reinterpret_cast<void*>(thread), &fn, 2, args, ret, 1);
        uint8_t done = *statePtr;
        *statePtr = savedState;
        t_inSafeOp = false;
        if (done != kThreadDone) {
            g_vmSuspect = true;
            core::log("cash: script_call did not return cleanly (state=%u)", done);
            return "Script VM did not return cleanly";
        }
        core::log("cash: playercash succeeded (ret=0x%llX)", static_cast<unsigned long long>(ret[0]));
        return "";
    } else {
        if (hasSaved) *statePtr = savedState;
        g_vmSuspect = true;
        core::log("cash: script_call faulted (0x%08lX)", t_safeFault);
        return "Script VM call faulted";
    }
}

}  // namespace cash
