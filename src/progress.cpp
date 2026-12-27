#include "progress.h"
#include "core.h"
#include "natives.h"
#include "overlay.h"
#include "spawn.h"
#include "weapons.h"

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
#include <unordered_map>

namespace progress {

namespace {

constexpr uint32_t kKnownBuild = 1794606036u;

// Protagonist keys & stat scopes (0 = Lucia, 1 = Jason)
constexpr uint32_t kFitnessRecords[2]      = {0xD058819Fu, 0x072B3FF4u};
constexpr uint32_t kCharKeys[2]            = {0x2FE5AF54u, 0x257E5BACu};
constexpr uint32_t kCharScopes[2]          = {0xB3634B85u, 0x25350E5Cu};
constexpr uint64_t kCharModels[2]          = {0x6B13B6B43F959856ull, 0xFBF1DAE41545B75Dull};  // Lucia, Jason
// Verified GTA VI 1.0.2.1 ped attribute indices:
//   29 (0x1D) = Muscle (triggers OnMuscleAttrChanged -> 'muscle' 0xBA36579A)
//   30 (0x1E) = Health  (0x9DCAFF51)
//   31 (0x1F) = Stamina (0xBCE54899)
//   32 (0x20) = Melee   (0x5370CE85)
//   33 (0x21) = Focus   (0x3FCF821A)
constexpr int      kPedAttrIdx[kAttrCount] = {29, 30, 31, 32, 33};
constexpr uint32_t kAttrItems[kAttrCount]  = {0u, 0x9DCAFF51u, 0xBCE54899u, 0x5370CE85u, 0x3FCF821Au};
constexpr uint32_t kStatKinds[2]           = {0xE118B47Eu, 0x87F41B44u};  // rank, points

// Scarlett 1.0.2.1 verified RVAs
constexpr uintptr_t kRvaRelationshipObj = 0x0A94B7A8u;
constexpr uintptr_t kRvaInvalidTx       = 0x0AB3CD80u;
constexpr uintptr_t kRvaResolvePed      = 0x0526E340u;
constexpr uintptr_t kRvaGetAttrStruct   = 0x0070BB10u;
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
constexpr uint64_t kNatCharacterId      = 0x0CDE8ACB5D22736Dull;
constexpr uint64_t kNatCharacterRank    = 0x5BEA2E0B99571F5Aull;
constexpr uint64_t kNatCrimScore        = 0x4FA3A918D3A62600ull;
constexpr uint64_t kNatCrimLevel        = 0x6FD083FFCF8D1155ull;
constexpr uint64_t kNatCrimState        = 0x8E7E5529D775CC9Full;
constexpr uint64_t kNatCrimReset        = 0xB99BA0E3611EFFBBull;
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

struct RelationTask {
    bool      active = false;
    int       points = 0;
    bool      zh     = true;
    uintptr_t owner  = 0;
    ULONGLONG due    = 0;
};

struct WeaponQueueItem {
    Ped owner{};
    Hash hash = 0;
    uint32_t ammoQty = 0;
    std::string label;
    bool autoEquip = false;
    bool zh = true;
};

struct PendingWeapon {
    WeaponQueueItem item{};
    bool equipping = false;
    ULONGLONG deadline = 0;
};

uint8_t* g_gameBase = nullptr;

RelationTask                g_relTask;
PendingWeapon               g_pendingWeap;
std::deque<WeaponQueueItem> g_weapQueue;

thread_local volatile bool t_inSafe = false;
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
        return core::lastNativeSucceeded();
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
        return core::lastNativeSucceeded();
    }
    if (isWritable(obj + 0x191, 1)) {
        *reinterpret_cast<uint8_t*>(obj + 0x191) = blocked;
    }
    return false;
}

Hash currentWeapon(Ped p) {
    alignas(16) uint64_t data[2]{};
    if (!N::GET_CURRENT_PED_WEAPON(p, reinterpret_cast<Any>(data), 0, FALSE)) return 0;
    return static_cast<Hash>(data[0]);
}

