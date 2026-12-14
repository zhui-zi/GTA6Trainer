#include "spawn.h"
#include "core.h"
#include "natives.h"
#include "overlay.h"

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
constexpr int      kMaxFrames          = 300;
constexpr int      kSettleFrames       = 60;

using PinFn   = void (*)(void*, void*);
using UnpinFn = void (*)(void*);

uint8_t* g_gameBase = nullptr;
uint8_t* g_gameEnd  = nullptr;
uint8_t* g_pinFn    = nullptr;
uint8_t* g_unpinFn  = nullptr;
int      g_tlsSlot  = -1;

uint64_t g_cachedProg      = 0;
uint32_t g_cachedVehToken  = 0;
uint32_t g_cachedLookToken = 0;

struct PendingVehSpawn {
    uint64_t    holder[4] = {};
    std::string label;
    VehKind     kind      = VehKind::Ground;
    bool        warpInto  = true;
    bool        vehGod    = false;
    bool        isPolice  = false;
    Vehicle     oldVehToDelete{};
    int         frames    = 0;
};

struct SettlingVehicle {
    Vehicle veh{};
    VehKind kind   = VehKind::Ground;
    int     frames = 0;
};

enum class LookPhase { Idle, Finalizing, Applying };

struct PendingLook {
    LookPhase   phase          = LookPhase::Idle;
    uint32_t    req            = 0;
    Ped         targetPed{};
    bool        isPlayerTarget = true;
    uint64_t    holder[4]      = {};
    std::string label;
    bool        zh             = true;
    int         frames         = 0;
};

std::vector<PendingVehSpawn> g_pendingVehs;
std::vector<SettlingVehicle> g_settlingVehs;
Vehicle                      g_lastSpawnedVeh{};
Vehicle                      g_lastPoliceVeh{};

struct SavedLookSlot {
    bool     valid = false;
    uint32_t req   = 0;
    uint64_t model = 0;
};

struct SavedTargetLook {
    bool     valid = false;
    Ped      ped{};
    uint32_t req   = 0;
};

PendingLook                  g_pendingLook;
SavedLookSlot                g_savedLooks[3];  // indexed by static_cast<int>(Protagonist)
std::vector<SavedTargetLook> g_savedTargetLooks;

thread_local bool    t_inSafe  = false;
thread_local jmp_buf t_safeJmp;
PVOID g_veh = nullptr;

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
    if (!prog) return;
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
    if (!g_unpinFn) return;
    if (setjmp(t_safeJmp) == 0) {
        t_inSafe = true;
        reinterpret_cast<UnpinFn>(g_unpinFn)(holder);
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
        float gz = 0.0f;
        Vector3 normal{};
        if (N::GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD(p, reinterpret_cast<Any>(&gz), reinterpret_cast<Any>(&normal))) {
            if (std::isfinite(gz) && gz > -50.0f && std::fabs(gz - pos.z) < 40.0f) {
                *outZ = gz;
                return true;
            }
        }
    }
    return false;
}

