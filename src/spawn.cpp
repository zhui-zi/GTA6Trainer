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

constexpr uint64_t kVehicleTask   = 0xB160382E3F59FF92ull;
constexpr uint64_t kCreateVehicle = 0xE964952958DEF7B3ull;
constexpr uint64_t kPedTask       = 0x50C400F33D4A0D55ull;
constexpr uint64_t kCreatePed     = 0x84FAC91ED5FE7B56ull;
constexpr int      kMaxFrames     = 300;
constexpr int      kSettleFrames  = 60;

using PinFn   = void (*)(void*, void*);
using UnpinFn = void (*)(void*);

uint8_t* g_gameBase = nullptr;
uint8_t* g_gameEnd  = nullptr;
uint8_t* g_pinFn    = nullptr;
uint8_t* g_unpinFn  = nullptr;
int      g_tlsSlot  = -1;

uint64_t g_cachedProg     = 0;
uint32_t g_cachedVehToken = 0;
uint32_t g_cachedPedToken = 0;

struct PendingVehSpawn {
    uint64_t    holder[4] = {};
    std::string label;
    VehKind     kind      = VehKind::Ground;
    bool        warpInto  = true;
    bool        vehGod    = false;
    Vehicle     oldVehToDelete{};
    int         frames    = 0;
};

struct SettlingVehicle {
    Vehicle veh{};
    VehKind kind   = VehKind::Ground;
    int     frames = 0;
};

struct PendingPedSwitch {
    bool        active    = false;
    uint64_t    holder[4] = {};
    std::string label;
    bool        zh        = true;
    Ped         parkedCur{};
    int         frames    = 0;
};

std::vector<PendingVehSpawn> g_pendingVehs;
std::vector<SettlingVehicle> g_settlingVehs;
Vehicle                      g_lastSpawnedVeh{};

PendingPedSwitch g_pendingPed;
Ped              g_ownPed{};
Ped              g_modelPed{};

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

uint32_t findTaskToken(uint64_t taskHash) {
    uint64_t prog = currentProgram();
    if (!prog) return 0;
    if (prog == g_cachedProg) {
        if (taskHash == kVehicleTask && g_cachedVehToken != 0) return g_cachedVehToken;
        if (taskHash == kPedTask     && g_cachedPedToken != 0) return g_cachedPedToken;
    } else {
        g_cachedProg     = prog;
        g_cachedVehToken = 0;
        g_cachedPedToken = 0;
    }

    uint64_t tab = q64(prog + 0x148);
    uint32_t cnt = q32(prog + 0x144);
    if (!tab || cnt == 0) return 0;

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
                if (h == taskHash) {
                    uint32_t tok = first + k;
                    if (taskHash == kVehicleTask) g_cachedVehToken = tok;
                    if (taskHash == kPedTask)     g_cachedPedToken = tok;
                    return tok;
                }
            }
        }
    }
    return 0;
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
// Helpers: Ground probing, safe deletion, ped parking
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

void deletePedSafe(Ped p) {
    if (!p.valid()) return;
    if (!N::DOES_ENTITY_EXIST(p)) return;
    N::DELETE_ENTITY(reinterpret_cast<Any>(&p));
}

void parkPed(Ped p, bool on) {
    if (!p.valid()) return;
    N::SET_ENTITY_VISIBLE(p, on ? FALSE : TRUE);
    N::SET_ENTITY_COLLISION(p, on ? FALSE : TRUE, on ? FALSE : TRUE, FALSE);
    N::FREEZE_ENTITY_POSITION(p, on ? TRUE : FALSE);
    N::SET_ENTITY_INVINCIBLE(p, on ? TRUE : FALSE);
}

void rememberPeds() {
    wchar_t v[96] = L"";
    if (g_ownPed.valid()) {
        swprintf(v, 96, L"%llx %llx %llx %llx",
                 static_cast<unsigned long long>(g_ownPed.a),
                 static_cast<unsigned long long>(g_ownPed.b),
                 static_cast<unsigned long long>(g_modelPed.a),
                 static_cast<unsigned long long>(g_modelPed.b));
    }
    SetEnvironmentVariableW(L"GTA6TRAINER_CHANGED_PED", g_ownPed.valid() ? v : nullptr);
}

void recallPeds() {
    wchar_t v[96] = {};
    unsigned long long n[4] = {};
    if (GetEnvironmentVariableW(L"GTA6TRAINER_CHANGED_PED", v, 96) &&
        swscanf(v, L"%llx %llx %llx %llx", &n[0], &n[1], &n[2], &n[3]) == 4) {
        g_ownPed   = {n[0], n[1]};
        g_modelPed = {n[2], n[3]};
    }
}