int ammoLimit(Ped p, Hash weapon, uint32_t defaultQty = 0) {
    alignas(16) int count[4]{};
    const bool known = N::GET_MAX_AMMO(p, count, weapon) && count[0] > 0;
    const int amount = known ? count[0] : static_cast<int>(defaultQty);
    return amount > 0 && amount <= 100000 ? amount : 0;
}

bool setAmmo(Ped p, Hash type, int amount, bool equipped) {
    N::SET_PED_AMMO_BY_TYPE(p, type, amount);
    if (N::GET_PED_AMMO_BY_TYPE(p, type) >= amount) return true;
    if (!equipped) return false;
    N::REFILL_AMMO_IN_CURRENT_PED_WEAPON(p);
    return N::GET_PED_AMMO_BY_TYPE(p, type) >= amount;
}

bool fillAmmo(Ped p, Hash weapon, uint32_t defaultQty = 0, bool equipped = false) {
    const Hash type = N::GET_PED_AMMO_TYPE_FROM_WEAPON(p, weapon);
    if (!type) return false;
    const int amount = ammoLimit(p, weapon, defaultQty);
    if (!amount) return false;
    const int current = N::GET_PED_AMMO_BY_TYPE(p, type);
    if (!core::lastNativeSucceeded() || current < 0) return false;
    return current >= amount || setAmmo(p, type, amount, equipped);
}

bool weaponQueueBusy() {
    return g_pendingWeap.deadline || !g_weapQueue.empty() || spawn::weaponGrantPending();
}

bool readyForAmmo(Ped p) {
    return p.valid() && p == N::PLAYER_PED_ID() && !N::IS_PLAYER_SWITCH_IN_PROGRESS() &&
           N::DOES_ENTITY_EXIST(p) && !N::IS_ENTITY_DEAD(p) && !N::IS_PED_DEAD_OR_DYING(p, TRUE);
}

bool hasWeapon(Ped p, Hash weapon) {
    return N::IS_PED_CARRYING_WEAPON(p, weapon) || N::HAS_PED_GOT_WEAPON(p, weapon, 0, FALSE);
}

void tickWeapons(ULONGLONG now) {
    const bool waiting = spawn::weaponGrantPending();
    if (g_weapQueue.empty() && !g_pendingWeap.deadline) return;
    const Ped p = N::PLAYER_PED_ID();
    auto& job = g_pendingWeap;
    if (!job.deadline) {
        if (waiting) return;
        job.item = std::move(g_weapQueue.front());
        g_weapQueue.pop_front();
    }
    const auto& item = job.item;
    const auto finish = [&](const char* zh, const char* en) {
        overlay::toast((item.zh ? zh : en) + item.label);
        job = {};
    };
    if (p != item.owner || !p.valid() || !N::DOES_ENTITY_EXIST(p) || N::IS_PLAYER_SWITCH_IN_PROGRESS()) {
        g_weapQueue.clear();
        return finish("角色已切换，已中止武器队列: ", "Character changed. Queue cancelled: ");
    }
    if (job.equipping) {
        if (currentWeapon(p) == item.hash) {
            finish("已装备: ", "Equipped: ");
        } else if (now >= job.deadline) {
            finish("已持有，未能装备: ", "Owned but not equipped: ");
        }
        return;
    }
    if (waiting) {
        if (now >= job.deadline) {
            g_weapQueue.clear();
            finish("发放超时，队列已停止: ", "Grant timed out. Queue stopped: ");
        }
        return;
    }
    if (N::IS_PED_CARRYING_WEAPON(p, item.hash) || (!item.autoEquip && hasWeapon(p, item.hash))) {
        fillAmmo(p, item.hash, item.ammoQty);
        if (!item.autoEquip) return finish("已持有: ", "Owned: ");
        N::SET_CURRENT_PED_WEAPON(p, item.hash, TRUE, 0, FALSE, FALSE, 0);
        job.equipping = true;
        job.deadline = now + 1200;
    } else if (!job.deadline) {
        if (!spawn::startWeaponGrant(p, item.hash))
            return finish("无法提交武器请求: ", "Weapon request failed: ");
        job.deadline = now + 5000;
    } else if (now >= job.deadline) {
        if (hasWeapon(p, item.hash)) return finish("已持有，未能装备: ", "Owned but not equipped: ");
        finish("未确认入库，请检查武器栏空间: ", "Not acquired. Check free weapon slots: ");
    }
}

}  // namespace