void deleteVehicleSafe(Vehicle v) {
    if (!v.valid()) return;
    if (!N::DOES_ENTITY_EXIST(v)) return;
    N::SET_ENTITY_AS_MISSION_ENTITY(v, TRUE, TRUE);
    N::DELETE_VEHICLE(reinterpret_cast<Any>(&v));
    if (v.valid() && N::DOES_ENTITY_EXIST(v)) {
        N::DELETE_ENTITY(reinterpret_cast<Any>(&v));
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
    return N::IS_PED_MALE(p) ? Protagonist::Jason : Protagonist::Lucia;
}

bool ensureSavedLook(Ped p) {
    Protagonist who = identifyProtagonist(p);
    auto& slot = g_savedLooks[static_cast<int>(who)];
    uint64_t model = N::GET_ENTITY_MODEL(p);
    if (slot.valid && slot.model == model) return true;
    uint32_t req = N::CREATE_APPEARANCE_REQUEST();
    if ((req & 0xFFFFu) == 0xFFFFu) return false;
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
    if (!target.valid() || !N::DOES_ENTITY_EXIST(target)) return false;
    // Prune entries for vanished peds
    for (auto it = g_savedTargetLooks.begin(); it != g_savedTargetLooks.end();) {
        if (!it->valid || !it->ped.valid() || !N::DOES_ENTITY_EXIST(it->ped)) {
            if (it->req) N::RELEASE_APPEARANCE_REQUEST(it->req);
            it = g_savedTargetLooks.erase(it);
        } else {
            ++it;
        }
    }
    for (const auto& s : g_savedTargetLooks) {
        if (s.valid && s.ped == target) return true;
    }
    if (g_savedTargetLooks.size() >= 16) {
        if (g_savedTargetLooks.front().req) {
            N::RELEASE_APPEARANCE_REQUEST(g_savedTargetLooks.front().req);
        }
        g_savedTargetLooks.erase(g_savedTargetLooks.begin());
    }
    uint32_t req = N::CREATE_APPEARANCE_REQUEST();
    if ((req & 0xFFFFu) == 0xFFFFu) return false;
    if (!N::CAPTURE_PED_LOOK_FULL(target, req)) {
        N::RELEASE_APPEARANCE_REQUEST(req);
        return false;
    }
    g_savedTargetLooks.push_back({true, target, req});
    core::log("appearance: saved target ped look in req=0x%X (cache=%zu)", req, g_savedTargetLooks.size());
    return true;
}

std::string startFinalizeAndApply(Ped p, uint32_t req, const std::string& label, bool zh, bool isPlayerTarget = true) {
    resolveProgramTokens();
    if (!g_cachedLookToken) {
        N::RELEASE_APPEARANCE_REQUEST(req);
        return zh ? "当前脚本未找到外观任务令牌" : "Look task token not found";
    }

    core::nativeInit(kFinalizeAppearance);
    core::nativePush64(req);
    core::nativePush64(0);
    core::nativePush64(g_cachedLookToken);
    uint64_t task = core::nativeCall()[0];

    g_pendingLook = PendingLook{};
    if (!callPin(g_pendingLook.holder, task)) {
        N::RELEASE_APPEARANCE_REQUEST(req);
        return zh ? "游戏未返回有效的外观加载任务" : "Finalize appearance returned no valid task";
    }

    g_pendingLook.phase          = LookPhase::Finalizing;
    g_pendingLook.req            = req;
    g_pendingLook.targetPed      = p;
    g_pendingLook.isPlayerTarget = isPlayerTarget;
    g_pendingLook.label          = label;
    g_pendingLook.zh             = zh;
    g_pendingLook.frames         = 0;
    return "";
}

}  // namespace

void init(uint8_t* gameBase) {
    if (!gameBase) return;
    g_gameBase = gameBase;
    auto dos = reinterpret_cast<IMAGE_DOS_HEADER*>(gameBase);
    auto nt  = reinterpret_cast<IMAGE_NT_HEADERS64*>(gameBase + dos->e_lfanew);
    g_gameEnd = gameBase + nt->OptionalHeader.SizeOfImage;

    if (!g_veh) {
        g_veh = AddVectoredExceptionHandler(0, spawnVehHandler);
    }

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
        if (s.valid && s.ped == target) return true;
    }
    return false;
}

