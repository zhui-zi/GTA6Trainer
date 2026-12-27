#include "spawn.h"
#include "core.h"
#include "natives.h"
#include "overlay.h"
#include "progress.h"

#include <windows.h>
#include <intrin.h>

#include <algorithm>
#include <csetjmp>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace spawn {

namespace {

constexpr uint64_t kVehicleTask        = 0xB160382E3F59FF92ull;
constexpr uint64_t kLookTask           = 0xFB5F29C7C0D2C90Full;
constexpr uint64_t kCreateVehicle      = 0xE964952958DEF7B3ull;
constexpr uint64_t kFinalizeAppearance = 0x7CB2C44217AD78A0ull;
constexpr uint64_t kApplyAppearance    = 0xCB938A84ADA7AA53ull;
constexpr uint32_t kTaskGenericId      = 0x8000002Fu;
constexpr uint32_t kLookTaskModIdx     = 0x0F80u;
constexpr uint32_t kBaseVariantHash    = 0x44E21C90u;  // joaat("base")
constexpr uint64_t kJasonModelKey      = 0xFBF1DAE41545B75Dull;  // player_story000_01
constexpr uint64_t kLuciaModelKey      = 0x6B13B6B43F959856ull;  // player_story000_00
constexpr uint32_t kRolePoliceVehicles = 0x970DA494u;
constexpr uint32_t kSetPolicePatrol    = 0xE7E465F8u;  // Trace-proven police Lowline/Montagne set
constexpr uint32_t kKnownBuild             = 1794606036u;
constexpr uintptr_t kRvaEntityMapGroupCount = 0x07445E40u;
constexpr uintptr_t kRvaEntityMapGroups     = 0x07445E48u;
constexpr size_t    kEntityMapGroupStride   = 0x190u;
constexpr uintptr_t kRvaResolvePed          = 0x0526E340u;
constexpr uintptr_t kRvaGetPedAppearance    = 0x050A16E0u;
constexpr uintptr_t kRvaUnhidePedSlot       = 0x027AB790u;
// Anatomy slots returned by GetGenitalsSlots (0x143E4C1A0) and default anatomy items
// from the game's nude-body helper (0x142774420, build 1794606036).
constexpr uint32_t  kSlotGenitals           = 0xB2E7C4A5u;  // joaat("genitals")
constexpr uint32_t  kSlotAnatomyAux         = 0x2A7A13A4u;  // paired anatomy slot in 0x143E4C1A0
constexpr uint32_t  kJasonGenitalsItem      = 0x7D49E472u;  // slot 0x2A7A13A4 (Jason, child of 0x8D68149D)
constexpr uint32_t  kGenericMaleGenitalsItem = 0x8D68149Du; // slot 0x2A7A13A4 (generic male parent)
constexpr uint32_t  kMaleAnatomyPairItem    = 0x76978833u;  // paired male anatomy item
constexpr uint32_t  kFemaleAnatomyItems[3][2] = {
    {0xC8BC4E01u, 0x5BA5864Bu},
    {0xA228CC57u, 0x1058A252u},
    {0x560BFB65u, 0xC4A50FF5u},
};
constexpr int       kSettleAllowNudeFlags   = 0x1A6;        // suppress modesty underwear auto-fill on slot removal
constexpr ULONGLONG kTaskWaitMs = 12000;
constexpr ULONGLONG kModelWaitMs = 5000;
constexpr std::size_t kLateLimit = 8;

using PinFn   = void (*)(void*, void*);
using UnpinFn = void (*)(void*, void*);

uint8_t* g_gameBase = nullptr;
uint8_t* g_gameEnd  = nullptr;
uint8_t* g_pinFn    = nullptr;
uint8_t* g_unpinFn  = nullptr;
int      g_tlsSlot  = -1;

uint64_t g_cachedProg      = 0;
uint32_t g_cachedVehToken  = 0;
uint32_t g_cachedLookToken = 0;
uint64_t g_weaponTask[4]{};

struct PendingVehSpawn {
    uint64_t    holder[4]{};
    uint64_t    model = 0;
    uint32_t    popSet = 0;
    uint32_t    popEntry = 0;
    Ped         owner{};
    Vehicle     previous{};
    VehKind     kind = VehKind::Ground;
    bool        warp = false;
    bool        zh = true;
    std::string label;
    ULONGLONG   deadline = 0;
    ULONGLONG   nextRequest = 0;
};

struct SettlingVehicle {
    Vehicle     veh{};
    Vehicle     previous{};
    Ped         owner{};
    VehKind     kind = VehKind::Ground;
    bool        warp = false;
    bool        zh = true;
    int         frames = 0;
    ULONGLONG   deadline = 0;
};

enum class LookRestore { None, Player, Target };

// The game still owns running tasks. Keep their pins until a terminal status.
struct LateTask {
    uint64_t holder[4]{};
    uint64_t model = 0;
    uint32_t request = 0;
    Ped      lookTarget{};
    LookRestore restore = LookRestore::None;
};
std::vector<LateTask> g_late;

enum class LookPhase { Idle, Finalizing, Applying };

struct PendingLook {
    LookPhase   phase          = LookPhase::Idle;
    LookRestore restore        = LookRestore::None;
    uint32_t    req            = 0;
    Ped         targetPed{};
    bool        isPlayerTarget = true;
    bool        unhideAnatomy  = false;
    uint64_t    holder[4]      = {};
    std::string label;
    bool        zh             = true;
    ULONGLONG   deadline       = 0;
    std::vector<Hash> grants;
};

PendingVehSpawn              g_pendingVeh;
std::vector<SettlingVehicle> g_settlingVehs;
Vehicle                      g_lastSpawnedVeh{};
std::vector<Vehicle>         g_policeVehs;

struct SavedLookSlot {
    bool     valid = false;
    uint32_t req   = 0;
    uint64_t model = 0;
};

struct SavedTargetLook {
    bool                  valid = false;
    Ped                   ped{};
    uint32_t              req   = 0;
    std::vector<uint64_t> garments;
};

PendingLook                  g_pendingLook;
SavedLookSlot                g_savedLooks[3];  // indexed by static_cast<int>(Protagonist)
std::vector<SavedTargetLook> g_savedTargetLooks;
std::vector<Ped>             g_restoreQueue;
bool                         g_restoreQueueZh = true;

thread_local volatile bool t_inSafe = false;
thread_local jmp_buf t_safeJmp;

LONG CALLBACK spawnVehHandler(PEXCEPTION_POINTERS info) {
    if (!t_inSafe) return EXCEPTION_CONTINUE_SEARCH;
    DWORD code = info->ExceptionRecord->ExceptionCode;
    if (code == EXCEPTION_ACCESS_VIOLATION ||
        code == EXCEPTION_ILLEGAL_INSTRUCTION ||
        code == EXCEPTION_IN_PAGE_ERROR) {
        t_inSafe = false;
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
        t_inSafe = true;
        memcpy(out, reinterpret_cast<const void*>(addr), len);
        t_inSafe = false;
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

bool isExecutableRva(uintptr_t rva) {
    if (!g_gameBase || !rva) return false;
    uint8_t* p = g_gameBase + rva;
    if (p < g_gameBase || p >= g_gameEnd) return false;
    MEMORY_BASIC_INFORMATION mbi{};
    if (!VirtualQuery(p, &mbi, sizeof(mbi))) return false;
    if (mbi.State != MEM_COMMIT) return false;
    return (mbi.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) != 0;
}

struct PedGarmentEntry {
    uint32_t item = 0;
    uint32_t var  = 0;
    uint32_t slot = 0;

    uint64_t packed() const {
        return static_cast<uint64_t>(item) | (static_cast<uint64_t>(var) << 32);
    }
};

bool isAnatomySlot(uint32_t slotHash) {
    return slotHash == kSlotGenitals || slotHash == kSlotAnatomyAux;
}

__attribute__((noinline)) std::vector<PedGarmentEntry> snapshotPedComponentsSafe(Ped target) {
    std::vector<PedGarmentEntry> out;
    if (!g_gameBase || core::gameBuild() != kKnownBuild || !target.valid()) return out;
    if (!isExecutableRva(kRvaResolvePed) || !isExecutableRva(kRvaGetPedAppearance)) return out;

    auto resolvePed = reinterpret_cast<void* (*)(const Ped*)>(g_gameBase + kRvaResolvePed);
    auto getApp     = reinterpret_cast<void* (*)(uint32_t)>(g_gameBase + kRvaGetPedAppearance);

    volatile uintptr_t app = 0;
    if (setjmp(t_safeJmp) == 0) {
        t_inSafe = true;
        uintptr_t ent = reinterpret_cast<uintptr_t>(resolvePed(&target));
        if (ent && isReadable(ent + 0x9C, sizeof(uint32_t))) {
            uint32_t eid = 0;
            memcpy(&eid, reinterpret_cast<const void*>(ent + 0x9C), sizeof(eid));
            app = reinterpret_cast<uintptr_t>(getApp(eid));
        }
        t_inSafe = false;
    } else {
        return out;
    }

    uintptr_t appPtr = app;
    if (!appPtr) return out;
    uint32_t count = q32(appPtr + 0x160);
    if (count == 0 || count > 256) return out;

    out.reserve(count);
    for (uint32_t k = 0; k < count; ++k) {
        uint64_t bucket = q64(appPtr + 0x168 + static_cast<uint64_t>(k / 3) * 8ull);
        if (!bucket) continue;
        uint64_t entry = bucket + static_cast<uint64_t>(k % 3) * 0x28ull;
        uint64_t comp   = q64(entry + 0x00);
        uint64_t varPtr = q64(entry + 0x08);
        uint32_t item = 0;
        uint32_t var  = 0;
        uint32_t slot = comp ? q32(comp + 0x54) : 0;
        if (varPtr) {
            item = q32(varPtr + 0x00);
            var  = q32(varPtr + 0x04);
        }
        if (item == 0 && comp) {
            item = q32(comp + 0x50);
        }
        if (item == 0) continue;
        if (var == 0) var = kBaseVariantHash;
        bool dup = false;
        for (const auto& existing : out) {
            if (existing.item == item && existing.var == var) {
                dup = true;
                break;
            }
        }
        if (!dup) {
            out.push_back({item, var, slot});
        }
    }
    return out;
}

std::vector<uint64_t> snapshotPedGarmentsSafe(Ped target) {
    auto comps = snapshotPedComponentsSafe(target);
    std::vector<uint64_t> out;
    out.reserve(comps.size());
    for (const auto& c : comps) {
        out.push_back(c.packed());
    }
    return out;
}

__attribute__((noinline)) void unhidePedAnatomySlotsSafe(Ped target) {
    if (!g_gameBase || core::gameBuild() != kKnownBuild || !target.valid()) return;
    if (!isExecutableRva(kRvaResolvePed) || !isExecutableRva(kRvaUnhidePedSlot)) return;

    auto resolvePed = reinterpret_cast<void* (*)(const Ped*)>(g_gameBase + kRvaResolvePed);
    auto unhideSlot = reinterpret_cast<void (*)(uint32_t, uint32_t)>(g_gameBase + kRvaUnhidePedSlot);

    if (setjmp(t_safeJmp) == 0) {
        t_inSafe = true;
        uintptr_t ent = reinterpret_cast<uintptr_t>(resolvePed(&target));
        if (ent && isReadable(ent + 0x9C, sizeof(uint32_t))) {
            uint32_t eid = 0;
            memcpy(&eid, reinterpret_cast<const void*>(ent + 0x9C), sizeof(eid));
            unhideSlot(eid, kSlotGenitals);
            unhideSlot(eid, kSlotAnatomyAux);
        }
        t_inSafe = false;
    }
}

int preserveAnatomyComponents(Ped target, uint32_t req) {
    auto comps = snapshotPedComponentsSafe(target);
    bool hasAux = false;
    int kept    = 0;

    auto hasSlot = [&](uint32_t slotHash) {
        for (const auto& c : comps) {
            if (c.slot == slotHash) return true;
        }
        return false;
    };
    auto hasItem = [&](uint32_t itemHash) {
        for (const auto& c : comps) {
            if (c.item == itemHash) return true;
        }
        return false;
    };
    // Always use kBaseVariantHash (0x44E21C90) for anatomy items as 0x142774420 does;
    // GET_GARMENT_VARIANT_FOR_PED can return a hidden/tucked variant (e.g. 0x6E40CCF6)
    // while the ped is wearing pants.
    auto addBaseItem = [&](uint32_t itemHash) {
        uint64_t packed = static_cast<uint64_t>(itemHash) | (static_cast<uint64_t>(kBaseVariantHash) << 32);
        return N::ADD_LOOK_ITEM(req, packed) != FALSE;
    };

    // Re-add any genitals/anatomy slot already present on the ped before stripping,
    // forcing kBaseVariantHash so a clothed/hidden variant does not hide the mesh.
    for (const auto& c : comps) {
        if (isAnatomySlot(c.slot)) {
            if (addBaseItem(c.item)) {
                ++kept;
                if (c.slot == kSlotAnatomyAux) hasAux = true;
            }
        }
    }

    uint64_t model = N::GET_ENTITY_MODEL(target);
    if (N::IS_PED_MALE(target)) {
        if (!hasAux) {
            uint32_t genItem = (model == kJasonModelKey) ? kJasonGenitalsItem : kGenericMaleGenitalsItem;
            if (addBaseItem(genItem)) {
                ++kept;
                hasAux = true;
            }
        }
        if (!hasItem(kMaleAnatomyPairItem) && addBaseItem(kMaleAnatomyPairItem)) {
            ++kept;
        }
    } else {
        for (const auto& pair : kFemaleAnatomyItems) {
            uint32_t slotHash = pair[0];
            uint32_t itemHash = pair[1];
            if (!hasSlot(slotHash) && !hasItem(itemHash) && addBaseItem(itemHash)) {
                ++kept;
            }
        }
    }

    core::log("appearance: anatomy ensured (male=%d, model=0x%016llX, added=%d)",
              N::IS_PED_MALE(target) ? 1 : 0, static_cast<unsigned long long>(model), kept);
    return kept;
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

uint8_t* tlsBlockAt(int slot) {
    uint64_t tlsArr = __readgsqword(0x58);
    return reinterpret_cast<uint8_t*>(q64(tlsArr + static_cast<uint64_t>(slot) * 8ull));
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
        t_inSafe = true;
        prog = reinterpret_cast<uint64_t (*)(uint64_t)>(f4)(ctx);
        t_inSafe = false;
    } else {
        return 0;
    }

    uint32_t cnt = q32(prog + 0x144);
    uint64_t tab = q64(prog + 0x148);
    if (!prog || cnt == 0 || !isReadable(tab, 24)) return 0;
    return prog;
}

uint64_t currentProgram() {
    if (g_tlsSlot >= 0) {
        if (uint64_t p = probeProgramViaSlot(g_tlsSlot)) return p;
    }
    for (int k = 0; k < 128; ++k) {
        if (uint64_t p = probeProgramViaSlot(k)) {
            if (k != g_tlsSlot) core::log("spawn: detected game TLS slot %d", k);
            g_tlsSlot = k;
            return p;
        }
    }
    return 0;
}

uint8_t* gameTlsBlock() {
    if (g_tlsSlot < 0) currentProgram();
    return g_tlsSlot >= 0 ? tlsBlockAt(g_tlsSlot) : nullptr;
}

// Resolves both the Vehicle task token (hash kVehicleTask) and the Look task token
// (hash kLookTask, index 0xF80 in the 'native' module) in the CURRENT script program.
void resolveProgramTokens() {
    uint64_t prog = currentProgram();
    if (!prog) {
        g_cachedProg = g_cachedVehToken = g_cachedLookToken = 0;
        return;
    }
    if (prog == g_cachedProg && g_cachedVehToken != 0 && g_cachedLookToken != 0) return;
    if (prog != g_cachedProg) {
        g_cachedProg      = prog;
        g_cachedVehToken  = 0;
        g_cachedLookToken = 0;
    }

    uint64_t tab = q64(prog + 0x148);
    uint32_t cnt = q32(prog + 0x144);
    if (!tab || cnt == 0) return;

    static uint8_t buf[136 * 2048];
    for (uint32_t i = 0; i < cnt && i < 64; ++i) {
        struct { uint64_t mod, x; uint32_t base, end; } e{};
        if (!safeRead(tab + i * 24ull, &e, 24)) continue;
        uint64_t recs = q64(e.mod + 0x30);
        if (!recs) continue;

        for (uint32_t first = e.base; first < e.end; first += 2048) {
            uint32_t n = std::min<uint32_t>(e.end - first, 2048);
            if (!safeRead(recs + static_cast<uint64_t>(first - e.base) * 136ull, buf, n * 136ull)) break;
            for (uint32_t k = 0; k < n; ++k) {
                uint64_t h = 0;
                memcpy(&h, buf + k * 136 + 0x10, 8);
                if (h == kVehicleTask) {
                    g_cachedVehToken = first + k;
                } else if (h == kLookTask) {
                    g_cachedLookToken = first + k;
                }
            }
            if (g_cachedVehToken != 0 && g_cachedLookToken != 0) return;
        }
    }
}

bool callPin(uint64_t holder[4], uint64_t task) {
    if (!g_pinFn || !isReadable(task, 0x40)) return false;
    if (setjmp(t_safeJmp) == 0) {
        t_inSafe = true;
        reinterpret_cast<PinFn>(g_pinFn)(holder, reinterpret_cast<void*>(task));
        t_inSafe = false;
        return static_cast<uint32_t>(holder[0]) != 0;
    }
    return false;
}

void callUnpin(uint64_t holder[4]) {
    if (!g_unpinFn || !holder[0]) return;
    if (setjmp(t_safeJmp) == 0) {
        t_inSafe = true;
        reinterpret_cast<UnpinFn>(g_unpinFn)(holder, nullptr);
        t_inSafe = false;
    }
}

uint64_t resolveStrong(uint32_t handle) {
    uint8_t* blk = gameTlsBlock();
    if (!blk) return 0;
    uint64_t ctx    = q64(reinterpret_cast<uint64_t>(blk) + 0x1470);
    if (!ctx) return 0;
    uint64_t slots  = q64(ctx + 0x1610);
    uint32_t stride = q32(ctx + 0x161C);
    if (!slots || stride == 0) return 0;
    uint64_t v = q64(slots + static_cast<uint64_t>((handle >> 4) & 0xFFFFFF) * stride);
    return v & 0x00FFFFFFFFFFFFFFull;
}

// ---------------------------------------------------------------------------
// Helpers: Ground probing, safe deletion, appearance pipeline
// ---------------------------------------------------------------------------
bool probeGroundNear(Vector3 pos, float* outZ) {
    const float probes[] = {pos.z + 2.0f, pos.z + 8.0f, pos.z + 30.0f, pos.z + 100.0f};
    for (float hz : probes) {
        Vector3 p{pos.x, pos.y, hz, 0.0f};
        alignas(16) float height[4]{}, normal[4]{};
        if (N::GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD(p, reinterpret_cast<Any>(height), reinterpret_cast<Any>(normal))) {
            const float gz = height[0];
            if (std::isfinite(gz) && gz > -50.0f && std::fabs(gz - pos.z) < 40.0f) {
                *outZ = gz;
                return true;
            }
        }
    }
    return false;
}

void deleteVehicleSafe(Vehicle v) {
    if (!v.valid() || !N::DOES_ENTITY_EXIST(v)) return;
    const Ped p = N::PLAYER_PED_ID();
    if (!p.valid() || N::GET_VEHICLE_PED_IS_USING(p, FALSE) == v || !core::lastNativeSucceeded()) return;
    if (N::GET_PED_IN_VEHICLE_SEAT(v, -1).valid() || !core::lastNativeSucceeded()) return;
    if (N::GET_VEHICLE_NUMBER_OF_PASSENGERS(v) != 0 || !core::lastNativeSucceeded()) return;
    N::SET_ENTITY_AS_MISSION_ENTITY(v, TRUE, TRUE);
    N::DELETE_VEHICLE(reinterpret_cast<Any>(&v));
    if (v.valid() && N::DOES_ENTITY_EXIST(v)) N::DELETE_ENTITY(reinterpret_cast<Any>(&v));
}

enum class TaskState { Waiting, Success, Failed };

TaskState pollTask(uint64_t (&holder)[4], Vehicle* result = nullptr) {
    const uint64_t at = resolveStrong(static_cast<uint32_t>(holder[0]));
    uint64_t cells[8]{};
    if (!at || !safeRead(at, cells, sizeof(cells))) return TaskState::Waiting;
    const auto status = (cells[2] >> 16) & 0xFF;
    if (status < 5) return TaskState::Waiting;
    callUnpin(holder);
    std::memset(holder, 0, sizeof(holder));
    if (status != 5 || cells[4] != 0) return TaskState::Failed;
    if (result) *result = {cells[5], cells[6]};
    return TaskState::Success;
}

void deferTask(uint64_t (&holder)[4], uint64_t model, uint32_t request = 0, Ped lookTarget = {},
               LookRestore restore = LookRestore::None) {
    auto& late = g_late.emplace_back();
    std::memcpy(late.holder, holder, sizeof(holder));
    std::memset(holder, 0, sizeof(holder));
    late.model = model;
    late.request = request;
    late.lookTarget = lookTarget;
    late.restore = restore;
}

bool lookStillRunning(Ped target, uint32_t req = 0) {
    return std::any_of(g_late.begin(), g_late.end(), [&](const auto& task) {
        return task.lookTarget.valid() && (task.lookTarget == target || (req && task.request == req));
    });
}

void finishLookRequest(uint32_t req, Ped target, LookRestore applied = LookRestore::None) {
    if (applied == LookRestore::Player) {
        for (auto& slot : g_savedLooks)
            if (slot.valid && slot.req == req) slot = {};
    } else if (applied == LookRestore::Target) {
        std::erase_if(g_savedTargetLooks, [target](const auto& slot) { return slot.ped == target; });
    }
    // A failed restore still borrows its request from the saved outfit.
    for (const auto& slot : g_savedLooks)
        if (slot.valid && slot.req == req) return;
    for (const auto& slot : g_savedTargetLooks)
        if (slot.valid && slot.req && slot.req == req) return;
    N::RELEASE_APPEARANCE_REQUEST(req);
}

void drainLateTasks() {
    for (auto it = g_late.begin(); it != g_late.end();) {
        Vehicle v{};
        const auto state = pollTask(it->holder, it->model ? &v : nullptr);
        if (state == TaskState::Waiting) {
            ++it;
            continue;
        }
        if (it->model) {
            deleteVehicleSafe(v);
            N::SET_MODEL_AS_NO_LONGER_NEEDED(it->model);
        }
        if (it->lookTarget.valid())
            finishLookRequest(it->request, it->lookTarget, state == TaskState::Success ? it->restore : LookRestore::None);
        it = g_late.erase(it);
    }
}

float forwardDistanceFor(VehKind kind) {
    switch (kind) {
        case VehKind::Ground:        return 6.0f;
        case VehKind::LargeGround:   return 9.0f;
        case VehKind::Boat:          return 9.0f;
        case VehKind::Aircraft:      return 13.5f;
        case VehKind::LargeAircraft: return 19.0f;
    }
    return 6.0f;
}

Protagonist identifyProtagonist(Ped p) {
    if (!p.valid()) return Protagonist::Unknown;
    uint64_t model = N::GET_ENTITY_MODEL(p);
    if (model == kJasonModelKey) return Protagonist::Jason;
    if (model == kLuciaModelKey) return Protagonist::Lucia;
    if (p == N::PLAYER_PED_ID()) {
        const auto record = N::VI_GET_PLAYER_CHARACTER_HASH(N::GET_PLAYER_INDEX());
        if (record == 0x072B3FF4u) return Protagonist::Jason;
        if (record == 0xD058819Fu) return Protagonist::Lucia;
    }
    return Protagonist::Unknown;
}

bool createLookRequest(uint32_t& req) {
    req = N::CREATE_APPEARANCE_REQUEST();
    return core::lastNativeSucceeded() && (req & 0xFFFFu) != 0xFFFFu;
}

bool ensureSavedLook(Ped p) {
    Protagonist who = identifyProtagonist(p);
    auto& slot = g_savedLooks[static_cast<int>(who)];
    if (N::IS_PLAYER_SWITCH_IN_PROGRESS() || lookStillRunning(p, slot.req)) return false;
    uint64_t model = N::GET_ENTITY_MODEL(p);
    if (!core::lastNativeSucceeded()) return false;
    if (slot.valid && slot.model == model) return true;
    uint32_t req;
    if (!createLookRequest(req)) return false;
    if (!N::CAPTURE_PED_LOOK_FULL(p, req)) {
        N::RELEASE_APPEARANCE_REQUEST(req);
        return false;
    }
    if (slot.valid && slot.req) {
        N::RELEASE_APPEARANCE_REQUEST(slot.req);
    }
    slot.valid = true;
    slot.req   = req;
    slot.model = model;
    core::log("appearance: saved original look for %s in req=0x%X (model=0x%016llX)",
              who == Protagonist::Jason ? "Jason" : (who == Protagonist::Lucia ? "Lucia" : "Other"),
              req, static_cast<unsigned long long>(model));
    return true;
}

bool ensureSavedTargetLook(Ped target) {
    if (!target.valid() || !N::DOES_ENTITY_EXIST(target) || target == N::PLAYER_PED_ID() ||
        N::IS_PLAYER_SWITCH_IN_PROGRESS() || lookStillRunning(target)) return false;
    // Prune entries for vanished peds
    for (auto it = g_savedTargetLooks.begin(); it != g_savedTargetLooks.end();) {
        const bool gone = !it->valid || !it->ped.valid() ||
                          (!N::DOES_ENTITY_EXIST(it->ped) && core::lastNativeSucceeded());
        if (gone && !lookStillRunning(it->ped)) {
            if (it->req) N::RELEASE_APPEARANCE_REQUEST(it->req);
            it = g_savedTargetLooks.erase(it);
        } else {
            ++it;
        }
    }
    for (const auto& s : g_savedTargetLooks) {
        if (s.valid && s.ped == target) return true;
    }
    if (g_savedTargetLooks.size() >= 16) return false;

    std::vector<uint64_t> garments = snapshotPedGarmentsSafe(target);
    uint32_t req;
    if (!createLookRequest(req)) return false;
    if (!N::CAPTURE_PED_LOOK_FULL(target, req)) {
        N::RELEASE_APPEARANCE_REQUEST(req);
        req = 0;
        if (garments.empty()) return false;
    }
    if (req) {
        for (uint64_t packed : garments) {
            N::ADD_LOOK_ITEM(req, packed);
        }
        N::SETTLE_LOOK_REQUEST(req, 0, target, 0);
    }
    g_savedTargetLooks.push_back({true, target, req, std::move(garments)});
    core::log("appearance: saved target ped look in req=0x%X (garments=%zu, cache=%zu)",
              req, g_savedTargetLooks.back().garments.size(), g_savedTargetLooks.size());
    return true;
}

std::string startFinalizeAndApply(Ped p, uint32_t req, const std::string& label, bool zh,
                                  bool isPlayerTarget = true, bool unhideAnatomy = false,
                                  LookRestore restore = LookRestore::None) {
    if (!g_pinFn || !g_unpinFn || !core::nativeExists(kFinalizeAppearance) || !core::nativeExists(kApplyAppearance)) {
        finishLookRequest(req, p);
        return zh ? "换装接口未就绪" : "Appearance natives not ready";
    }
    resolveProgramTokens();
    if (!g_cachedLookToken || g_late.size() >= kLateLimit) {
        finishLookRequest(req, p);
        if (!g_cachedLookToken) return zh ? "当前脚本未找到外观任务令牌" : "Look task token not found";
        return zh ? "请等待已有任务完成" : "Waiting for previous requests";
    }

    core::nativeInit(kFinalizeAppearance);
    core::nativePush64(req);
    core::nativePush64(0);
    core::nativePush64(g_cachedLookToken);
    uint64_t task = core::nativeCall()[0];

    g_pendingLook = PendingLook{};
    if (!callPin(g_pendingLook.holder, task)) {
        finishLookRequest(req, p);
        return zh ? "游戏未返回有效的外观加载任务" : "Finalize appearance returned no valid task";
    }
    g_pendingLook.restore        = restore;
    g_pendingLook.phase          = LookPhase::Finalizing;
    g_pendingLook.req            = req;
    g_pendingLook.targetPed      = p;
    g_pendingLook.isPlayerTarget = isPlayerTarget;
    g_pendingLook.unhideAnatomy  = unhideAnatomy;
    g_pendingLook.label          = label;
    g_pendingLook.zh             = zh;
    g_pendingLook.deadline       = GetTickCount64() + kTaskWaitMs;
    return "";
}

}  // namespace

void init(uint8_t* gameBase) {
    if (!gameBase || !core::registerExceptionHandler(spawnVehHandler)) return;
    g_gameBase = gameBase;
    auto dos = reinterpret_cast<IMAGE_DOS_HEADER*>(gameBase);
    auto nt  = reinterpret_cast<IMAGE_NT_HEADERS64*>(gameBase + dos->e_lfanew);
    g_gameEnd = gameBase + nt->OptionalHeader.SizeOfImage;

    constexpr char kPinSig[]   = "41 57 41 56 41 54 56 57 53 48 83 EC 38 48 89 D7 8B 05 ? ? ? ?";
    constexpr char kUnpinSig[] = "41 57 41 56 41 54 56 57 53 48 83 EC 28 83 39 00 48 89 CE";

    auto mPin = findPattern(gameBase, kPinSig);
    if (mPin.size() == 1) {
        g_pinFn = mPin[0];
        core::log("spawn: pin at game+0x%llX", static_cast<unsigned long long>(g_pinFn - gameBase));
    } else {
        core::log("spawn: pin pattern not unique (%zu matches)", mPin.size());
    }

    auto mUnpin = findPattern(gameBase, kUnpinSig);
    if (mUnpin.size() == 1) {
        g_unpinFn = mUnpin[0];
        core::log("spawn: unpin at game+0x%llX", static_cast<unsigned long long>(g_unpinFn - gameBase));
    } else {
        core::log("spawn: unpin pattern not unique (%zu matches)", mUnpin.size());
    }
}

bool isAvailable() {
    return g_pinFn != nullptr && g_unpinFn != nullptr && core::nativeExists(kCreateVehicle);
}

bool startWeaponGrant(Ped owner, Hash weapon) {
    if (g_weaponTask[0] || g_late.size() >= kLateLimit || !owner.valid() || !weapon || !g_pinFn || !g_unpinFn) return false;
    resolveProgramTokens();
    if (!g_cachedVehToken) return false;
    // VI_GIVE_ITEM_TO_PED_ASYNC uses the vehicle task's result type.
    constexpr uint64_t one = 0xFFFFFFFF00000001ull;
    constexpr uint64_t reason = 0xE4DF46D500000000ull;
    auto task = core::invoke<uint64_t>(0xF6B90B9A3B4F8493ull, owner, 0ull, 0ull, weapon, one, reason, 0ull, 0ull, g_cachedVehToken);
    return task && callPin(g_weaponTask, task);
}

bool weaponGrantPending() {
    // A UI timeout does not cancel the game's inventory transaction.
    return g_weaponTask[0] && pollTask(g_weaponTask) == TaskState::Waiting;
}

Protagonist currentProtagonist() {
    return identifyProtagonist(N::PLAYER_PED_ID());
}

bool hasSavedLook() {
    Ped p = N::PLAYER_PED_ID();
    if (!p.valid()) return false;
    Protagonist who = identifyProtagonist(p);
    const auto& slot = g_savedLooks[static_cast<int>(who)];
    return slot.valid && slot.model == N::GET_ENTITY_MODEL(p);
}

bool isLookBusy() {
    return g_pendingLook.phase != LookPhase::Idle;
}

bool hasSavedTargetLook(Ped target) {
    if (!target.valid() || !N::DOES_ENTITY_EXIST(target)) return false;
    for (const auto& s : g_savedTargetLooks) {
        if (s.valid && s.ped == target && (s.req != 0 || !s.garments.empty())) return true;
    }
    return false;
}

int savedTargetLookCount() {
    int n = 0;
    for (const auto& s : g_savedTargetLooks) {
        if (s.valid && s.ped.valid() && N::DOES_ENTITY_EXIST(s.ped) && (s.req != 0 || !s.garments.empty())) {
            ++n;
        }
    }
    return n;
}

std::vector<NearbyPed> scanNearbyPeds(float maxDist, int maxCount) {
    std::vector<NearbyPed> out;
    Ped self = N::PLAYER_PED_ID();
    if (!self.valid() || !g_gameBase || core::gameBuild() != kKnownBuild) return out;

    uint32_t groupCount = q32(reinterpret_cast<uint64_t>(g_gameBase) + kRvaEntityMapGroupCount);
    uint64_t groupsPtr  = q64(reinterpret_cast<uint64_t>(g_gameBase) + kRvaEntityMapGroups);
    if (groupCount == 0 || groupCount > 65536 || groupsPtr < 0x10000) return out;

    Vector3 selfPos     = N::GET_ENTITY_COORDS(self, FALSE);
    if (!core::lastNativeSucceeded()) return out;
    float   selfHeading = N::GET_ENTITY_HEADING(self);
    if (!core::lastNativeSucceeded() || !std::isfinite(selfHeading)) return out;
    float   hRad        = selfHeading * 0.0174532925f;
    float   fwdX        = -std::sin(hRad);
    float   fwdY        =  std::cos(hRad);
    float   rightX      =  std::cos(hRad);
    float   rightY      =  std::sin(hRad);

    // Snapshot candidate entity handles from the SwissTable entity map without dereferencing entity pointers.
    std::vector<Entity> candidates;
    candidates.reserve(512);
    uint8_t grp[kEntityMapGroupStride];

    for (uint32_t g = 0; g < groupCount && candidates.size() < 8192; ++g) {
        if (!safeRead(groupsPtr + static_cast<uint64_t>(g) * kEntityMapGroupStride, grp, sizeof(grp))) {
            continue;
        }
        for (int s = 0; s < 16; ++s) {
            if (grp[s] & 0x80u) continue;  // empty or tombstone
            const uint8_t* entry = grp + 0x10 + s * 24;
            uint64_t a = 0, b = 0, val = 0;
            memcpy(&a, entry + 0x00, 8);
            memcpy(&b, entry + 0x08, 8);
            memcpy(&val, entry + 0x10, 8);
            if (a == 0 || val == 0) continue;
            Entity cand{a, b};
            if (cand == self) continue;
            candidates.push_back(cand);
            if (candidates.size() >= 8192) break;
        }
    }

    const float maxDistSq = maxDist * maxDist;
    for (const Entity& cand : candidates) {
        if (!N::DOES_ENTITY_EXIST(cand)) continue;
        if (!N::IS_ENTITY_A_PED(cand)) continue;
        if (!N::IS_PED_HUMAN(cand)) continue;

        Vector3 pos = N::GET_ENTITY_COORDS(cand, FALSE);
        if (!core::lastNativeSucceeded()) continue;
        float dx = pos.x - selfPos.x;
        float dy = pos.y - selfPos.y;
        float dz = pos.z - selfPos.z;
        float d2 = dx * dx + dy * dy + dz * dz;
        if (!std::isfinite(d2) || d2 > maxDistSq) continue;

        float fwdDot   = dx * fwdX + dy * fwdY;
        float rightDot = dx * rightX + dy * rightY;
        float relDeg   = std::atan2(rightDot, fwdDot) * 57.2957795f;

        uint64_t model = N::GET_ENTITY_MODEL(cand);
        NearbyPed np{};
        np.ped         = cand;
        np.dist        = std::sqrt(d2);
        np.relAngleDeg = relDeg;
        np.isMale      = (N::IS_PED_MALE(cand) != 0);
        np.isJason     = (model == kJasonModelKey);
        np.isLucia     = (model == kLuciaModelKey);
        np.model       = model;
        out.push_back(np);
    }

    std::sort(out.begin(), out.end(), [](const NearbyPed& x, const NearbyPed& y) {
        return x.dist < y.dist;
    });
    if (maxCount > 0 && static_cast<int>(out.size()) > maxCount) {
        out.resize(static_cast<size_t>(maxCount));
    }
    return out;
}

bool isInSpawnedPoliceCar() {
    if (g_policeVehs.empty()) return false;
    const Ped p = N::PLAYER_PED_ID();
    if (!p.valid()) return false;
    const Vehicle v = N::GET_VEHICLE_PED_IS_USING(p, FALSE);
    return v.valid() && std::find(g_policeVehs.begin(), g_policeVehs.end(), v) != g_policeVehs.end() &&
           N::GET_PED_IN_VEHICLE_SEAT(v, -1) == p;
}

void claimVehicle(Vehicle v) {
    if (!v.valid() || !N::DOES_ENTITY_EXIST(v)) return;
    // Call SET_VEHICLE_INFLUENCES_WANTED_LEVEL(FALSE) first to synchronously
    // ensure ECS component 0x1E exists before setting the remaining ownership/theft bits.
    N::SET_VEHICLE_INFLUENCES_WANTED_LEVEL(v, FALSE);
    N::SET_VEHICLE_HAS_BEEN_OWNED_BY_PLAYER(v, TRUE);
    N::VI_SET_ENTITY_CAN_BE_STOLEN(v, FALSE);
    N::SET_VEHICLE_IS_STOLEN(v, FALSE);
    N::SET_VEHICLE_NEEDS_TO_BE_HOTWIRED(v, FALSE);
}

namespace {

std::string submitVehicleCreate(uint64_t modelKey, uint32_t popSet, uint32_t popEntry,
                                const std::string& label, VehKind kind,
                                bool warpInto, bool replaceLast, bool zh) {
    if (!isAvailable() || !core::nativeExists(0x9DB903CF05D701C5ull) ||
        !core::nativeExists(0x622A2E49ED7C4747ull) || !core::nativeExists(0xD742B065B5269106ull))
        return zh ? "刷车模块未就绪" : "Spawner not ready";
    if (g_pendingVeh.model || g_late.size() >= kLateLimit)
        return zh ? "请等待上一项任务完成" : "A previous task is still running";
    const Ped p = N::PLAYER_PED_ID();
    if (!p.valid() || !N::DOES_ENTITY_EXIST(p) || N::IS_PLAYER_SWITCH_IN_PROGRESS())
        return zh ? "玩家角色未就绪" : "Player not ready";
    if (!isVehicleModelAvailable(modelKey))
        return zh ? "当前版本无法使用此模型" : "Model unavailable in this build";

    auto& job = g_pendingVeh;
    job.model = modelKey;
    job.popSet = popSet;
    job.popEntry = popEntry;
    job.owner = p;
    if (replaceLast) job.previous = g_lastSpawnedVeh;
    job.kind = kind;
    job.warp = warpInto;
    job.zh = zh;
    job.label = label;
    const auto now = GetTickCount64();
    job.deadline = now + kModelWaitMs;
    job.nextRequest = now + 100;
    N::REQUEST_MODEL(modelKey);
    return "";
}

bool startVehicleTask(PendingVehSpawn& job) {
    resolveProgramTokens();
    if (!g_cachedVehToken) return false;
    const auto modelKey = job.model;
    const auto popSet = job.popSet;
    const auto popEntry = job.popEntry;
    const auto kind = job.kind;
    const Vehicle curVeh = N::GET_VEHICLE_PED_IS_USING(job.owner, FALSE);
    if (!core::lastNativeSucceeded()) return false;
    const Entity ref = curVeh.valid() ? curVeh : job.owner;
    float dist = forwardDistanceFor(kind);
    Vector3 pos = N::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(ref, {0.f, dist, 0.f});
    if (!core::lastNativeSucceeded()) return false;
    float heading = N::GET_ENTITY_HEADING(ref);
    if (!core::lastNativeSucceeded()) return false;

    // Keep the old car until the new one exists, leaving enough space for both.
    if (job.previous.valid() && job.previous != curVeh && N::DOES_ENTITY_EXIST(job.previous)) {
        const Vector3 prev = N::GET_ENTITY_COORDS(job.previous, FALSE);
        if (!core::lastNativeSucceeded()) return false;
        if (std::hypot(pos.x - prev.x, pos.y - prev.y) < dist) {
            pos = N::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(ref, {dist + 2.f, dist, 0.f});
            if (!core::lastNativeSucceeded()) return false;
        }
    }
    if (!std::isfinite(pos.x) || !std::isfinite(pos.y) || !std::isfinite(pos.z) || !std::isfinite(heading))
        return false;
    if (kind == VehKind::Boat) {
        alignas(16) float water[4]{};
        if (N::GET_WATER_HEIGHT_NO_WAVES(pos, water) && std::isfinite(water[0])) pos.z = water[0] + 0.2f;
    } else {
        float gz = 0.f;
        if (probeGroundNear(pos, &gz)) pos.z = gz + 0.25f;
    }

    uint8_t blk[96] = {};
    auto put32 = [&](int off, uint32_t val) { memcpy(blk + off, &val, 4); };
    memcpy(blk + 0x00, &modelKey, 8);
    put32(0x08, popSet);
    put32(0x1C, 0xFFFFFFFFu);
    memcpy(blk + 0x20, &pos.x, 4);
    memcpy(blk + 0x24, &pos.y, 4);
    memcpy(blk + 0x28, &pos.z, 4);
    memcpy(blk + 0x30, &heading, 4);
    put32(0x38, 0x00010100u);
    if (popSet != 0) {
        put32(0x3C, popEntry);
    }
    put32(0x54, 0xBF800000u);  // -1.0f

    uint64_t cells[14] = {};
    memcpy(cells, blk, 96);
    cells[12] = 0;
    cells[13] = g_cachedVehToken;

    core::nativeInit(kCreateVehicle);
    for (uint64_t c : cells) core::nativePush64(c);
    uint64_t task = core::nativeCall()[0];

    if (!callPin(job.holder, task)) return false;
    job.deadline = GetTickCount64() + kTaskWaitMs;
    return true;
}

void tickVehicleSpawn(ULONGLONG now) {
    auto& job = g_pendingVeh;
    if (!job.model) return;
    const auto finish = [&](const char* zh, const char* en) {
        if (job.holder[0]) deferTask(job.holder, job.model);
        else N::SET_MODEL_AS_NO_LONGER_NEEDED(job.model);
        overlay::toast((job.zh ? zh : en) + job.label);
        job = {};
    };
    if (N::PLAYER_PED_ID() != job.owner || N::IS_PLAYER_SWITCH_IN_PROGRESS() || !N::DOES_ENTITY_EXIST(job.owner))
        return finish("角色已切换，取消刷车: ", "Character changed. Spawn cancelled: ");
    if (!job.holder[0]) {
        if (N::HAS_MODEL_LOADED(job.model)) {
            if (!startVehicleTask(job)) finish("无法创建载具: ", "Could not start spawn: ");
        } else if (now >= job.deadline) {
            finish("载具模型加载超时: ", "Model load timed out: ");
        } else if (now >= job.nextRequest) {
            N::REQUEST_MODEL(job.model);
            job.nextRequest = now + 100;
        }
        return;
    }

    Vehicle v{};
    const auto state = pollTask(job.holder, &v);
    if (state == TaskState::Waiting) {
        if (now >= job.deadline) finish("刷出超时: ", "Spawn timed out: ");
        return;
    }
    if (state != TaskState::Success || !v.valid() || !N::DOES_ENTITY_EXIST(v))
        return finish("刷出失败: ", "Spawn failed: ");

    N::SET_ENTITY_INVINCIBLE(v, TRUE);
    claimVehicle(v);
    if (job.popSet) {
        std::erase_if(g_policeVehs, [](Vehicle old) { return !N::DOES_ENTITY_EXIST(old); });
        g_policeVehs.push_back(v);
    }
    if (job.kind != VehKind::Boat) N::SET_VEHICLE_ON_GROUND_PROPERLY(v, FALSE, 0, FALSE);
    if (job.warp) N::SET_PED_INTO_VEHICLE(job.owner, v, -1);
    N::SET_VEHICLE_ENGINE_ON(v, TRUE, TRUE, FALSE);
    g_lastSpawnedVeh = v;
    g_settlingVehs.push_back({v, job.previous, job.owner, job.kind, job.warp, job.zh, 0, now + 1000});
    finish("已刷出载具: ", "Spawned: ");
}

void settleVehicles(ULONGLONG now, bool vehGod) {
    if (g_settlingVehs.empty()) return;
    const Ped p = N::PLAYER_PED_ID();
    const Vehicle current = p.valid() ? N::GET_VEHICLE_PED_IS_USING(p, FALSE) : Vehicle{};
    std::erase_if(g_settlingVehs, [&](SettlingVehicle& job) {
        if (!N::DOES_ENTITY_EXIST(job.veh)) return true;
        const bool ownerActive = p == job.owner && !N::IS_PLAYER_SWITCH_IN_PROGRESS();
        if (++job.frames == 3) {
            claimVehicle(job.veh);
            if (job.kind != VehKind::Boat && current != job.veh)
                N::SET_VEHICLE_ON_GROUND_PROPERLY(job.veh, FALSE, 0, FALSE);
        }
        if (ownerActive && job.warp && current == job.veh) job.warp = false;
        if (ownerActive && !job.warp && job.previous.valid() && job.previous != job.veh) {
            deleteVehicleSafe(job.previous);
            job.previous = {};
        }
        if (now < job.deadline) return false;
        if (!vehGod || current != job.veh) N::SET_ENTITY_INVINCIBLE(job.veh, FALSE);
        if (ownerActive && job.warp && job.veh == g_lastSpawnedVeh)
            overlay::toast(job.zh ? "载具已生成，未能自动上车" : "Spawned, but could not enter the vehicle");
        return true;
    });
}

}  // namespace

bool isVehicleModelAvailable(uint64_t key) {
    return key && key != ~0ull && (N::IS_MODEL_A_VEHICLE(key) || N::IS_MODEL_VALID(key));
}

std::string requestVehicle(uint64_t modelKey, const std::string& label,
                           VehKind kind, bool warpInto, bool replaceLast, bool zh) {
    return submitVehicleCreate(modelKey, 0, 0xFFFFFFFFu, label, kind, warpInto, replaceLast, zh);
}

std::string requestPoliceCar(bool useLocalJurisdiction, const std::string& label,
                             bool warpInto, bool replaceLast, bool zh) {
    if (!isAvailable()) return zh ? "刷车模块未就绪" : "Spawner not ready";
    Ped p = N::PLAYER_PED_ID();
    if (!p.valid()) return zh ? "玩家角色未就绪" : "Player ped not ready";

    uint32_t popSet = kSetPolicePatrol;
    if (useLocalJurisdiction) {
        uint32_t jur = N::GET_PED_JURISDICTION(p);
        uint32_t localSet = jur ? N::GET_JURISDICTION_VEHICLE_SET(jur, kRolePoliceVehicles) : 0;
        core::log("spawn: police jurisdiction=0x%08X -> popSet=0x%08X", jur, localSet);
        if (localSet != 0) popSet = localSet;
    }

    uint64_t modelKey = 0;
    uint64_t entry64  = 0xFFFFFFFFull;
    N::RESOLVE_VEHICLE_POP_SET(popSet, reinterpret_cast<Any>(&modelKey), reinterpret_cast<Any>(&entry64));

    if (!isVehicleModelAvailable(modelKey) && popSet != kSetPolicePatrol) {
        popSet   = kSetPolicePatrol;
        modelKey = 0;
        entry64  = 0xFFFFFFFFull;
        N::RESOLVE_VEHICLE_POP_SET(popSet, reinterpret_cast<Any>(&modelKey), reinterpret_cast<Any>(&entry64));
    }

    if (modelKey == 0 || modelKey == ~0ull) {
        return zh ? "未能从当前辖区解析出警车模型" : "Failed to resolve police vehicle from population set";
    }

    return submitVehicleCreate(modelKey, popSet, static_cast<uint32_t>(entry64),
                               label, VehKind::Ground, warpInto, replaceLast, zh);
}

std::string applyGarments(const uint32_t* items, int count, const std::string& label,
                          bool cleanStart, bool zh, Protagonist requiredChar, bool grant) {
    if (!isAvailable() || !core::nativeExists(kFinalizeAppearance) || !core::nativeExists(kApplyAppearance)) {
        return zh ? "换装接口未就绪" : "Appearance natives not ready";
    }
    if (g_pendingLook.phase != LookPhase::Idle) {
        return zh ? "上一套服装正在穿戴中，请稍候" : "Previous outfit change still in progress";
    }
    Ped p = N::PLAYER_PED_ID();
    if (!p.valid()) return zh ? "玩家角色未就绪" : "Player ped not ready";

    if (!items || count <= 0 || N::IS_PLAYER_SWITCH_IN_PROGRESS())
        return zh ? "当前无法穿戴此服装" : "Outfit unavailable";
    if (requiredChar != Protagonist::Unknown) {
        Protagonist actual = identifyProtagonist(p);
        if (actual != requiredChar) {
            return zh ? (requiredChar == Protagonist::Jason
                             ? "该套装仅限杰森穿戴，请先切换为杰森或返回刷新"
                             : "该套装仅限露西亚穿戴，请先切换为露西亚或返回刷新")
                      : (requiredChar == Protagonist::Jason
                             ? "Jason-only outfit — switch to Jason first"
                             : "Lucia-only outfit — switch to Lucia first");
        }
    }

    if (!ensureSavedLook(p)) return zh ? "无法保存当前穿搭" : "Could not save the current outfit";

    uint32_t req;
    if (!createLookRequest(req)) {
        return zh ? "没有可用的外观请求槽位" : "No free appearance request slot";
    }
    BOOL captured = cleanStart ? N::CAPTURE_PED_LOOK_BODY(p, req) : N::CAPTURE_PED_LOOK_FULL(p, req);
    if (!captured) {
        N::RELEASE_APPEARANCE_REQUEST(req);
        return zh ? "无法读取当前主角外观" : "Failed to capture current ped look";
    }

    int accepted = 0;
    for (int i = 0; i < count; ++i) {
        uint32_t item = items[i];
        uint32_t var  = N::GET_GARMENT_VARIANT_FOR_PED(p, item);
        if (var == 0) var = kBaseVariantHash;
        uint64_t packed = static_cast<uint64_t>(item) | (static_cast<uint64_t>(var) << 32);
        if (N::ADD_LOOK_ITEM(req, packed)) ++accepted;
    }
    if (accepted != count || !N::SETTLE_LOOK_REQUEST(req, 0, p, 0)) {
        N::RELEASE_APPEARANCE_REQUEST(req);
        return zh ? "部分服装不适用于当前主角" : "One or more garments are unavailable for this character";
    }
    auto err = startFinalizeAndApply(p, req, label, zh);
    if (err.empty() && grant) g_pendingLook.grants.assign(items, items + count);
    return err;
}

std::string removeClothingSlot(uint32_t slotHash, const std::string& label, bool zh) {
    if (!isAvailable() || !core::nativeExists(kFinalizeAppearance) || !core::nativeExists(kApplyAppearance)) {
        return zh ? "换装接口未就绪" : "Appearance natives not ready";
    }
    if (g_pendingLook.phase != LookPhase::Idle) {
        return zh ? "上一套服装正在处理中，请稍候" : "Previous outfit change still in progress";
    }
    Ped p = N::PLAYER_PED_ID();
    if (!p.valid()) return zh ? "玩家角色未就绪" : "Player ped not ready";

    if (!ensureSavedLook(p)) return zh ? "无法保存当前穿搭" : "Could not save the current outfit";

    uint32_t req;
    if (!createLookRequest(req)) {
        return zh ? "没有可用的外观请求槽位" : "No free appearance request slot";
    }
    if (!N::CAPTURE_PED_LOOK_FULL(p, req)) {
        N::RELEASE_APPEARANCE_REQUEST(req);
        return zh ? "无法读取当前主角外观" : "Failed to capture current ped look";
    }
    N::REMOVE_LOOK_SLOT(req, slotHash);
    preserveAnatomyComponents(p, req);
    N::SETTLE_LOOK_REQUEST(req, 0, p, kSettleAllowNudeFlags);
    return startFinalizeAndApply(p, req, label, zh, true, true);
}

std::string stripToBody(bool zh) {
    if (!isAvailable() || !core::nativeExists(kFinalizeAppearance) || !core::nativeExists(kApplyAppearance)) {
        return zh ? "换装接口未就绪" : "Appearance natives not ready";
    }
    if (g_pendingLook.phase != LookPhase::Idle) {
        return zh ? "上一套服装正在处理中，请稍候" : "Previous outfit change still in progress";
    }
    Ped p = N::PLAYER_PED_ID();
    if (!p.valid()) return zh ? "玩家角色未就绪" : "Player ped not ready";

    if (!ensureSavedLook(p)) return zh ? "无法保存当前穿搭" : "Could not save the current outfit";

    uint32_t req;
    if (!createLookRequest(req)) {
        return zh ? "没有可用的外观请求槽位" : "No free appearance request slot";
    }
    if (!N::CAPTURE_PED_LOOK_BODY(p, req)) {
        N::RELEASE_APPEARANCE_REQUEST(req);
        return zh ? "无法读取主角身体外观" : "Failed to capture body-only look";
    }
    preserveAnatomyComponents(p, req);
    return startFinalizeAndApply(p, req, zh ? "仅保留身体" : "Body Only", zh, true, true);
}

std::string saveCurrentLook(bool zh) {
    Ped p = N::PLAYER_PED_ID();
    if (!p.valid()) return zh ? "玩家角色未就绪" : "Player ped not ready";
    auto& slot = g_savedLooks[static_cast<int>(identifyProtagonist(p))];
    if (isLookBusy() || N::IS_PLAYER_SWITCH_IN_PROGRESS() || lookStillRunning(p, slot.req))
        return zh ? "请等待当前穿搭稳定后再保存" : "Wait for the current outfit to finish loading";
    const auto model = N::GET_ENTITY_MODEL(p);
    if (!core::lastNativeSucceeded()) return zh ? "无法读取当前角色" : "Character unavailable";
    uint32_t req;
    if (!createLookRequest(req)) {
        return zh ? "没有可用的外观请求槽位" : "No free appearance request slot";
    }
    if (!N::CAPTURE_PED_LOOK_FULL(p, req)) {
        N::RELEASE_APPEARANCE_REQUEST(req);
        return zh ? "无法保存当前穿搭" : "Failed to capture current look";
    }
    if (slot.valid && slot.req) {
        N::RELEASE_APPEARANCE_REQUEST(slot.req);
    }
    slot.valid = true;
    slot.req   = req;
    slot.model = model;
    return "";
}

std::string restoreSavedLook(bool zh) {
    if (g_pendingLook.phase != LookPhase::Idle) {
        return zh ? "上一套服装正在处理中，请稍候" : "Previous outfit change still in progress";
    }
    Ped p = N::PLAYER_PED_ID();
    if (!p.valid()) return zh ? "玩家角色未就绪" : "Player ped not ready";

    Protagonist who = identifyProtagonist(p);
    auto& slot = g_savedLooks[static_cast<int>(who)];
    if (!slot.valid || !slot.req || slot.model != N::GET_ENTITY_MODEL(p) || !core::lastNativeSucceeded()) {
        return zh ? "尚未保存当前主角的原穿搭" : "No saved outfit for current protagonist";
    }

    if (N::IS_PLAYER_SWITCH_IN_PROGRESS()) return zh ? "请等待角色切换结束" : "Character switch in progress";
    if (lookStillRunning(p, slot.req)) return zh ? "请等待上一项任务完成" : "A previous task is still running";
    if (!N::SETTLE_LOOK_REQUEST(slot.req, 0, p, 0))
        return zh ? "无法恢复原穿搭" : "Could not restore the original outfit";
    return startFinalizeAndApply(p, slot.req, zh ? "恢复原穿搭" : "Original Outfit", zh, true, false, LookRestore::Player);
}

std::string removePedClothingSlot(Ped target, uint32_t slotHash, const std::string& label, bool zh) {
    if (!isAvailable() || !core::nativeExists(kFinalizeAppearance) || !core::nativeExists(kApplyAppearance)) {
        return zh ? "换装接口未就绪" : "Appearance natives not ready";
    }
    if (g_pendingLook.phase != LookPhase::Idle) {
        return zh ? "上一项服装操作正在处理中，请稍候" : "Previous outfit change still in progress";
    }
    if (!target.valid() || !N::DOES_ENTITY_EXIST(target) || !N::IS_ENTITY_A_PED(target)) {
        return zh ? "请先在列表中选择一名附近角色" : "Select a nearby character first";
    }

    if (!ensureSavedTargetLook(target))
        return zh ? "无法保存原穿搭，请先恢复其他角色或刷新列表" : "Cannot save outfit. Restore other outfits or refresh the list.";

    uint32_t req;
    if (!createLookRequest(req)) {
        return zh ? "没有可用的外观请求槽位" : "No free appearance request slot";
    }
    if (!N::CAPTURE_PED_LOOK_FULL(target, req)) {
        N::RELEASE_APPEARANCE_REQUEST(req);
        return zh ? "该角色不支持读取/修改服装" : "Target ped does not support clothing edits";
    }
    N::REMOVE_LOOK_SLOT(req, slotHash);
    preserveAnatomyComponents(target, req);
    N::SETTLE_LOOK_REQUEST(req, 0, target, kSettleAllowNudeFlags);
    return startFinalizeAndApply(target, req, label, zh, false, true);
}

std::string stripPedToBody(Ped target, bool zh) {
    if (!isAvailable() || !core::nativeExists(kFinalizeAppearance) || !core::nativeExists(kApplyAppearance)) {
        return zh ? "换装接口未就绪" : "Appearance natives not ready";
    }
    if (g_pendingLook.phase != LookPhase::Idle) {
        return zh ? "上一项服装操作正在处理中，请稍候" : "Previous outfit change still in progress";
    }
    if (!target.valid() || !N::DOES_ENTITY_EXIST(target) || !N::IS_ENTITY_A_PED(target)) {
        return zh ? "请先在列表中选择一名附近角色" : "Select a nearby character first";
    }

    if (!ensureSavedTargetLook(target))
        return zh ? "无法保存原穿搭，请先恢复其他角色或刷新列表" : "Cannot save outfit. Restore other outfits or refresh the list.";

    uint32_t req;
    if (!createLookRequest(req)) {
        return zh ? "没有可用的外观请求槽位" : "No free appearance request slot";
    }
    if (!N::CAPTURE_PED_LOOK_BODY(target, req)) {
        N::RELEASE_APPEARANCE_REQUEST(req);
        return zh ? "该角色不支持清空服装" : "Target ped does not support body-only capture";
    }
    preserveAnatomyComponents(target, req);
    return startFinalizeAndApply(target, req, zh ? "指向角色已脱光" : "Target Ped Stripped", zh, false, true);
}

std::string restoreTargetPedLook(Ped target, bool zh) {
    if (g_pendingLook.phase != LookPhase::Idle) {
        return zh ? "上一项服装操作正在处理中，请稍候" : "Previous outfit change still in progress";
    }
    if (!target.valid() || !N::DOES_ENTITY_EXIST(target) || target == N::PLAYER_PED_ID() || N::IS_PLAYER_SWITCH_IN_PROGRESS()) {
        return zh ? "所选角色已变更，请刷新列表" : "Target changed. Refresh the list.";
    }
    if (lookStillRunning(target)) return zh ? "请等待上一项任务完成" : "A previous task is still running";

    SavedTargetLook* entry = nullptr;
    for (auto& s : g_savedTargetLooks) {
        if (s.valid && s.ped == target && (s.req != 0 || !s.garments.empty())) {
            entry = &s;
            break;
        }
    }
    if (!entry) {
        return zh ? "尚未保存该角色的原穿搭" : "No saved outfit for this character";
    }

    uint32_t req = 0;
    if (entry->req != 0) {
        req = entry->req;
    } else {
        if (!createLookRequest(req)) {
            return zh ? "没有可用的外观请求槽位" : "No free appearance request slot";
        }
        if (!N::CAPTURE_PED_LOOK_BODY(target, req)) {
            N::RELEASE_APPEARANCE_REQUEST(req);
            return zh ? "无法重建该角色的外观请求" : "Failed to rebuild target ped look";
        }
    }

    int added = 0;
    for (uint64_t packed : entry->garments) {
        if (N::ADD_LOOK_ITEM(req, packed)) ++added;
    }
    if (!entry->req && added != static_cast<int>(entry->garments.size())) {
        N::RELEASE_APPEARANCE_REQUEST(req);
        return zh ? "无法恢复完整穿搭" : "Could not restore the complete outfit";
    }
    if (!N::SETTLE_LOOK_REQUEST(req, 0, target, 0)) {
        finishLookRequest(req, target);
        return zh ? "无法恢复原穿搭" : "Could not restore the original outfit";
    }
    core::log("appearance: restoring target ped with req=0x%X (snapshot=%zu, re-added=%d)",
              req, entry->garments.size(), added);

    return startFinalizeAndApply(target, req, zh ? "角色原穿搭" : "Original Outfit", zh, false, false, LookRestore::Target);
}

std::string restoreAllTargetPedLooks(bool zh) {
    g_restoreQueue.clear();
    g_restoreQueueZh = zh;
    for (const auto& s : g_savedTargetLooks) {
        if (s.valid && s.ped.valid() && N::DOES_ENTITY_EXIST(s.ped) && (s.req != 0 || !s.garments.empty())) {
            g_restoreQueue.push_back(s.ped);
        }
    }
    if (g_restoreQueue.empty()) {
        return zh ? "当前没有已保存原穿搭的角色" : "No stripped characters to restore";
    }
    if (g_pendingLook.phase == LookPhase::Idle) {
        Ped first = g_restoreQueue.back();
        g_restoreQueue.pop_back();
        return restoreTargetPedLook(first, zh);
    }
    return "";
}

void tick(bool vehGod) {
    const auto now = GetTickCount64();
    drainLateTasks();
    tickVehicleSpawn(now);
    settleVehicles(now, vehGod);

    auto& look = g_pendingLook;
    if (look.phase != LookPhase::Idle) {
        const bool zh = look.zh;
        const auto state = pollTask(look.holder);
        const auto finish = [&](const std::string& message, bool applied = false) {
            if (look.holder[0]) {
                deferTask(look.holder, 0, look.req, look.targetPed,
                          look.phase == LookPhase::Applying ? look.restore : LookRestore::None);
            } else {
                finishLookRequest(look.req, look.targetPed, applied ? look.restore : LookRestore::None);
            }
            overlay::toast(message + look.label);
            look = {};
        };
        if (state == TaskState::Waiting) {
            if (now >= look.deadline) finish(zh ? "换装超时: " : "Outfit timed out: ");
            return;
        }
        if (state == TaskState::Failed)
            return finish(zh ? "换装被游戏拒绝: " : "Outfit refused: ");
        const Ped p = look.targetPed;
        if (!p.valid() || !N::DOES_ENTITY_EXIST(p) || N::IS_PLAYER_SWITCH_IN_PROGRESS() ||
            look.isPlayerTarget != (p == N::PLAYER_PED_ID()))
            return finish(zh ? "目标已变更，取消换装: " : "Target changed. Outfit cancelled: ");
        if (look.phase == LookPhase::Finalizing) {
            resolveProgramTokens();
            if (!g_cachedLookToken) return finish(zh ? "无法应用外观: " : "Look token missing: ");
            const auto applyTask = core::invoke<uint64_t>(kApplyAppearance, p, look.req, 0ull, g_cachedLookToken);
            if (!callPin(look.holder, applyTask)) return finish(zh ? "穿戴失败: " : "Apply failed: ");
            look.phase = LookPhase::Applying;
            look.deadline = now + kTaskWaitMs;
        } else {
            if (look.unhideAnatomy) unhidePedAnatomySlotsSafe(look.targetPed);
            core::log("appearance: applied '%s' successfully", look.label.c_str());
            if (!look.grants.empty()) {
                const auto result = progress::grantWardrobeGarments(look.grants.data(), static_cast<int>(look.grants.size()));
                if (result.unsupported) return finish(zh ? "已换装，衣柜未全部写入: " : "Equipped, wardrobe incomplete: ");
                if (result.submitted || result.pending)
                    return finish(zh ? "已换装，衣柜写入待确认: " : "Equipped, wardrobe update pending: ");
            }
            finish(zh ? "已换装: " : "Equipped: ", true);
        }
    }

    // Restore one saved look at a time.
    while (g_pendingLook.phase == LookPhase::Idle && !g_restoreQueue.empty()) {
        Ped next = g_restoreQueue.back();
        g_restoreQueue.pop_back();
        if (next.valid() && N::DOES_ENTITY_EXIST(next) && hasSavedTargetLook(next)) {
            const auto error = restoreTargetPedLook(next, g_restoreQueueZh);
            if (!error.empty()) overlay::toast(error);
            break;
        }
    }
}

}  // namespace spawn