void init(uint8_t* gameBase) {
    if (!core::registerExceptionHandler(progressVehHandler)) return;
    g_gameBase = gameBase;
    core::log("progress: initialized (build=%u, fitness=%d, criminal=%d, relation=%d, weapon=%d)",
              core::gameBuild(),
              isFitnessAvailable() ? 1 : 0,
              isCriminalProfileAvailable() ? 1 : 0,
              isRelationshipAvailable() ? 1 : 0,
              isWeaponSpawnerAvailable() ? 1 : 0);
}

struct PedAttrState {
    bool    valid      = false;
    int32_t baseRank   = 0;
    int32_t bonusRank  = 0;
    int32_t maxRank    = 0;
    int32_t tableMax   = 0;
    int32_t points     = 0;
};

int g_knownMaxRank[kAttrCount] = {100, 100, 100, 100, 100};

__attribute__((noinline)) PedAttrState inspectPedAttrSafe(Ped p, int pedAttrIdx) {
    PedAttrState st{};
    if (!g_gameBase || core::gameBuild() != kKnownBuild || !p.valid() || pedAttrIdx < 0 || pedAttrIdx >= 37) {
        return st;
    }
    if (!isExecutableRva(kRvaResolvePed) || !isExecutableRva(kRvaGetAttrStruct)) return st;

    auto resolvePed    = reinterpret_cast<void* (*)(const Ped*)>(g_gameBase + kRvaResolvePed);
    auto getAttrStruct = reinterpret_cast<void* (*)(void*, int)>(g_gameBase + kRvaGetAttrStruct);

    if (setjmp(t_safeJmp) == 0) {
        t_inSafe = true;
        void* ent  = resolvePed(&p);
        uintptr_t attr = ent ? reinterpret_cast<uintptr_t>(getAttrStruct(ent, pedAttrIdx)) : 0;
        if (attr && isReadable(attr, 0x30)) {
            int32_t baseR = 0, bonusR = 0, maxR = 0, pts = 0;
            memcpy(&baseR,  reinterpret_cast<const void*>(attr + 0x18), 4);
            memcpy(&bonusR, reinterpret_cast<const void*>(attr + 0x1C), 4);
            memcpy(&maxR,   reinterpret_cast<const void*>(attr + 0x28), 4);
            memcpy(&pts,    reinterpret_cast<const void*>(attr + 0x2C), 4);

            int32_t tblMax = maxR;
            uintptr_t meta = 0;
            memcpy(&meta, reinterpret_cast<const void*>(attr + 0x10), 8);
            if (meta && isReadable(meta + 0x10, 8)) {
                uintptr_t rankTbl = 0;
                memcpy(&rankTbl, reinterpret_cast<const void*>(meta + 0x10), 8);
                if (rankTbl && isReadable(rankTbl + 0x10, 2)) {
                    uint16_t cnt = 0;
                    memcpy(&cnt, reinterpret_cast<const void*>(rankTbl + 0x10), 2);
                    if (cnt > 1 && cnt <= 1024) {
                        tblMax = static_cast<int32_t>(cnt - 1);
                    }
                }
            }

            st.valid = baseR >= 0 && baseR <= 1000 && std::abs(int64_t(bonusR)) <= 1000 &&
                       maxR >= 0 && maxR <= 1000 && tblMax > 0 && tblMax <= 1000;
            st.baseRank  = baseR;
            st.bonusRank = bonusR;
            st.maxRank   = maxR;
            st.tableMax  = std::max(tblMax, maxR);
            st.points    = pts;
        }
        t_inSafe = false;
    } else {
        core::log("progress: inspectPedAttrSafe faulted (0x%08lX) attr=%d", t_fault, pedAttrIdx);
        st.valid = false;
    }
    return st;
}