std::vector<NearbyPed> scanNearbyPeds(float maxDist, int maxCount) {
    std::vector<NearbyPed> out;
    Ped self = N::PLAYER_PED_ID();
    if (!self.valid() || !g_gameBase || core::gameBuild() != kKnownBuild) return out;

    uint32_t groupCount = q32(reinterpret_cast<uint64_t>(g_gameBase) + kRvaEntityMapGroupCount);
    uint64_t groupsPtr  = q64(reinterpret_cast<uint64_t>(g_gameBase) + kRvaEntityMapGroups);
    if (groupCount == 0 || groupCount > 65536 || groupsPtr < 0x10000) return out;

    Vector3 selfPos     = N::GET_ENTITY_COORDS(self, FALSE);
    float   selfHeading = N::GET_ENTITY_HEADING(self);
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
    if (!g_lastPoliceVeh.valid()) return false;
    Ped p = N::PLAYER_PED_ID();
    if (!p.valid()) return false;
    Vehicle v = N::GET_VEHICLE_PED_IS_USING(p, FALSE);
    return v.valid() && v == g_lastPoliceVeh;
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
                                bool warpInto, bool replaceLast, bool vehGod, bool isPolice) {
    if (!isAvailable()) return "Spawner patterns not ready";
    if (!g_pendingVehs.empty()) return "Previous vehicle spawn still in progress";
    Ped p = N::PLAYER_PED_ID();
    if (!p.valid()) return "Player ped not ready";

    resolveProgramTokens();
    if (!g_cachedVehToken) return "Vehicle task token not found in current script";

    // Avoid overlapping vehicles by replacing the previous spawned vehicle.
    Vehicle curVeh = N::GET_VEHICLE_PED_IS_USING(p, FALSE);
    Vehicle deferredDelete{};
    if (replaceLast && g_lastSpawnedVeh.valid() && N::DOES_ENTITY_EXIST(g_lastSpawnedVeh)) {
        if (curVeh.valid() && curVeh == g_lastSpawnedVeh) {
            if (warpInto) deferredDelete = g_lastSpawnedVeh;
        } else {
            deleteVehicleSafe(g_lastSpawnedVeh);
            if (g_lastPoliceVeh == g_lastSpawnedVeh) g_lastPoliceVeh = Vehicle{};
            g_lastSpawnedVeh = Vehicle{};
        }
    }

    Entity ref = curVeh.valid() ? curVeh : p;
    float dist = forwardDistanceFor(kind);
    Vector3 pos = N::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(ref, Vector3{0.0f, dist, 0.0f, 0.0f});
    float heading = N::GET_ENTITY_HEADING(ref);

    if (kind != VehKind::Boat) {
        float gz = 0.0f;
        if (probeGroundNear(pos, &gz)) {
            pos.z = gz + 0.25f;
        }
    }

    // Clear debris/loose vehicles around aircraft spawn points to prevent explosion on overlap
    if (kind == VehKind::Aircraft || kind == VehKind::LargeAircraft) {
        N::CLEAR_AREA(pos, (kind == VehKind::LargeAircraft) ? 14.0f : 9.0f, 0);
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

    PendingVehSpawn ps;
    ps.label          = label;
    ps.kind           = kind;
    ps.warpInto       = warpInto;
    ps.vehGod         = vehGod;
    ps.isPolice       = isPolice;
    ps.oldVehToDelete = deferredDelete;
    if (!callPin(ps.holder, task)) {
        return "Game returned no valid spawn task";
    }

    g_pendingVehs.push_back(std::move(ps));
    core::log("spawn: requested vehicle '%s' (model=0x%016llX set=0x%08X entry=%u) at (%.1f, %.1f, %.1f)",
              label.c_str(), static_cast<unsigned long long>(modelKey), popSet, popEntry, pos.x, pos.y, pos.z);
    return "";
}

}  // namespace

std::string requestVehicle(uint64_t modelKey, const std::string& label,
                           VehKind kind, bool warpInto, bool replaceLast, bool vehGod) {
    return submitVehicleCreate(modelKey, 0, 0xFFFFFFFFu, label, kind, warpInto, replaceLast, vehGod, false);
}

std::string requestPoliceCar(bool useLocalJurisdiction, const std::string& label,
                             bool warpInto, bool replaceLast, bool vehGod, bool zh) {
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

    if ((modelKey == 0 || modelKey == ~0ull) && popSet != kSetPolicePatrol) {
        popSet   = kSetPolicePatrol;
        modelKey = 0;
        entry64  = 0xFFFFFFFFull;
        N::RESOLVE_VEHICLE_POP_SET(popSet, reinterpret_cast<Any>(&modelKey), reinterpret_cast<Any>(&entry64));
    }

    if (modelKey == 0 || modelKey == ~0ull) {
        return zh ? "未能从当前辖区解析出警车模型" : "Failed to resolve police vehicle from population set";
    }

    return submitVehicleCreate(modelKey, popSet, static_cast<uint32_t>(entry64),
                               label, VehKind::Ground, warpInto, replaceLast, vehGod, true);
}

