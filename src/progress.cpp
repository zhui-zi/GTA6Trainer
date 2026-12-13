#include "progress.h"
#include "core.h"
#include "natives.h"
#include "overlay.h"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <csetjmp>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <deque>
#include <string>
#include <unordered_set>

namespace progress {

namespace {

constexpr uint32_t kKnownBuild = 1794606036u;

// Protagonist keys & stat scopes (0 = Lucia, 1 = Jason)
constexpr uint32_t kCharKeys[2]         = {0x2FE5AF54u, 0x257E5BACu};
constexpr uint32_t kCharScopes[2]       = {0xB3634B85u, 0x25350E5Cu};
constexpr uint64_t kCharModels[2]       = {0x6B13B6B43F959856ull, 0xFBF1DAE41545B75Dull};  // Lucia, Jason
constexpr uint32_t kAttrItems[4]        = {0x9DCAFF51u, 0xBCE54899u, 0x5370CE85u, 0x3FCF821Au};
constexpr uint32_t kGymItems[4]         = {0u, 0x151FA137u, 0xBA36579Au, 0xE391E9E5u};  // none, cardio, muscle, focus
constexpr uint32_t kStatKinds[2]        = {0xE118B47Eu, 0x87F41B44u};  // rank, points
constexpr uint32_t kStatKindCurrentLvl  = 0x29BF0DEEu;                 // currentlevel

// Scarlett 1.0.2.1 verified RVAs
constexpr uintptr_t kRvaRelationshipObj = 0x0A94B7A8u;
constexpr uintptr_t kRvaInvalidTx       = 0x0AB3CD80u;
constexpr uintptr_t kRvaResolvePed      = 0x0526E340u;
constexpr uintptr_t kRvaGetInventory    = 0x004DD470u;
constexpr uintptr_t kRvaSubmitWeaponReq = 0x02EE4C60u;
constexpr uintptr_t kRvaGetPedInvComp   = 0x050AB0D0u;
constexpr uintptr_t kRvaInvAddItem      = 0x02ED1540u;
constexpr uintptr_t kRvaInvAddItemDtor  = 0x02ED1FC0u;
constexpr uintptr_t kRvaInvAddReqVtbl   = 0x0655D0F0u;
constexpr uintptr_t kRvaInvAddSubVtbl   = 0x0671A208u;
constexpr uintptr_t kRvaItemDbLookup    = 0x00065FB0u;
constexpr uintptr_t kRvaCatalogMgrPtr   = 0x0ABB75A0u;
constexpr uintptr_t kRvaCatalogLookup   = 0x00B1ED80u;

// Native IDs used for availability checks
constexpr uint64_t kNatAttrRankGet      = 0xD6FBF21F5B371DC1ull;
constexpr uint64_t kNatAttrBaseRankSet  = 0xA2B82B1AA25ED1FDull;
constexpr uint64_t kNatAttrRankSet      = 0xC9441974E6FA0BD7ull;
constexpr uint64_t kNatStatIdGetInt     = 0x37FD10C1898043D5ull;
constexpr uint64_t kNatStatIdSetInt     = 0x6A19A1115B220A20ull;
constexpr uint64_t kNatCrimScore        = 0x4FA3A918D3A62600ull;
constexpr uint64_t kNatCrimLevel        = 0x6FD083FFCF8D1155ull;
constexpr uint64_t kNatCrimState        = 0x8E7E5529D775CC9Full;
constexpr uint64_t kNatCrimReset        = 0xB99BA0E3611EFFBBull;
constexpr uint64_t kNatCrimTransition   = 0x708516B9C4A33070ull;
constexpr uint64_t kNatRelGet           = 0x90E741FD01D39097ull;
constexpr uint64_t kNatRelSet           = 0xE511D254B392363Dull;
constexpr uint64_t kNatRelGrade         = 0x3F29BC097139E9E0ull;
constexpr uint64_t kNatHasWeapon        = 0x770BD74372134FD0ull;
constexpr uint64_t kNatIsWeaponValid    = 0xA30CCB4C6C838EE9ull;
constexpr uint64_t kNatSetCurrWeapon    = 0xAB6883F352096D4Dull;

struct StatId {
    uint32_t kind;
    uint32_t item;
    uint32_t scope;
    int32_t  index;
};

struct alignas(16) WeaponInventoryRequest {
    uint8_t  reserved[0x28]{};
    uint64_t inventory_slot_override{0x100000001ull};
    uint8_t  context[0x34]{};
    uint32_t weapon{};
    uint32_t source_context{};
    uint32_t source_inventory{};
    uint32_t reason{0xE5191663u};
    uint32_t ammo_quantity{};
    uint32_t slot_key{0xA1212100u};
    uint32_t reserved_after_slot{};
    uint8_t  flags[8]{};
};
static_assert(offsetof(WeaponInventoryRequest, weapon) == 0x64);
static_assert(offsetof(WeaponInventoryRequest, reason) == 0x70);
static_assert(offsetof(WeaponInventoryRequest, flags) == 0x80);
static_assert(sizeof(WeaponInventoryRequest) == 0x90);

struct CriminalTask {
    bool      active   = false;
    int       target   = 0;
    int       steps    = 0;
    bool      fallback = false;
    bool      zh       = true;
    ULONGLONG started  = 0;
    ULONGLONG due      = 0;
};

struct RelationTask {
    bool      active = false;
    int       points = 0;
    bool      zh     = true;
    uintptr_t owner  = 0;
    ULONGLONG due    = 0;
};

struct WeaponQueueItem {
    uint32_t    hash      = 0;
    uint32_t    ammoQty   = 0;
    std::string label;
    bool        autoEquip = true;
    bool        zh        = true;
};

struct PendingWeapon {
    bool        active       = false;
    Ped         ped{};
    uint32_t    hash         = 0;
    uint32_t    ammoQty      = 0;
    std::string label;
    bool        autoEquip    = true;
    bool        alreadyOwned = false;
    bool        zh           = true;
    ULONGLONG   deadline     = 0;
};

uint8_t* g_gameBase = nullptr;
PVOID    g_veh      = nullptr;

CriminalTask                g_crimTasks[2];
RelationTask                g_relTask;
PendingWeapon               g_pendingWeap;
std::deque<WeaponQueueItem> g_weapQueue;

thread_local bool    t_inSafe  = false;
thread_local DWORD   t_fault   = 0;
thread_local jmp_buf t_safeJmp;

LONG CALLBACK progressVehHandler(PEXCEPTION_POINTERS info) {
    if (!t_inSafe) return EXCEPTION_CONTINUE_SEARCH;
    DWORD code = info->ExceptionRecord->ExceptionCode;
    if (code == EXCEPTION_ACCESS_VIOLATION ||
        code == EXCEPTION_ILLEGAL_INSTRUCTION ||
        code == EXCEPTION_INT_DIVIDE_BY_ZERO ||
        code == EXCEPTION_IN_PAGE_ERROR) {
        t_inSafe = false;
        t_fault  = code;
        longjmp(t_safeJmp, 1);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

bool isReadable(uintptr_t addr, size_t len) {
    if (addr < 0x10000 || addr + len < addr) return false;
    MEMORY_BASIC_INFORMATION mbi{};
    for (uintptr_t q = addr & ~uintptr_t{0xFFF}; q < addr + len; q += 0x1000) {
        if (!VirtualQuery(reinterpret_cast<void*>(q), &mbi, sizeof(mbi))) return false;
        if (mbi.State != MEM_COMMIT) return false;
        if (mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) return false;
        if (!(mbi.Protect & 0xEE)) return false;
    }
    return true;
}

bool isWritable(uintptr_t addr, size_t len) {
    if (addr < 0x10000 || addr + len < addr) return false;
    MEMORY_BASIC_INFORMATION mbi{};
    for (uintptr_t q = addr & ~uintptr_t{0xFFF}; q < addr + len; q += 0x1000) {
        if (!VirtualQuery(reinterpret_cast<void*>(q), &mbi, sizeof(mbi))) return false;
        if (mbi.State != MEM_COMMIT) return false;
        if (mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) return false;
        if (!(mbi.Protect & (PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY))) {
            return false;
        }
    }
    return true;
}

bool isExecutableRva(uintptr_t rva) {
    if (!g_gameBase) return false;
    uintptr_t addr = reinterpret_cast<uintptr_t>(g_gameBase) + rva;
    MEMORY_BASIC_INFORMATION mbi{};
    if (!VirtualQuery(reinterpret_cast<void*>(addr), &mbi, sizeof(mbi))) return false;
    if (mbi.State != MEM_COMMIT || mbi.AllocationBase != g_gameBase) return false;
    if (mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) return false;
    return (mbi.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) != 0;
}

template <typename T>
bool safeRead(uintptr_t addr, T& out) {
    if (!isReadable(addr, sizeof(T))) return false;
    if (setjmp(t_safeJmp) == 0) {
        t_inSafe = true;
        memcpy(&out, reinterpret_cast<const void*>(addr), sizeof(T));
        t_inSafe = false;
        return true;
    }
    return false;
}

uintptr_t getRelationshipObject() {
    if (!g_gameBase || core::gameBuild() != kKnownBuild) return 0;
    uintptr_t obj = 0;
    safeRead(reinterpret_cast<uintptr_t>(g_gameBase) + kRvaRelationshipObj, obj);
    return obj;
}

int mapCriminalEnum(int raw) {
    switch (raw) {
        case 7: return 0;  // Professional (score ~0)
        case 5: return 1;  // Hardened (score ~-26)
        case 4: return 2;  // Violent (score ~-56)
        case 2: return 3;  // Psycho (score ~-85)
        default: return -1;
    }
}

__attribute__((noinline)) bool applyRelationshipPointsSafe(uintptr_t obj, int points, int high, int low, uint8_t blocked) {
    if (setjmp(t_safeJmp) == 0) {
        t_inSafe = true;
        *reinterpret_cast<int*>(obj + 0x188)     = std::max(high, points);
        *reinterpret_cast<int*>(obj + 0x18C)     = std::min(low, points);
        *reinterpret_cast<uint8_t*>(obj + 0x191) = 0;
        N::VI_SET_RELATIONSHIP_POINTS(points, 0u);
        *reinterpret_cast<int*>(obj + 0x188)     = high;
        *reinterpret_cast<int*>(obj + 0x18C)     = low;
        *reinterpret_cast<uint8_t*>(obj + 0x191) = blocked;
        t_inSafe = false;
        return true;
    }
    if (isWritable(obj + 0x188, 16)) {
        *reinterpret_cast<int*>(obj + 0x188)     = high;
        *reinterpret_cast<int*>(obj + 0x18C)     = low;
        *reinterpret_cast<uint8_t*>(obj + 0x191) = blocked;
    }
    return false;
}

__attribute__((noinline)) bool applyRelationshipGradeSafe(uintptr_t obj, int grade, uint8_t blocked) {
    if (setjmp(t_safeJmp) == 0) {
        t_inSafe = true;
        *reinterpret_cast<uint8_t*>(obj + 0x191) = 0;
        N::VI_SET_RELATIONSHIP_GRADE(grade);
        *reinterpret_cast<uint8_t*>(obj + 0x191) = blocked;
        t_inSafe = false;
        return true;
    }
    if (isWritable(obj + 0x191, 1)) {
        *reinterpret_cast<uint8_t*>(obj + 0x191) = blocked;
    }
    return false;
}

bool submitWeaponRequestInternal(Ped ped, uint32_t weaponHash, uint32_t ammoQty) {
    if (!g_gameBase || core::gameBuild() != kKnownBuild || !ped.valid()) return false;
    if (!isExecutableRva(kRvaResolvePed) || !isExecutableRva(kRvaGetInventory) || !isExecutableRva(kRvaSubmitWeaponReq)) {
        return false;
    }

    uint32_t invalidTx = 0;
    if (!safeRead(reinterpret_cast<uintptr_t>(g_gameBase) + kRvaInvalidTx, invalidTx)) return false;

    WeaponInventoryRequest req{};
    req.weapon        = weaponHash;
    req.ammo_quantity = ammoQty;
    alignas(16) uint64_t callback[13]{};
    uint32_t tx = invalidTx;

    bool ok = false;
    if (setjmp(t_safeJmp) == 0) {
        t_inSafe = true;
        auto resolvePed   = reinterpret_cast<void* (*)(const Ped*)>(g_gameBase + kRvaResolvePed);
        auto getInventory = reinterpret_cast<void* (*)(uint32_t)>(g_gameBase + kRvaGetInventory);
        auto submitReq    = reinterpret_cast<void (*)(void*, uint32_t*, WeaponInventoryRequest*, void*)>(
            g_gameBase + kRvaSubmitWeaponReq);

        uintptr_t entity = reinterpret_cast<uintptr_t>(resolvePed(&ped));
        if (entity && isReadable(entity + 0x9C, sizeof(uint32_t))) {
            uint32_t entityId = 0;
            memcpy(&entityId, reinterpret_cast<const void*>(entity + 0x9C), sizeof(entityId));
            uintptr_t inv = reinterpret_cast<uintptr_t>(getInventory(entityId));
            if (inv && isReadable(inv + 0x190, 8)) {
                submitReq(reinterpret_cast<void*>(inv + 0x190), &tx, &req, callback);
                ok = (tx != invalidTx);
            }
        }
        t_inSafe = false;
    } else {
        core::log("progress: submitWeaponRequest faulted (0x%08lX) weapon=0x%08X", t_fault, weaponHash);
        return false;
    }
    return ok;
}

void startNextQueuedWeapon() {
    if (g_pendingWeap.active || g_weapQueue.empty()) return;
    WeaponQueueItem item = std::move(g_weapQueue.front());
    g_weapQueue.pop_front();

    Ped p = N::PLAYER_PED_ID();
    if (!p.valid()) {
        overlay::toast(item.zh ? "玩家角色未就绪" : "Player ped not ready");
        return;
    }
    if (!N::IS_WEAPON_VALID(item.hash)) {
        overlay::toast((item.zh ? "当前版本不支持该武器: " : "Weapon unavailable: ") + item.label);
        return;
    }

    bool owned = (N::HAS_PED_GOT_WEAPON(p, item.hash, 0, FALSE) != 0);
    if (owned) {
        if (item.autoEquip) {
            N::SET_CURRENT_PED_WEAPON(p, item.hash, TRUE, 0, FALSE, FALSE, 4);
            N::REFILL_AMMO_IN_CURRENT_PED_WEAPON(p);
        }
        submitWeaponRequestInternal(p, item.hash, item.ammoQty);
        overlay::toast((item.zh ? "已装备并补弹: " : "Equipped & refilled: ") + item.label);
        return;
    }

    if (!submitWeaponRequestInternal(p, item.hash, item.ammoQty)) {
        overlay::toast((item.zh ? "刷出武器被游戏拒绝: " : "Weapon request rejected: ") + item.label);
        return;
    }

    g_pendingWeap.active       = true;
    g_pendingWeap.ped          = p;
    g_pendingWeap.hash         = item.hash;
    g_pendingWeap.ammoQty      = item.ammoQty;
    g_pendingWeap.label        = item.label;
    g_pendingWeap.autoEquip    = item.autoEquip;
    g_pendingWeap.alreadyOwned = false;
    g_pendingWeap.zh           = item.zh;
    g_pendingWeap.deadline     = GetTickCount64() + 5000;
    core::log("progress: submitted weapon 0x%08X (%s) ammo=%u", item.hash, item.label.c_str(), item.ammoQty);
}

}  // namespace

void init(uint8_t* gameBase) {
    g_gameBase = gameBase;
    if (!g_veh) {
        g_veh = AddVectoredExceptionHandler(0, progressVehHandler);
    }
    core::log("progress: initialized (build=%u, fitness=%d, criminal=%d, relation=%d, weapon=%d)",
              core::gameBuild(),
              isFitnessAvailable() ? 1 : 0,
              isCriminalProfileAvailable() ? 1 : 0,
              isRelationshipAvailable() ? 1 : 0,
              isWeaponSpawnerAvailable() ? 1 : 0);
}

bool isFitnessAvailable() {
    return core::nativeExists(kNatAttrRankSet) && core::nativeExists(kNatStatIdSetInt);
}

int getFitnessRank(int character, int attrIdx) {
    if (character < 0 || character > 1 || attrIdx < 0 || attrIdx > 3) return -1;
    if (core::nativeExists(kNatAttrRankGet)) {
        Ped p = N::PLAYER_PED_ID();
        if (p.valid() && N::GET_ENTITY_MODEL(p) == kCharModels[character]) {
            int live = N::GET_ATTRIBUTE_RANK(p, attrIdx);
            if (live >= 0) return live;
        }
    }
    if (core::nativeExists(kNatStatIdGetInt)) {
        StatId id{kStatKinds[0], kAttrItems[attrIdx], kCharScopes[character], -1};
        int val = -1;
        if (N::VI_STAT_ID_GET_INT(reinterpret_cast<Any>(&id), reinterpret_cast<Any>(&val)) && val >= 0) {
            return val;
        }
    }
    return -1;
}

std::string setFitnessRank(int character, int attrIdx, int rank, bool zh) {
    if (!isFitnessAvailable()) return zh ? "健身/属性原生接口未就绪" : "Fitness natives unavailable";
    if (character < 0 || character > 1 || attrIdx < 0 || attrIdx > 3) {
        return zh ? "参数无效" : "Invalid argument";
    }
    rank = std::clamp(rank, 0, 100);

    N::VI_SET_CHAR_ATTRIBUTE_RANK(kCharKeys[character], attrIdx, rank);
    N::VI_SET_CHAR_ATTRIBUTE_RANK(kCharKeys[character], attrIdx + 30, rank);

    Ped p = N::PLAYER_PED_ID();
    bool isActiveChar = p.valid() && (N::GET_ENTITY_MODEL(p) == kCharModels[character]);
    if (isActiveChar && core::nativeExists(kNatAttrBaseRankSet)) {
        N::SET_ATTRIBUTE_BASE_RANK(p, attrIdx, rank);
        N::SET_ATTRIBUTE_BASE_RANK(p, attrIdx + 30, rank);
    }

    bool ok = true;
    for (uint32_t kind : kStatKinds) {
        StatId id{kind, kAttrItems[attrIdx], kCharScopes[character], -1};
        if (!N::VI_STAT_ID_SET_INT(reinterpret_cast<Any>(&id), rank)) {
            ok = false;
        }
    }

    bool gymOk = true;
    if (kGymItems[attrIdx] != 0) {
        StatId gymId{kStatKindCurrentLvl, kGymItems[attrIdx], kCharScopes[character], -1};
        gymOk = (N::VI_STAT_ID_SET_INT(reinterpret_cast<Any>(&gymId), rank) != 0);
    }

    if (isActiveChar) {
        int maxHp = N::GET_ENTITY_MAX_HEALTH(p, FALSE);
        if (maxHp > 0) N::SET_ENTITY_HEALTH(p, maxHp, Entity{}, FALSE, FALSE);
        for (int i = 0; i < 6; ++i) {
            float vmax = N::VI_GET_PED_VITAL_MAX(p, i);
            if (vmax > 0.0f) N::VI_SET_PED_VITAL(p, vmax, i);
        }
    }

    int after = getFitnessRank(character, attrIdx);
    core::log("progress: setFitnessRank char=%d attr=%d target=%d active=%d ok=%d gymOk=%d readback=%d",
              character, attrIdx, rank, isActiveChar ? 1 : 0, ok ? 1 : 0, gymOk ? 1 : 0, after);
    return ok ? "" : (zh ? "属性统计项写入未完全确认" : "Stat update unconfirmed");
}

std::string setAllFitnessRanks(int character, const int ranks[4], bool zh) {
    if (!isFitnessAvailable()) return zh ? "健身/属性原生接口未就绪" : "Fitness natives unavailable";
    if (character < 0 || character > 1 || !ranks) return zh ? "参数无效" : "Invalid argument";
    std::string lastErr;
    for (int i = 0; i < 4; ++i) {
        std::string err = setFitnessRank(character, i, ranks[i], zh);
        if (!err.empty()) lastErr = err;
    }
    return lastErr;
}

bool isCriminalProfileAvailable() {
    return core::nativeExists(kNatCrimScore) &&
           core::nativeExists(kNatCrimLevel) &&
           core::nativeExists(kNatCrimState) &&
           core::nativeExists(kNatCrimReset) &&
           core::nativeExists(kNatCrimTransition);
}

int getCriminalProfileLevel(int character) {
    if (!isCriminalProfileAvailable() || character < 0 || character > 1) return -1;
    return mapCriminalEnum(N::VI_GET_CRIMINAL_PROFILE_LEVEL(kCharKeys[character]));
}

std::string setCriminalProfileLevel(int character, int targetLevel, bool zh) {
    if (!isCriminalProfileAvailable()) return zh ? "犯罪侧写接口未就绪" : "Criminal profile natives unavailable";
    if (character < 0 || character > 1 || targetLevel < 0 || targetLevel > 3) {
        return zh ? "参数无效" : "Invalid argument";
    }
    auto& task = g_crimTasks[character];
    if (task.active) {
        return zh ? "上一项犯罪侧写切换正在进行中，请稍候" : "Criminal profile transition already in progress";
    }
    ULONGLONG now = GetTickCount64();
    task.active   = true;
    task.target   = targetLevel;
    task.steps    = 0;
    task.fallback = false;
    task.zh       = zh;
    task.started  = now;
    task.due      = now;
    core::log("progress: started criminal profile transition char=%d target=%d", character, targetLevel);
    return "";
}

bool isRelationshipAvailable() {
    return core::gameBuild() == kKnownBuild &&
           g_gameBase != nullptr &&
           core::nativeExists(kNatRelGet) &&
           core::nativeExists(kNatRelSet) &&
           core::nativeExists(kNatRelGrade);
}

float getRelationshipPoints() {
    if (!core::nativeExists(kNatRelGet)) return -1.0f;
    float v = N::VI_GET_RELATIONSHIP_POINTS();
    return std::isfinite(v) ? v : -1.0f;
}

std::string setRelationshipPoints(int points, bool zh) {
    if (!isRelationshipAvailable()) return zh ? "亲密度接口未就绪" : "Relationship natives unavailable";
    points = std::clamp(points, 0, 100);

    uintptr_t obj = getRelationshipObject();
    if (!obj || !isWritable(obj + 0x188, 16)) {
        return zh ? "未找到伴侣关系状态对象" : "Relationship state object not ready";
    }

    int high = 0, low = 0;
    uint8_t blocked = 0;
    if (!safeRead(obj + 0x188, high) || !safeRead(obj + 0x18C, low) || !safeRead(obj + 0x191, blocked)) {
        return zh ? "读取伴侣关系边界失败" : "Failed reading relationship bounds";
    }

    if (!applyRelationshipPointsSafe(obj, points, high, low, blocked)) {
        core::log("progress: setRelationshipPoints faulted (0x%08lX)", t_fault);
        return zh ? "写入亲密度时发生异常" : "Fault while setting relationship";
    }

    g_relTask.active = true;
    g_relTask.points = points;
    g_relTask.zh     = zh;
    g_relTask.owner  = obj;
    g_relTask.due    = GetTickCount64() + 250;
    core::log("progress: relationship points set to %d, grade sync scheduled", points);
    return "";
}

bool isWeaponSpawnerAvailable() {
    return core::gameBuild() == kKnownBuild &&
           g_gameBase != nullptr &&
           core::nativeExists(kNatHasWeapon) &&
           core::nativeExists(kNatIsWeaponValid) &&
           core::nativeExists(kNatSetCurrWeapon) &&
           isExecutableRva(kRvaResolvePed) &&
           isExecutableRva(kRvaGetInventory) &&
           isExecutableRva(kRvaSubmitWeaponReq);
}

bool ownsWeapon(uint32_t weaponHash) {
    if (!core::nativeExists(kNatHasWeapon)) return false;
    Ped p = N::PLAYER_PED_ID();
    if (!p.valid()) return false;
    return N::HAS_PED_GOT_WEAPON(p, weaponHash, 0, FALSE) != 0;
}

std::string requestWeapon(uint32_t weaponHash, uint32_t ammoQty, const std::string& label,
                          bool autoEquip, bool zh) {
    if (!isWeaponSpawnerAvailable()) return zh ? "刷武器模块未就绪" : "Weapon spawner unavailable";
    g_weapQueue.push_back({weaponHash, ammoQty, label, autoEquip, zh});
    startNextQueuedWeapon();
    return "";
}

std::string refillCurrentWeaponAmmo(bool zh) {
    Ped p = N::PLAYER_PED_ID();
    if (!p.valid()) return zh ? "玩家角色未就绪" : "Player ped not ready";
    if (!N::REFILL_AMMO_IN_CURRENT_PED_WEAPON(p)) {
        return zh ? "补弹失败，请先手持武器" : "Refill failed — equip a weapon first";
    }
    return "";
}

namespace {

constexpr uint32_t kWardrobeContainerHash = 0x350BCC77u;
constexpr uint32_t kWardrobeAddReason     = 0xB6C80AC1u;
constexpr uint32_t kWardrobeCtxReason     = 0x05A6C39Du;
constexpr uint32_t kWardrobeUnk1C         = 0xC96FEC6Bu;

struct alignas(8) InvAddTarget {
    uint64_t parentGuidLo{};
    uint64_t parentGuidHi{};
    uint32_t slotHash{};
    uint32_t pad{};
};
static_assert(sizeof(InvAddTarget) == 0x18);

struct alignas(8) InvAddSubEntry {
    void*         vtable{};      // +0x00 (gameBase + 0x0671A208)
    uint64_t      unk08{};       // +0x08
    uint32_t      innerCap{1};   // +0x10
    uint32_t      innerCount{1}; // +0x14
    InvAddTarget* innerPtr{};    // +0x18 -> &target
    InvAddTarget  target{};      // +0x20 (0x18 bytes)
};
static_assert(sizeof(InvAddSubEntry) == 0x38);
static_assert(offsetof(InvAddSubEntry, innerCap) == 0x10);
static_assert(offsetof(InvAddSubEntry, innerPtr) == 0x18);
static_assert(offsetof(InvAddSubEntry, target)   == 0x20);

struct alignas(16) InvAddItemRequest {
    void*           vtable{};                      // +0x00 (gameBase + 0x0655D0F0)
    uint32_t        addReason{kWardrobeAddReason}; // +0x08
    uint32_t        containerHash{kWardrobeContainerHash}; // +0x0C
    uint32_t        contextReason{kWardrobeCtxReason};     // +0x10
    uint8_t         flag14{1};                     // +0x14
    uint8_t         pad15[3]{};                    // +0x15
    uint32_t        itemHash{};                    // +0x18
    uint32_t        unk1C{kWardrobeUnk1C};         // +0x1C
    uint32_t        quantity{1};                   // +0x20
    uint32_t        unk24{};                       // +0x24
    uint32_t        unk28{};                       // +0x28
    uint32_t        unk2C{};                       // +0x2C
    uint32_t        subCap{4};                     // +0x30
    uint32_t        subCount{1};                   // +0x34
    InvAddSubEntry* subPtr{};                      // +0x38 -> &subItems[0]
    InvAddSubEntry  subItems[4]{};                 // +0x40..0x11F
    uint32_t        arr2Cap{4};                    // +0x120
    uint32_t        arr2Count{0};                  // +0x124
    void*           arr2Ptr{};                     // +0x128 -> &arr2Buf[0]
    uint8_t         arr2Buf[0x60]{};               // +0x130..0x18F
    uint8_t         tail[0x40]{};                  // +0x190..0x1CF
};
static_assert(offsetof(InvAddItemRequest, addReason)     == 0x08);
static_assert(offsetof(InvAddItemRequest, containerHash) == 0x0C);
static_assert(offsetof(InvAddItemRequest, itemHash)      == 0x18);
static_assert(offsetof(InvAddItemRequest, quantity)      == 0x20);
static_assert(offsetof(InvAddItemRequest, subCap)        == 0x30);
static_assert(offsetof(InvAddItemRequest, subItems)      == 0x40);
static_assert(offsetof(InvAddItemRequest, arr2Cap)       == 0x120);
static_assert(offsetof(InvAddItemRequest, arr2Ptr)       == 0x128);
static_assert(offsetof(InvAddItemRequest, arr2Buf)       == 0x130);
static_assert(offsetof(InvAddItemRequest, tail)          == 0x190);
static_assert(sizeof(InvAddItemRequest)                  == 0x1D0);

int      g_slotCalibMode   = 0;  // 0=uncalibrated, 1=ItemDB offset, 2=Catalog prop key, -1=none
int      g_itemDbSlotOff   = 0x18;
uint32_t g_catSlotPropKey  = 0;

__attribute__((noinline)) uintptr_t resolvePedInvSafe(Ped p) {
    if (!g_gameBase || !isExecutableRva(kRvaResolvePed) || !isExecutableRva(kRvaGetPedInvComp)) return 0;
    auto resolvePed = reinterpret_cast<void* (*)(const Ped*)>(g_gameBase + kRvaResolvePed);
    auto getPedInv  = reinterpret_cast<void* (*)(uint32_t)>(g_gameBase + kRvaGetPedInvComp);
    if (setjmp(t_safeJmp) == 0) {
        t_inSafe = true;
        uintptr_t ent = reinterpret_cast<uintptr_t>(resolvePed(&p));
        uintptr_t inv = 0;
        if (ent && isReadable(ent + 0x9C, sizeof(uint32_t))) {
            uint32_t eid = 0;
            memcpy(&eid, reinterpret_cast<const void*>(ent + 0x9C), sizeof(eid));
            inv = reinterpret_cast<uintptr_t>(getPedInv(eid));
        }
        t_inSafe = false;
        return inv;
    }
    return 0;
}

__attribute__((noinline)) uintptr_t lookupItemDbSafe(uint32_t itemHash) {
    if (!g_gameBase || !itemHash || !isExecutableRva(kRvaItemDbLookup)) return 0;
    auto fn = reinterpret_cast<void* (*)(uint32_t, uint32_t)>(g_gameBase + kRvaItemDbLookup);
    if (setjmp(t_safeJmp) == 0) {
        t_inSafe = true;
        uintptr_t res = reinterpret_cast<uintptr_t>(fn(0u, itemHash));
        t_inSafe = false;
        return res;
    }
    return 0;
}

__attribute__((noinline)) uintptr_t lookupCatalogSafe(uint32_t itemHash) {
    if (!g_gameBase || !itemHash || !isExecutableRva(kRvaCatalogLookup)) return 0;
    uintptr_t mgr = 0;
    if (!safeRead(reinterpret_cast<uintptr_t>(g_gameBase) + kRvaCatalogMgrPtr, mgr) || !mgr) return 0;
    auto fn = reinterpret_cast<void* (*)(void*, uint32_t)>(g_gameBase + kRvaCatalogLookup);
    if (setjmp(t_safeJmp) == 0) {
        t_inSafe = true;
        uintptr_t res = reinterpret_cast<uintptr_t>(fn(reinterpret_cast<void*>(mgr), itemHash));
        t_inSafe = false;
        return res;
    }
    return 0;
}

uint32_t readCatalogProp(uintptr_t catEntry, uint32_t targetKey) {
    uintptr_t propHdr = 0;
    if (!catEntry || !safeRead(catEntry, propHdr) || !propHdr) return 0;
    uint16_t cnt = 0;
    uintptr_t arr = 0;
    if (!safeRead(propHdr + 0x10, cnt) || !safeRead(propHdr + 0x08, arr) || !arr || cnt > 256) return 0;
    for (uint16_t i = 0; i < cnt; ++i) {
        uint32_t kv[2]{};
        if (safeRead(arr + static_cast<uintptr_t>(i) * 8, kv) && kv[0] == targetKey) {
            return kv[1];
        }
    }
    return 0;
}

void calibrateGarmentSlotLookup(uint32_t sampleItem, uint32_t sampleSlot) {
    if (g_slotCalibMode != 0 || !sampleItem || !sampleSlot) return;

    // 1. Try ItemDatabase entry offsets 0x00..0x7C
    uintptr_t dbEntry = lookupItemDbSafe(sampleItem);
    if (dbEntry) {
        for (int off = 0; off <= 0x7C; off += 4) {
            uint32_t v = 0;
            if (safeRead(dbEntry + static_cast<uintptr_t>(off), v) && v == sampleSlot) {
                g_slotCalibMode = 1;
                g_itemDbSlotOff = off;
                core::log("wardrobe: calibrated slot lookup -> ItemDB+0x%X (sample=0x%08X slot=0x%08X)",
                          off, sampleItem, sampleSlot);
                return;
            }
        }
    }

    // 2. Try Catalog entry property table
    uintptr_t catEntry = lookupCatalogSafe(sampleItem);
    uintptr_t propHdr = 0;
    if (catEntry && safeRead(catEntry, propHdr) && propHdr) {
        uint16_t cnt = 0;
        uintptr_t arr = 0;
        if (safeRead(propHdr + 0x10, cnt) && safeRead(propHdr + 0x08, arr) && arr && cnt <= 256) {
            for (uint16_t i = 0; i < cnt; ++i) {
                uint32_t kv[2]{};
                if (safeRead(arr + static_cast<uintptr_t>(i) * 8, kv) && kv[1] == sampleSlot) {
                    g_slotCalibMode  = 2;
                    g_catSlotPropKey = kv[0];
                    core::log("wardrobe: calibrated slot lookup -> Catalog prop 0x%08X (sample=0x%08X slot=0x%08X)",
                              kv[0], sampleItem, sampleSlot);
                    return;
                }
            }
        }
    }

    g_slotCalibMode = -1;
    core::log("wardrobe: slot lookup calibration fell back to default (sample=0x%08X slot=0x%08X db=0x%llX cat=0x%llX)",
              sampleItem, sampleSlot,
              static_cast<unsigned long long>(dbEntry),
              static_cast<unsigned long long>(catEntry));
}

uint32_t resolveGarmentSlotHash(uint32_t itemHash) {
    if (g_slotCalibMode == 1) {
        uintptr_t e = lookupItemDbSafe(itemHash);
        uint32_t slot = 0;
        if (e && safeRead(e + static_cast<uintptr_t>(g_itemDbSlotOff), slot) && slot) return slot;
    } else if (g_slotCalibMode == 2) {
        uintptr_t e = lookupCatalogSafe(itemHash);
        uint32_t slot = readCatalogProp(e, g_catSlotPropKey);
        if (slot) return slot;
    }
    // Fallback: check ItemDB+0x18
    uintptr_t e = lookupItemDbSafe(itemHash);
    uint32_t slot = 0;
    if (e && safeRead(e + 0x18, slot) && slot) return slot;
    return 0;
}

__attribute__((noinline)) bool submitWardrobeItemSafe(uintptr_t invPtr,
                                                      uint64_t wardrobeGuidLo,
                                                      uint64_t wardrobeGuidHi,
                                                      uint32_t itemHash,
                                                      uint32_t slotHash,
                                                      uint32_t invalidTx,
                                                      uint32_t& outTxId) {
    outTxId = invalidTx;
    if (!g_gameBase || !invPtr || !itemHash) return false;
    if (!isExecutableRva(kRvaInvAddItem) || !isExecutableRva(kRvaInvAddItemDtor)) return false;

    InvAddItemRequest req{};
    req.vtable = g_gameBase + kRvaInvAddReqVtbl;
    req.itemHash = itemHash;
    req.subPtr   = &req.subItems[0];
    req.arr2Ptr  = &req.arr2Buf[0];

    if (slotHash != 0) {
        req.subCount = 1;
        req.subItems[0].vtable              = g_gameBase + kRvaInvAddSubVtbl;
        req.subItems[0].innerCap            = 1;
        req.subItems[0].innerCount          = 1;
        req.subItems[0].innerPtr            = &req.subItems[0].target;
        req.subItems[0].target.parentGuidLo = wardrobeGuidLo;
        req.subItems[0].target.parentGuidHi = wardrobeGuidHi;
        req.subItems[0].target.slotHash     = slotHash;
    } else {
        req.subCount = 0;
    }

    auto addItemFn = reinterpret_cast<void (*)(void*, uint32_t*, InvAddItemRequest*, uint8_t)>(
        g_gameBase + kRvaInvAddItem);
    auto dtorFn = reinterpret_cast<void (*)(InvAddItemRequest*)>(
        g_gameBase + kRvaInvAddItemDtor);

    uint32_t tx = invalidTx;
    if (setjmp(t_safeJmp) == 0) {
        t_inSafe = true;
        addItemFn(reinterpret_cast<void*>(invPtr), &tx, &req, 0);
        dtorFn(&req);
        t_inSafe = false;
        outTxId = tx;
        return tx != invalidTx;
    }
    core::log("wardrobe: InvAddItem faulted (0x%08lX) item=0x%08X slot=0x%08X", t_fault, itemHash, slotHash);
    return false;
}

}  // namespace

bool isWardrobeGrantAvailable() {
    return core::gameBuild() == kKnownBuild &&
           g_gameBase != nullptr &&
           isExecutableRva(kRvaResolvePed) &&
           isExecutableRva(kRvaGetPedInvComp) &&
           isExecutableRva(kRvaInvAddItem) &&
           isExecutableRva(kRvaInvAddItemDtor);
}

WardrobeGrantResult grantWardrobeGarments(const uint32_t* items, int count) {
    WardrobeGrantResult res{};
    if (!isWardrobeGrantAvailable() || !items || count <= 0) return res;

    Ped p = N::PLAYER_PED_ID();
    if (!p.valid()) return res;

    uintptr_t invPtr = resolvePedInvSafe(p);
    if (!invPtr) return res;

    uint32_t invalidTx = 0;
    if (!safeRead(reinterpret_cast<uintptr_t>(g_gameBase) + kRvaInvalidTx, invalidTx)) return res;

    // Locate Wardrobe root container (cat 4, itemHash == 0x350BCC77)
    uintptr_t wardrobeNode = 0;
    for (int cat : {4, 0, 1, 2, 3, 5, 6, 7, 8, 9, 10, 11, 12}) {
        uintptr_t root = 0;
        if (!safeRead(invPtr + 0x70 + static_cast<uintptr_t>(cat) * 8, root) || !root) continue;
        uintptr_t meta = 0;
        uint32_t hash = 0;
        if (safeRead(root + 0x38, meta) && meta && safeRead(meta + 0x08, hash) && hash == kWardrobeContainerHash) {
            wardrobeNode = root;
            break;
        }
    }
    if (!wardrobeNode) {
        core::log("wardrobe: container 0x%08X not found in PedInventory 0x%llX",
                  kWardrobeContainerHash, static_cast<unsigned long long>(invPtr));
        return res;
    }

    uint64_t guidLo = 0, guidHi = 0;
    uint16_t childCnt = 0;
    uintptr_t childArr = 0;
    if (!safeRead(wardrobeNode + 0x20, guidLo) || !safeRead(wardrobeNode + 0x28, guidHi)) return res;
    safeRead(wardrobeNode + 0x10, childCnt);
    safeRead(wardrobeNode + 0x08, childArr);

    // Collect already-owned garments & calibrate slot lookup from an existing owned piece
    std::unordered_set<uint32_t> owned;
    uint32_t calibItem = 0, calibSlot = 0;
    if (childCnt > 0 && childCnt <= 2048 && childArr) {
        for (uint16_t i = 0; i < childCnt; ++i) {
            uintptr_t ch = 0;
            if (!safeRead(childArr + static_cast<uintptr_t>(i) * 8, ch) || !ch) continue;
            uintptr_t meta = 0;
            uint32_t h = 0, s = 0;
            if (safeRead(ch + 0x38, meta) && meta && safeRead(meta + 0x08, h) && h) {
                owned.insert(h);
                if (!calibItem && safeRead(ch + 0x40, s) && s == 0x025DD593u) {
                    calibItem = h;
                    calibSlot = s;
                }
            }
        }
        if (!calibItem) {
            for (uint16_t i = 0; i < childCnt && !calibItem; ++i) {
                uintptr_t ch = 0;
                uintptr_t meta = 0;
                uint32_t h = 0, s = 0;
                if (safeRead(childArr + static_cast<uintptr_t>(i) * 8, ch) && ch &&
                    safeRead(ch + 0x38, meta) && meta && safeRead(meta + 0x08, h) && h &&
                    safeRead(ch + 0x40, s) && s) {
                    calibItem = h;
                    calibSlot = s;
                }
            }
        }
    }
    if (g_slotCalibMode == 0 && calibItem && calibSlot) {
        calibrateGarmentSlotLookup(calibItem, calibSlot);
    }

    for (int i = 0; i < count; ++i) {
        uint32_t item = items[i];
        if (!item) continue;
        if (owned.count(item)) {
            res.alreadyOwned++;
            continue;
        }
        uint32_t slot = resolveGarmentSlotHash(item);
        uint32_t txId = invalidTx;
        bool ok = submitWardrobeItemSafe(invPtr, guidLo, guidHi, item, slot, invalidTx, txId);
        if (!ok && slot != 0) {
            // Retry with slot=0 (auto-slot) in case the calibrated slot wasn't accepted
            ok = submitWardrobeItemSafe(invPtr, guidLo, guidHi, item, 0, invalidTx, txId);
        }
        if (ok) {
            res.granted++;
            owned.insert(item);
            core::log("wardrobe: granted item=0x%08X slot=0x%08X -> tx=0x%08X", item, slot, txId);
        } else {
            res.unsupported++;
            core::log("wardrobe: skipped/rejected item=0x%08X slot=0x%08X", item, slot);
        }
    }
    return res;
}

void tick() {
    ULONGLONG now = GetTickCount64();

    // 1. Relationship deferred grade synchronization
    if (g_relTask.active && now >= g_relTask.due) {
        RelationTask task = g_relTask;
        g_relTask.active = false;
        int grade = task.points < 21 ? 0 : (task.points < 61 ? 1 : (task.points < 86 ? 2 : 3));
        uintptr_t obj = getRelationshipObject();
        bool ok = false;
        if (obj && obj == task.owner && isWritable(obj + 0x191, 1)) {
            uint8_t blocked = 0;
            if (safeRead(obj + 0x191, blocked)) {
                ok = applyRelationshipGradeSafe(obj, grade, blocked);
            }
        }
        float actual = getRelationshipPoints();
        char buf[96];
        if (ok && actual >= 0.0f) {
            snprintf(buf, sizeof(buf), "%s%.0f (Lv.%d)",
                     task.zh ? "亲密度已同步: " : "Relationship synced: ", actual, grade);
        } else {
            snprintf(buf, sizeof(buf), "%s",
                     task.zh ? "亲密度等级同步未确认" : "Relationship grade sync unconfirmed");
        }
        overlay::toast(buf);
    }

    // 2. Criminal profile staged transitions
    for (int ch = 0; ch < 2; ++ch) {
        auto& task = g_crimTasks[ch];
        if (!task.active || now < task.due) continue;
        int raw = N::VI_GET_CRIMINAL_PROFILE_LEVEL(kCharKeys[ch]);
        int mapped = mapCriminalEnum(raw);
        if (mapped == task.target) {
            task.active = false;
            overlay::toast(task.zh ? "犯罪侧写等级已更新" : "Criminal profile updated");
        } else if (mapped < 0 || task.fallback || (now - task.started) > 20000) {
            task.active = false;
            core::log("progress: criminal profile unconfirmed char=%d target=%d raw=%d", ch, task.target, raw);
            overlay::toast(task.zh ? "犯罪侧写更新未确认" : "Criminal profile update unconfirmed");
        } else if (task.steps >= 6) {
            static constexpr float kScores[4] = {0.0f, -26.0f, -56.0f, -85.0f};
            N::VI_SET_CRIMINAL_PROFILE_SCORE(kCharKeys[ch], kScores[task.target]);
            task.fallback = true;
            task.due      = now + 1500;
        } else {
            if (N::VI_GET_CRIMINAL_PROFILE_STATE(kCharKeys[ch]) == 3) {
                N::VI_RESET_CRIMINAL_PROFILE_STATE(kCharKeys[ch], 0);
            }
            uint32_t action = (mapped > task.target) ? 0xA03E7082u : (raw == 4 ? 0x6D9937B9u : 0x5BF31C91u);
            N::VI_TRIGGER_CRIMINAL_PROFILE_EVENT(kCharKeys[ch], action, Vector3{});
            task.steps++;
            task.due = now + 1500;
        }
    }

    // 3. Pending weapon acquisition confirmation & queue drain
    if (g_pendingWeap.active) {
        Ped p = N::PLAYER_PED_ID();
        if (!p.valid() || p != g_pendingWeap.ped || !N::DOES_ENTITY_EXIST(p)) {
            g_pendingWeap.active = false;
            overlay::toast(g_pendingWeap.zh ? "角色已切换，武器获取中断" : "Character changed; weapon request stopped");
        } else if (N::HAS_PED_GOT_WEAPON(p, g_pendingWeap.hash, 0, FALSE)) {
            if (g_pendingWeap.autoEquip) {
                N::SET_CURRENT_PED_WEAPON(p, g_pendingWeap.hash, TRUE, 0, FALSE, FALSE, 4);
                N::REFILL_AMMO_IN_CURRENT_PED_WEAPON(p);
            }
            overlay::toast((g_pendingWeap.zh ? "已刷出武器: " : "Weapon acquired: ") + g_pendingWeap.label);
            g_pendingWeap.active = false;
        } else if (now >= g_pendingWeap.deadline) {
            core::log("progress: weapon 0x%08X (%s) timed out", g_pendingWeap.hash, g_pendingWeap.label.c_str());
            overlay::toast((g_pendingWeap.zh ? "武器入库等待超时: " : "Weapon timed out: ") + g_pendingWeap.label);
            g_pendingWeap.active = false;
        }
    }
    if (!g_pendingWeap.active && !g_weapQueue.empty()) {
        startNextQueuedWeapon();
    }
}

}  // namespace progress