bool isFitnessAvailable() {
    return core::gameBuild() == kKnownBuild && core::nativeExists(kNatCharacterId) &&
           core::nativeExists(kNatCharacterRank) && core::nativeExists(kNatAttrRankSet);
}

namespace {

bool activeLead(Ped p, int character) {
    if (!p.valid() || !N::DOES_ENTITY_EXIST(p)) return false;
    const auto record = N::VI_GET_PLAYER_CHARACTER_HASH(N::GET_PLAYER_INDEX());
    return record ? record == kFitnessRecords[character] : N::GET_ENTITY_MODEL(p) == kCharModels[character];
}

bool validRank(int rank) { return rank >= 0 && rank <= 1000; }

void syncRankStat(int character, int attrSlot, int rank, const PedAttrState& live) {
    // Gym levels are a separate progression system, not character ranks.
    if (!kAttrItems[attrSlot]) return;
    auto sync = [&](Hash kind, int value) {
        alignas(16) StatId id{kind, kAttrItems[attrSlot], kCharScopes[character], -1};
        Any key = reinterpret_cast<Any>(&id);
        if (N::VI_STAT_ID_IS_VALID(key)) N::VI_STAT_ID_SET_INT(key, value);
    };
    sync(kStatKinds[0], rank);
    if (live.valid && live.points >= 0) sync(kStatKinds[1], live.points);
}

}  // namespace

FitnessInfo getFitnessInfo(int character, int attrSlot) {
    if (!isFitnessAvailable() || character < 0 || character > 1 || attrSlot < 0 || attrSlot >= kAttrCount ||
        N::IS_PLAYER_SWITCH_IN_PROGRESS()) return {};
    const int attr = kPedAttrIdx[attrSlot];
    const Ped p = N::PLAYER_PED_ID();
    int rank = -1;
    if (activeLead(p, character)) {
        const auto live = inspectPedAttrSafe(p, attr);
        if (live.valid) {
            g_knownMaxRank[attrSlot] = live.tableMax;
            rank = std::max(0, live.baseRank + live.bonusRank);
        } else if (core::nativeExists(kNatAttrRankGet)) {
            rank = N::GET_ATTRIBUTE_RANK(p, attr);
            if (!core::lastNativeSucceeded()) rank = -1;
        }
    }
    if (!validRank(rank)) {
        const int id = N::VI_GET_CHARACTER_ID(kFitnessRecords[character]);
        if (id < 0 || !core::lastNativeSucceeded()) return {};
        rank = N::VI_GET_CHAR_ATTRIBUTE_RANK(id, attr);
        if (!core::lastNativeSucceeded()) return {};
    }
    if (!validRank(rank)) return {};
    const int maxRank = g_knownMaxRank[attrSlot];
    return {rank, maxRank, std::clamp(int(std::lround(rank * 100.0 / maxRank)), 0, 100)};
}

int getFitnessRank(int character, int attrSlot) {
    return getFitnessInfo(character, attrSlot).pct;
}