std::string applyGarments(const uint32_t* items, int count, const std::string& label,
                          bool cleanStart, bool zh, Protagonist requiredChar) {
    if (!isAvailable() || !core::nativeExists(kFinalizeAppearance) || !core::nativeExists(kApplyAppearance)) {
        return zh ? "换装接口未就绪" : "Appearance natives not ready";
    }
    if (g_pendingLook.phase != LookPhase::Idle) {
        return zh ? "上一套服装正在穿戴中，请稍候" : "Previous outfit change still in progress";
    }
    Ped p = N::PLAYER_PED_ID();
    if (!p.valid()) return zh ? "玩家角色未就绪" : "Player ped not ready";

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

    ensureSavedLook(p);

    uint32_t req = N::CREATE_APPEARANCE_REQUEST();
    if ((req & 0xFFFFu) == 0xFFFFu) {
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
    N::SETTLE_LOOK_REQUEST(req, 0, p, 0);
    core::log("appearance: '%s' added %d/%d items (req=0x%X)", label.c_str(), accepted, count, req);

    return startFinalizeAndApply(p, req, label, zh);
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

    ensureSavedLook(p);

    uint32_t req = N::CREATE_APPEARANCE_REQUEST();
    if ((req & 0xFFFFu) == 0xFFFFu) {
        return zh ? "没有可用的外观请求槽位" : "No free appearance request slot";
    }
    if (!N::CAPTURE_PED_LOOK_FULL(p, req)) {
        N::RELEASE_APPEARANCE_REQUEST(req);
        return zh ? "无法读取当前主角外观" : "Failed to capture current ped look";
    }
    N::REMOVE_LOOK_SLOT(req, slotHash);
    N::SETTLE_LOOK_REQUEST(req, 0, p, 0);
    return startFinalizeAndApply(p, req, label, zh);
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

    ensureSavedLook(p);

    uint32_t req = N::CREATE_APPEARANCE_REQUEST();
    if ((req & 0xFFFFu) == 0xFFFFu) {
        return zh ? "没有可用的外观请求槽位" : "No free appearance request slot";
    }
    if (!N::CAPTURE_PED_LOOK_BODY(p, req)) {
        N::RELEASE_APPEARANCE_REQUEST(req);
        return zh ? "无法读取主角身体外观" : "Failed to capture body-only look";
    }
    return startFinalizeAndApply(p, req, zh ? "仅保留身体" : "Body Only", zh);
}

std::string saveCurrentLook(bool zh) {
    Ped p = N::PLAYER_PED_ID();
    if (!p.valid()) return zh ? "玩家角色未就绪" : "Player ped not ready";
    uint32_t req = N::CREATE_APPEARANCE_REQUEST();
    if ((req & 0xFFFFu) == 0xFFFFu) {
        return zh ? "没有可用的外观请求槽位" : "No free appearance request slot";
    }
    if (!N::CAPTURE_PED_LOOK_FULL(p, req)) {
        N::RELEASE_APPEARANCE_REQUEST(req);
        return zh ? "无法保存当前穿搭" : "Failed to capture current look";
    }
    Protagonist who = identifyProtagonist(p);
    auto& slot = g_savedLooks[static_cast<int>(who)];
    if (slot.valid && slot.req) {
        N::RELEASE_APPEARANCE_REQUEST(slot.req);
    }
    slot.valid = true;
    slot.req   = req;
    slot.model = N::GET_ENTITY_MODEL(p);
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
    if (!slot.valid || !slot.req || slot.model != N::GET_ENTITY_MODEL(p)) {
        return zh ? "尚未保存当前主角的原穿搭" : "No saved outfit for current protagonist";
    }

    uint32_t req = slot.req;
    slot.req   = 0;
    slot.valid = false;
    slot.model = 0;
    return startFinalizeAndApply(p, req, zh ? "恢复原穿搭" : "Original Outfit", zh, true);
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

    ensureSavedTargetLook(target);

    uint32_t req = N::CREATE_APPEARANCE_REQUEST();
    if ((req & 0xFFFFu) == 0xFFFFu) {
        return zh ? "没有可用的外观请求槽位" : "No free appearance request slot";
    }
    if (!N::CAPTURE_PED_LOOK_FULL(target, req)) {
        N::RELEASE_APPEARANCE_REQUEST(req);
        return zh ? "该角色不支持读取/修改服装" : "Target ped does not support clothing edits";
    }
    N::REMOVE_LOOK_SLOT(req, slotHash);
    N::SETTLE_LOOK_REQUEST(req, 0, target, 0);
    return startFinalizeAndApply(target, req, label, zh, false);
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

    ensureSavedTargetLook(target);

    uint32_t req = N::CREATE_APPEARANCE_REQUEST();
    if ((req & 0xFFFFu) == 0xFFFFu) {
        return zh ? "没有可用的外观请求槽位" : "No free appearance request slot";
    }
    if (!N::CAPTURE_PED_LOOK_BODY(target, req)) {
        N::RELEASE_APPEARANCE_REQUEST(req);
        return zh ? "该角色不支持清空服装" : "Target ped does not support body-only capture";
    }
    return startFinalizeAndApply(target, req, zh ? "指向角色已脱光" : "Target Ped Stripped", zh, false);
}

std::string restoreTargetPedLook(Ped target, bool zh) {
    if (g_pendingLook.phase != LookPhase::Idle) {
        return zh ? "上一项服装操作正在处理中，请稍候" : "Previous outfit change still in progress";
    }
    if (!target.valid() || !N::DOES_ENTITY_EXIST(target)) {
        return zh ? "所选角色已不存在，请刷新列表" : "Selected character no longer exists";
    }
    uint32_t req = 0;
    for (auto it = g_savedTargetLooks.begin(); it != g_savedTargetLooks.end(); ++it) {
        if (it->valid && it->ped == target && it->req) {
            req = it->req;
            g_savedTargetLooks.erase(it);
            break;
        }
    }
    if (!req) {
        return zh ? "尚未保存该角色的原穿搭" : "No saved outfit for this character";
    }
    return startFinalizeAndApply(target, req, zh ? "已恢复角色原穿搭" : "Character Outfit Restored", zh, false);
}

void tick(bool vehGod) {
    // 1. Finish pending vehicle spawns
    for (auto it = g_pendingVehs.begin(); it != g_pendingVehs.end();) {
        it->frames++;
        uint64_t at = resolveStrong(static_cast<uint32_t>(it->holder[0]));
        uint64_t q[8] = {};
        if (at && safeRead(at, q, sizeof(q)) && ((q[2] >> 16) & 0xFF) == 5) {
            callUnpin(it->holder);
            if (q[4] != 0) {
                core::log("spawn: vehicle '%s' refused by game", it->label.c_str());
                overlay::toast("刷出失败: " + it->label);
            } else {
                Vehicle v{};
                memcpy(static_cast<void*>(&v), &q[5], sizeof(Vehicle));
                if (v.valid()) {
                    N::SET_ENTITY_INVINCIBLE(v, TRUE);
                    claimVehicle(v);
                    if (it->isPolice) {
                        g_lastPoliceVeh = v;
                    }
                    if (it->kind != VehKind::Boat) {
                        N::SET_VEHICLE_ON_GROUND_PROPERLY(v, FALSE, 0, FALSE);
                    }
                    if (it->warpInto) {
                        Ped p = N::PLAYER_PED_ID();
                        if (p.valid()) N::SET_PED_INTO_VEHICLE(p, v, -1);
                    }
                    if (it->oldVehToDelete.valid() && it->oldVehToDelete != v) {
                        deleteVehicleSafe(it->oldVehToDelete);
                    }
                    N::SET_VEHICLE_ENGINE_ON(v, TRUE, TRUE, FALSE);
                    g_lastSpawnedVeh = v;
                    g_settlingVehs.push_back({v, it->kind, 0});
                    core::log("spawn: vehicle '%s' spawned successfully", it->label.c_str());
                    overlay::toast("已刷出载具: " + it->label);
                }
            }
            it = g_pendingVehs.erase(it);
        } else if (it->frames >= kMaxFrames) {
            callUnpin(it->holder);
            core::log("spawn: vehicle '%s' timed out after %d frames", it->label.c_str(), kMaxFrames);
            overlay::toast("刷出超时: " + it->label);
            it = g_pendingVehs.erase(it);
        } else {
            ++it;
        }
    }

    // 2. Ground-settle & temporary spawn protection for newly spawned vehicles
    for (auto it = g_settlingVehs.begin(); it != g_settlingVehs.end();) {
        it->frames++;
        if (!it->veh.valid() || !N::DOES_ENTITY_EXIST(it->veh)) {
            it = g_settlingVehs.erase(it);
            continue;
        }
        if (it->frames == 3) {
            claimVehicle(it->veh);
            if (it->kind != VehKind::Boat) {
                N::SET_VEHICLE_ON_GROUND_PROPERLY(it->veh, FALSE, 0, FALSE);
            }
        }
        if (it->frames >= kSettleFrames) {
            if (!vehGod) {
                N::SET_ENTITY_INVINCIBLE(it->veh, FALSE);
            }
            it = g_settlingVehs.erase(it);
        } else {
            ++it;
        }
    }

    // 3. Finish pending protagonist appearance change (Finalize -> Apply -> Release)
    if (g_pendingLook.phase == LookPhase::Finalizing) {
        g_pendingLook.frames++;
        uint64_t at = resolveStrong(static_cast<uint32_t>(g_pendingLook.holder[0]));
        uint64_t q[8] = {};
        bool done = at && safeRead(at, q, sizeof(q)) && ((q[2] >> 16) & 0xFF) == 5;
        if (done) {
            callUnpin(g_pendingLook.holder);
            if (q[4] != 0) {
                N::RELEASE_APPEARANCE_REQUEST(g_pendingLook.req);
                g_pendingLook.phase = LookPhase::Idle;
                core::log("appearance: finalize refused for '%s'", g_pendingLook.label.c_str());
                overlay::toast(std::string(g_pendingLook.zh ? "服装加载被拒绝: " : "Finalize refused: ") + g_pendingLook.label);
                return;
            }
            // Re-resolve Task<Look> for the CURRENT script program (program may have changed between frames!)
            resolveProgramTokens();
            if (!g_cachedLookToken) {
                N::RELEASE_APPEARANCE_REQUEST(g_pendingLook.req);
                g_pendingLook.phase = LookPhase::Idle;
                overlay::toast(std::string(g_pendingLook.zh ? "未找到外观应用令牌: " : "Look token missing: ") + g_pendingLook.label);
                return;
            }

            Ped p = g_pendingLook.targetPed;
            if (g_pendingLook.isPlayerTarget) {
                Ped cur = N::PLAYER_PED_ID();
                if (!cur.valid() || cur != g_pendingLook.targetPed) {
                    N::RELEASE_APPEARANCE_REQUEST(g_pendingLook.req);
                    g_pendingLook.phase = LookPhase::Idle;
                    core::log("appearance: aborted '%s' because player ped changed mid-apply", g_pendingLook.label.c_str());
                    overlay::toast(g_pendingLook.zh ? "角色已切换，已取消换装" : "Protagonist changed; outfit cancelled");
                    return;
                }
                p = cur;
            } else {
                if (!p.valid() || !N::DOES_ENTITY_EXIST(p)) {
                    N::RELEASE_APPEARANCE_REQUEST(g_pendingLook.req);
                    g_pendingLook.phase = LookPhase::Idle;
                    core::log("appearance: aborted '%s' because target ped vanished", g_pendingLook.label.c_str());
                    overlay::toast(g_pendingLook.zh ? "目标角色已消失，已取消" : "Target ped vanished; cancelled");
                    return;
                }
            }

            core::nativeInit(kApplyAppearance);
            core::nativePush64(p.a);
            core::nativePush64(p.b);
            core::nativePush64(g_pendingLook.req);
            core::nativePush64(0);
            core::nativePush64(g_cachedLookToken);
            uint64_t applyTask = core::nativeCall()[0];

            memset(g_pendingLook.holder, 0, sizeof(g_pendingLook.holder));
            if (callPin(g_pendingLook.holder, applyTask)) {
                g_pendingLook.phase  = LookPhase::Applying;
                g_pendingLook.frames = 0;
            } else {
                N::RELEASE_APPEARANCE_REQUEST(g_pendingLook.req);
                g_pendingLook.phase = LookPhase::Idle;
                overlay::toast(std::string(g_pendingLook.zh ? "穿戴失败: " : "Apply failed: ") + g_pendingLook.label);
            }
        } else if (g_pendingLook.frames >= kMaxFrames) {
            callUnpin(g_pendingLook.holder);
            N::RELEASE_APPEARANCE_REQUEST(g_pendingLook.req);
            g_pendingLook.phase = LookPhase::Idle;
            overlay::toast(std::string(g_pendingLook.zh ? "服装加载超时: " : "Outfit load timed out: ") + g_pendingLook.label);
        }
    } else if (g_pendingLook.phase == LookPhase::Applying) {
        g_pendingLook.frames++;
        uint64_t at = resolveStrong(static_cast<uint32_t>(g_pendingLook.holder[0]));
        uint64_t q[8] = {};
        bool done = at && safeRead(at, q, sizeof(q)) && ((q[2] >> 16) & 0xFF) == 5;
        if (done) {
            callUnpin(g_pendingLook.holder);
            N::RELEASE_APPEARANCE_REQUEST(g_pendingLook.req);
            core::log("appearance: applied '%s' successfully", g_pendingLook.label.c_str());
            overlay::toast(std::string(g_pendingLook.zh ? "已换装: " : "Equipped: ") + g_pendingLook.label);
            g_pendingLook.phase = LookPhase::Idle;
        } else if (g_pendingLook.frames >= kMaxFrames) {
            callUnpin(g_pendingLook.holder);
            N::RELEASE_APPEARANCE_REQUEST(g_pendingLook.req);
            g_pendingLook.phase = LookPhase::Idle;
            overlay::toast(std::string(g_pendingLook.zh ? "穿戴超时: " : "Outfit apply timed out: ") + g_pendingLook.label);
        }
    }
}

}  // namespace spawn