bool forgetIfReplaced() {
    if (!g_ownPed.valid()) return false;
    Ped cur = N::PLAYER_PED_ID();
    if (cur == g_modelPed) return false;
    if (N::DOES_ENTITY_EXIST(g_ownPed)) parkPed(g_ownPed, false);
    g_ownPed   = Ped{};
    g_modelPed = Ped{};
    rememberPeds();
    return true;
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

    recallPeds();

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

bool isChangedPed() {
    forgetIfReplaced();
    return g_ownPed.valid();
}

std::string requestVehicle(uint64_t modelKey, const std::string& label,
                           VehKind kind, bool warpInto, bool replaceLast, bool vehGod) {
    if (!isAvailable()) return "Spawner patterns not ready";
    Ped p = N::PLAYER_PED_ID();
    if (!p.valid()) return "Player ped not ready";

    uint32_t token = findTaskToken(kVehicleTask);
    if (!token) return "Vehicle task token not found in current script";

    // Avoid overlapping vehicles by replacing the previous spawned vehicle.
    Vehicle curVeh = N::GET_VEHICLE_PED_IS_USING(p, FALSE);
    Vehicle deferredDelete{};
    if (replaceLast && g_lastSpawnedVeh.valid() && N::DOES_ENTITY_EXIST(g_lastSpawnedVeh)) {
        if (curVeh.valid() && curVeh == g_lastSpawnedVeh) {
            if (warpInto) deferredDelete = g_lastSpawnedVeh;
        } else {
            deleteVehicleSafe(g_lastSpawnedVeh);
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

    uint64_t cells[14] = {modelKey, 0, 0, 0xFFFFFFFF00000000ull};
    memcpy(&cells[4], &pos, 12);
    memcpy(&cells[6], &heading, 4);
    cells[7]  = 0x10100;
    cells[10] = 0xBF80000000000000ull;
    cells[13] = token;

    core::nativeInit(kCreateVehicle);
    for (uint64_t c : cells) core::nativePush64(c);
    uint64_t task = core::nativeCall()[0];

    PendingVehSpawn ps;
    ps.label          = label;
    ps.kind           = kind;
    ps.warpInto       = warpInto;
    ps.vehGod         = vehGod;
    ps.oldVehToDelete = deferredDelete;
    if (!callPin(ps.holder, task)) {
        return "Game returned no valid spawn task";
    }

    g_pendingVehs.push_back(std::move(ps));
    core::log("spawn: requested vehicle '%s' (0x%016llX) at (%.1f, %.1f, %.1f)",
              label.c_str(), static_cast<unsigned long long>(modelKey), pos.x, pos.y, pos.z);
    return "";
}

std::string requestPedSwitch(uint64_t modelKey, const std::string& label, bool zh) {
    if (!isAvailable() || !core::nativeExists(kCreatePed)) {
        return zh ? "角色切换接口未就绪" : "Ped spawner not ready";
    }
    if (g_pendingPed.active) {
        return zh ? "上一个换装请求正在处理中" : "Previous outfit change still pending";
    }
    Ped cur = N::PLAYER_PED_ID();
    if (!cur.valid()) return zh ? "玩家角色未就绪" : "Player ped not ready";

    Vehicle curVeh = N::GET_VEHICLE_PED_IS_USING(cur, FALSE);
    if (curVeh.valid()) {
        return zh ? "请先下车再更换制服/角色" : "Get out of the vehicle first";
    }

    forgetIfReplaced();

    uint32_t token = findTaskToken(kPedTask);
    if (!token) return zh ? "当前脚本未找到角色生成令牌" : "Ped task token not found";

    Vector3 at = N::GET_ENTITY_COORDS(cur, FALSE);
    float heading = N::GET_ENTITY_HEADING(cur);
    parkPed(cur, true);

    uint64_t cells[14] = {
        modelKey, 0, 0, 0,
        1, 0, 1, 0,
        0, static_cast<uint32_t>(-15793149), 1, 0, 0,
        token
    };
    memcpy(&cells[1], &at, 16);
    memcpy(&cells[3], &heading, 4);

    core::nativeInit(kCreatePed);
    for (uint64_t c : cells) core::nativePush64(c);
    uint64_t task = core::nativeCall()[0];

    g_pendingPed = PendingPedSwitch{};
    if (!callPin(g_pendingPed.holder, task)) {
        parkPed(cur, false);
        return zh ? "游戏未返回有效的角色生成任务" : "Game returned no valid ped task";
    }
    g_pendingPed.active    = true;
    g_pendingPed.label     = label;
    g_pendingPed.zh        = zh;
    g_pendingPed.parkedCur = cur;
    g_pendingPed.frames    = 0;

    core::log("spawn: requested ped switch '%s' (0x%016llX)", label.c_str(), static_cast<unsigned long long>(modelKey));
    return "";
}

std::string restoreOwnPed(bool zh) {
    if (g_pendingPed.active) {
        return zh ? "换装请求正在处理中，请稍候" : "Outfit change in progress";
    }
    if (!g_ownPed.valid() || forgetIfReplaced()) {
        return zh ? "当前已经是原主角" : "Already your own character";
    }
    Ped cur = N::PLAYER_PED_ID();
    if (!cur.valid()) return zh ? "玩家角色未就绪" : "Player ped not ready";

    Vehicle curVeh = N::GET_VEHICLE_PED_IS_USING(cur, FALSE);
    if (curVeh.valid()) {
        return zh ? "请先下车再恢复原主角" : "Get out of the vehicle first";
    }

    Ped own = g_ownPed;
    if (!N::DOES_ENTITY_EXIST(own)) {
        g_ownPed   = Ped{};
        g_modelPed = Ped{};
        rememberPeds();
        return zh ? "原主角实体已消失，请读取存档恢复" : "Own character no longer exists; load a save";
    }

    Vector3 pos = N::GET_ENTITY_COORDS(cur, FALSE);
    float heading = N::GET_ENTITY_HEADING(cur);
    N::SET_ENTITY_COORDS(own, pos, FALSE, FALSE, FALSE, FALSE, -1.0f);
    N::SET_ENTITY_HEADING(own, heading);
    parkPed(cur, true);
    parkPed(own, false);

    N::CHANGE_PLAYER_PED(N::GET_PLAYER_INDEX(), own, FALSE, TRUE, FALSE);
    if (N::PLAYER_PED_ID() != own) {
        parkPed(own, true);
        parkPed(cur, false);
        return zh ? "游戏拒绝切换回原主角" : "Game refused to switch back";
    }

    deletePedSafe(cur);
    g_ownPed   = Ped{};
    g_modelPed = Ped{};
    rememberPeds();
    return "";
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
                    // Brief spawn invincibility while settling so planes/cars never explode on spawn
                    N::SET_ENTITY_INVINCIBLE(v, TRUE);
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
        // Re-snap to ground on frame 3 after physics wakes up
        if (it->frames == 3 && it->kind != VehKind::Boat) {
            N::SET_VEHICLE_ON_GROUND_PROPERLY(it->veh, FALSE, 0, FALSE);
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

    // 3. Finish pending ped switch (outfit / uniform)
    if (g_pendingPed.active) {
        g_pendingPed.frames++;
        uint64_t at = resolveStrong(static_cast<uint32_t>(g_pendingPed.holder[0]));
        uint64_t q[8] = {};
        if (at && safeRead(at, q, sizeof(q)) && ((q[2] >> 16) & 0xFF) == 5) {
            callUnpin(g_pendingPed.holder);
            bool ok = false;
            if (q[4] == 0) {
                Ped newPed{};
                memcpy(static_cast<void*>(&newPed), &q[5], sizeof(Ped));
                if (newPed.valid() && N::DOES_ENTITY_EXIST(newPed)) {
                    N::CHANGE_PLAYER_PED(N::GET_PLAYER_INDEX(), newPed, FALSE, TRUE, FALSE);
                    if (N::PLAYER_PED_ID() == newPed) {
                        if (!g_ownPed.valid()) {
                            g_ownPed = g_pendingPed.parkedCur;
                        } else if (g_pendingPed.parkedCur != g_ownPed) {
                            deletePedSafe(g_pendingPed.parkedCur);
                        }
                        g_modelPed = newPed;
                        rememberPeds();
                        ok = true;
                        core::log("spawn: switched player ped to '%s'", g_pendingPed.label.c_str());
                        overlay::toast(std::string(g_pendingPed.zh ? "已换装: " : "Equipped: ") + g_pendingPed.label);
                    } else {
                        deletePedSafe(newPed);
                    }
                }
            }
            if (!ok) {
                parkPed(g_pendingPed.parkedCur, false);
                core::log("spawn: ped switch '%s' failed or refused", g_pendingPed.label.c_str());
                overlay::toast(std::string(g_pendingPed.zh ? "换装失败: " : "Outfit failed: ") + g_pendingPed.label);
            }
            g_pendingPed.active = false;
        } else if (g_pendingPed.frames >= kMaxFrames) {
            parkPed(g_pendingPed.parkedCur, false);
            core::log("spawn: ped switch '%s' timed out", g_pendingPed.label.c_str());
            overlay::toast(std::string(g_pendingPed.zh ? "换装超时: " : "Outfit timed out: ") + g_pendingPed.label);
            g_pendingPed.active = false;
        }
    }
}

}  // namespace spawn