std::string setFitnessRank(int character, int attrSlot, int pct, bool zh) {
    if (!isFitnessAvailable()) return zh ? "健身属性接口未就绪" : "Fitness natives unavailable";
    if (character < 0 || character > 1 || attrSlot < 0 || attrSlot >= kAttrCount)
        return zh ? "参数无效" : "Invalid argument";
    const Ped p = N::PLAYER_PED_ID();
    if (!p.valid() || N::IS_PLAYER_SWITCH_IN_PROGRESS()) return zh ? "主角未就绪" : "Character not ready";
    const int id = N::VI_GET_CHARACTER_ID(kFitnessRecords[character]);
    const int attr = kPedAttrIdx[attrSlot];
    if (id < 0 || !core::lastNativeSucceeded() ||
        !validRank(N::VI_GET_CHAR_ATTRIBUTE_RANK(id, attr)) || !core::lastNativeSucceeded())
        return zh ? "无法读取目标角色的属性" : "Character attribute unavailable";
    const bool active = activeLead(p, character);
    if (active) {
        const auto before = inspectPedAttrSafe(p, attr);
        if (before.valid) g_knownMaxRank[attrSlot] = before.tableMax;
    }
    const int target = int(std::lround(std::clamp(pct, 0, 100) * g_knownMaxRank[attrSlot] / 100.0));
    const char* unconfirmed = zh ? "游戏未确认目标属性，请检查当前等级" : "Rank unconfirmed. Check the current value.";
    N::VI_SET_CHAR_ATTRIBUTE_RANK(id, attr, target);
    if (!core::lastNativeSucceeded()) return unconfirmed;
    if (active && core::nativeExists(kNatAttrBaseRankSet)) {
        N::SET_ATTRIBUTE_BASE_RANK(p, attr, target);
        if (!core::lastNativeSucceeded()) return unconfirmed;
    }
    const int recorded = N::VI_GET_CHAR_ATTRIBUTE_RANK(id, attr);
    if (!core::lastNativeSucceeded()) return unconfirmed;
    const auto live = active ? inspectPedAttrSafe(p, attr) : PedAttrState{};
    int observed = recorded;
    if (live.valid) observed = live.baseRank;
    else if (active && core::nativeExists(kNatAttrRankGet)) {
        observed = N::GET_ATTRIBUTE_RANK(p, attr);
        if (!core::lastNativeSucceeded()) return unconfirmed;
    }
    core::log("progress: character=%d attribute=%d target=%d stored=%d live=%d",
              character, attr, target, recorded, observed);
    if (recorded != target || observed != target) return unconfirmed;
    syncRankStat(character, attrSlot, recorded, live);
    if (active) {
        int maxHp = N::GET_ENTITY_MAX_HEALTH(p, FALSE);
        if (maxHp > 0) N::SET_ENTITY_HEALTH(p, maxHp, Entity{}, FALSE, FALSE);
        for (int i = 0; i < 6; ++i) {
            const float maximum = N::VI_GET_PED_VITAL_MAX(p, i);
            if (maximum > 0.0f) N::VI_SET_PED_VITAL(p, maximum, i);
        }
    }
    return "";
}

std::string setAllFitnessRanks(int character, const int pcts[kAttrCount], bool zh) {
    if (!isFitnessAvailable()) return zh ? "健身/属性原生接口未就绪" : "Fitness natives unavailable";
    if (character < 0 || character > 1 || !pcts) return zh ? "参数无效" : "Invalid argument";
    std::string lastErr;
    for (int i = 0; i < kAttrCount; ++i) {
        std::string err = setFitnessRank(character, i, pcts[i], zh);
        if (!err.empty()) lastErr = err;
    }
    return lastErr;
}

bool isCriminalProfileAvailable() {
    return core::nativeExists(kNatCrimScore) && core::nativeExists(kNatCrimLevel) &&
           core::nativeExists(kNatCrimState) && core::nativeExists(kNatCrimReset);
}

int getCriminalProfileLevel(int character) {
    if (!isCriminalProfileAvailable() || character < 0 || character > 1) return -1;
    const Hash key = kCharKeys[character];
    if (N::VI_GET_CRIMINAL_PROFILE_STATE(key) == 3) return kIrredeemable;
    if (!core::lastNativeSucceeded()) return -1;
    return mapCriminalEnum(N::VI_GET_CRIMINAL_PROFILE_LEVEL(key));
}

std::string setCriminalProfileLevel(int character, int targetLevel, bool zh) {
    if (!isCriminalProfileAvailable()) return zh ? "犯罪侧写接口未就绪" : "Criminal profile natives unavailable";
    if (character < 0 || character > 1 || targetLevel < 0 || targetLevel >= kProfileCount)
        return zh ? "参数无效" : "Invalid argument";
    if (!N::PLAYER_PED_ID().valid() || N::IS_PLAYER_SWITCH_IN_PROGRESS())
        return zh ? "主角未就绪" : "Character not ready";
    const Hash key = kCharKeys[character];
    const char* unconfirmed = zh ? "游戏未确认犯罪侧写变更" : "Criminal profile change unconfirmed";
    // Irredeemable overrides the score band until the condition is cleared.
    if (targetLevel == kIrredeemable) {
        N::VI_RESET_CRIMINAL_PROFILE_STATE(key, 3);
    } else {
        constexpr float scores[] = {0.0f, -26.0f, -56.0f, -85.0f};
        const int state = N::VI_GET_CRIMINAL_PROFILE_STATE(key);
        if (!core::lastNativeSucceeded()) return unconfirmed;
        if (state != 0) {
            N::VI_RESET_CRIMINAL_PROFILE_STATE(key, 0);
            if (!core::lastNativeSucceeded()) return unconfirmed;
        }
        N::VI_SET_CRIMINAL_PROFILE_SCORE(key, scores[targetLevel]);
    }
    if (!core::lastNativeSucceeded() || getCriminalProfileLevel(character) != targetLevel) return unconfirmed;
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
    return core::lastNativeSucceeded() && std::isfinite(v) && v >= 0.0f && v <= 100.0f ? v : -1.0f;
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

    if (low < 0 || high > 100 || low > high || blocked > 1)
        return zh ? "亲密度范围异常，已取消调整" : "Invalid relationship bounds";
    g_relTask = {};
    if (!applyRelationshipPointsSafe(obj, points, high, low, blocked)) {
        core::log("progress: relationship update failed");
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
    return core::gameBuild() == kKnownBuild && core::nativeExists(kNatHasWeapon) &&
           core::nativeExists(kNatIsWeaponValid) && core::nativeExists(kNatSetCurrWeapon) &&
           core::nativeExists(0xF6B90B9A3B4F8493ull);
}

bool ownsWeapon(uint32_t weaponHash) {
    Ped p = N::PLAYER_PED_ID();
    return p.valid() && hasWeapon(p, weaponHash);
}

std::string requestWeapon(uint32_t weaponHash, uint32_t ammoQty, const std::string& label,
                          bool autoEquip, bool zh) {
    if (!isWeaponSpawnerAvailable()) return zh ? "刷武器模块未就绪" : "Weapon spawner unavailable";
    Ped p = N::PLAYER_PED_ID();
    if (!p.valid() || N::IS_PLAYER_SWITCH_IN_PROGRESS()) return zh ? "主角未就绪" : "Character not ready";
    if (!N::IS_WEAPON_VALID(weaponHash)) return zh ? "当前版本不支持该武器" : "Weapon unavailable";
    if (!g_pendingWeap.deadline && spawn::weaponGrantPending())
        return zh ? "请等待武器发放完成" : "Wait for the weapon queue";
    auto merge = [&](WeaponQueueItem& other) {
        if (p != other.owner || weaponHash != other.hash) return false;
        other.autoEquip |= autoEquip;
        other.ammoQty = std::max(other.ammoQty, ammoQty);
        return true;
    };
    if (g_pendingWeap.deadline && merge(g_pendingWeap.item)) return "";
    for (auto& queued : g_weapQueue)
        if (merge(queued)) return "";
    g_weapQueue.push_back({p, weaponHash, ammoQty, label, autoEquip, zh});
    return "";
}

std::string refillCurrentWeaponAmmo(bool zh) {
    if (weaponQueueBusy()) return zh ? "请等待武器发放完成" : "Wait for the weapon queue";
    const Ped p = N::PLAYER_PED_ID();
    if (!readyForAmmo(p)) return zh ? "主角未就绪" : "Character not ready";
    const auto weapon = currentWeapon(p);
    if (!weapon || !N::GET_PED_AMMO_TYPE_FROM_WEAPON(p, weapon))
        return zh ? "请先装备可补弹的武器" : "Equip a weapon that uses ammo";
    if (!fillAmmo(p, weapon, 0, true))
        return zh ? "未能确认弹药补充" : "Ammo refill unconfirmed";
    return "";
}

std::string refillCarriedAmmo(bool zh) {
    if (weaponQueueBusy()) return zh ? "请等待武器发放完成" : "Wait for the weapon queue";
    const Ped p = N::PLAYER_PED_ID();
    if (!readyForAmmo(p)) return zh ? "主角未就绪" : "Character not ready";

    // Weapons can share a reserve. Query the equipped weapon even if it is outside the catalog.
    std::unordered_map<Hash, int> limits;
    const auto collect = [&](Hash weapon) {
        const Hash type = N::GET_PED_AMMO_TYPE_FROM_WEAPON(p, weapon);
        if (type) {
            int& limit = limits[type];
            limit = std::max(limit, ammoLimit(p, weapon));
        }
        return type;
    };
    const Hash equipped = currentWeapon(p);
    const Hash equippedType = equipped && N::IS_WEAPON_VALID(equipped) ? collect(equipped) : 0;
    for (const auto& cat : kWeaponCategories) {
        for (int i = 0; i < cat.count; ++i) {
            const auto hash = cat.weapons[i].hash;
            if (hash != equipped && N::IS_WEAPON_VALID(hash) && N::IS_PED_CARRYING_WEAPON(p, hash)) collect(hash);
        }
    }
    if (!readyForAmmo(p)) return zh ? "角色已切换，补弹中止" : "Character changed. Refill cancelled";
    if (limits.empty()) return zh ? "随身没有可补弹的武器" : "No carried weapons use ammo";
    int filled = 0, full = 0, skipped = 0;
    for (const auto& [type, limit] : limits) {
        const int current = N::GET_PED_AMMO_BY_TYPE(p, type);
        if (!limit || !core::lastNativeSucceeded() || current < 0) ++skipped;
        else if (current >= limit) ++full;
        else if (setAmmo(p, type, limit, type == equippedType)) ++filled;
        else ++skipped;
    }
    char message[128];
    snprintf(message, sizeof(message), zh ? "弹药种类：补满 %d，已满 %d，未确认 %d" : "Ammo: %d filled, %d full, %d unconfirmed",
             filled, full, skipped);
    return message;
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

enum class GrantStatus { Unavailable, Submitted, Rejected, Unconfirmed };

__attribute__((noinline)) GrantStatus submitWardrobeItemSafe(uintptr_t invPtr,
                                                             uint64_t wardrobeGuidLo,
                                                             uint64_t wardrobeGuidHi,
                                                             uint32_t itemHash,
                                                             uint32_t slotHash,
                                                             uint32_t invalidTx,
                                                             uint32_t& outTxId) {
    outTxId = invalidTx;
    if (!g_gameBase || !invPtr || !itemHash || !isExecutableRva(kRvaInvAddItem) ||
        !isExecutableRva(kRvaInvAddItemDtor)) return GrantStatus::Unavailable;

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
        return tx != invalidTx ? GrantStatus::Submitted : GrantStatus::Rejected;
    }
    core::log("wardrobe: InvAddItem faulted (0x%08lX) item=0x%08X slot=0x%08X", t_fault, itemHash, slotHash);
    return GrantStatus::Unconfirmed;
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
    res.unsupported = std::max(0, count);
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
    if ((!guidLo && !guidHi) || !safeRead(wardrobeNode + 0x10, childCnt) || childCnt > 2048 ||
        !safeRead(wardrobeNode + 0x08, childArr) || (childCnt && !childArr)) return res;

    // Collect already-owned garments & calibrate slot lookup from an existing owned piece
    std::unordered_set<uint32_t> owned;
    uint32_t calibItem = 0, calibSlot = 0;
    if (childCnt > 0 && childCnt <= 2048 && childArr) {
        for (uint16_t i = 0; i < childCnt; ++i) {
            uintptr_t ch = 0;
            if (!safeRead(childArr + static_cast<uintptr_t>(i) * 8, ch)) return res;
            if (!ch) continue;
            uintptr_t meta = 0;
            uint32_t h = 0, s = 0;
            if (!safeRead(ch + 0x38, meta) || !meta || !safeRead(meta + 0x08, h) || !h) return res;
            owned.insert(h);
            if (!calibItem && safeRead(ch + 0x40, s) && s == 0x025DD593u) {
                calibItem = h;
                calibSlot = s;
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

    // Suppress duplicate submissions briefly, then trust the live wardrobe.
    static std::unordered_map<Hash, ULONGLONG> pending;
    static Ped owner{};
    const auto now = GetTickCount64();
    if (owner != p) {
        owner = p;
        pending.clear();
    }
    std::erase_if(pending, [&](const auto& entry) { return now >= entry.second || owned.count(entry.first); });
    res.unsupported = 0;
    for (int i = 0; i < count; ++i) {
        const Hash item = items[i];
        if (!item) {
            ++res.unsupported;
            continue;
        }
        if (owned.count(item)) {
            ++res.alreadyOwned;
            continue;
        }
        if (pending.count(item)) {
            ++res.pending;
            continue;
        }
        uint32_t slot = resolveGarmentSlotHash(item);
        uint32_t txId = invalidTx;
        auto status = submitWardrobeItemSafe(invPtr, guidLo, guidHi, item, slot, invalidTx, txId);
        if (status == GrantStatus::Rejected && slot != 0) {
            slot = 0;
            status = submitWardrobeItemSafe(invPtr, guidLo, guidHi, item, slot, invalidTx, txId);
        }
        if (status == GrantStatus::Unconfirmed) {
            // The transaction may have been accepted before cleanup failed.
            pending[item] = now + 3000;
            ++res.pending;
            res.unsupported += count - i - 1;
            break;
        }
        if (status == GrantStatus::Submitted) {
            ++res.submitted;
            pending[item] = now + 3000;
            core::log("wardrobe: submitted item=0x%08X slot=0x%08X -> tx=0x%08X", item, slot, txId);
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
        if (obj && obj == task.owner && isWritable(obj + 0x191, 1) &&
            std::abs(getRelationshipPoints() - task.points) < 0.5f) {
            uint8_t blocked = 0;
            if (safeRead(obj + 0x191, blocked) && blocked <= 1) {
                ok = applyRelationshipGradeSafe(obj, grade, blocked);
            }
        }
        float actual = getRelationshipPoints();
        char buf[96];
        if (ok && std::abs(actual - task.points) < 0.5f) {
            snprintf(buf, sizeof(buf), "%s%.0f (Lv.%d)",
                     task.zh ? "亲密度已同步: " : "Relationship synced: ", actual, grade);
        } else {
            snprintf(buf, sizeof(buf), "%s",
                     task.zh ? "亲密度等级同步未确认" : "Relationship grade sync unconfirmed");
        }
        overlay::toast(buf);
    }

    tickWeapons(now);
}

}  // namespace progress
