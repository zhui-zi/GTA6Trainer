#include "spawn.h"
#include "core.h"
#include "natives.h"
#include "overlay.h"

#include <windows.h>
#include <intrin.h>

#include <algorithm>
#include <csetjmp>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

namespace spawn {

namespace {

constexpr uint64_t kVehicleTask   = 0xB160382E3F59FF92ull;
constexpr uint64_t kCreateVehicle = 0xE964952958DEF7B3ull;
constexpr int      kMaxFrames     = 300;

using PinFn   = void (*)(void*, void*);
using UnpinFn = void (*)(void*);

uint8_t* g_gameBase = nullptr;
uint8_t* g_gameEnd  = nullptr;
uint8_t* g_pinFn    = nullptr;
uint8_t* g_unpinFn  = nullptr;
int      g_tlsSlot  = -1;

uint64_t g_cachedProg  = 0;
uint32_t g_cachedToken = 0;

struct PendingSpawn {
    uint64_t    holder[4] = {};
    std::string label;
    bool        warpInto  = true;
    int         frames    = 0;
};
std::vector<PendingSpawn> g_pending;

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

uint32_t vehicleTaskToken() {
    uint64_t prog = currentProgram();
    if (!prog) return 0;
    if (prog == g_cachedProg && g_cachedToken != 0) return g_cachedToken;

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
                if (h == kVehicleTask) {
                    g_cachedProg  = prog;
                    g_cachedToken = first + k;
                    return g_cachedToken;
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

std::string requestVehicle(uint64_t modelKey, const std::string& label, bool warpInto) {
    if (!isAvailable()) return "Spawner patterns not ready";
    Ped p = N::PLAYER_PED_ID();
    if (!p.valid()) return "Player ped not ready";

    uint32_t token = vehicleTaskToken();
    if (!token) return "Vehicle task token not found in current script";

    Vector3 pos = N::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(p, Vector3{0.0f, 5.5f, 0.5f, 0.0f});
    float heading = N::GET_ENTITY_HEADING(p);

    uint64_t cells[14] = {modelKey, 0, 0, 0xFFFFFFFF00000000ull};
    memcpy(&cells[4], &pos, 12);
    memcpy(&cells[6], &heading, 4);
    cells[7]  = 0x10100;
    cells[10] = 0xBF80000000000000ull;
    cells[13] = token;

    core::nativeInit(kCreateVehicle);
    for (uint64_t c : cells) core::nativePush64(c);
    uint64_t task = core::nativeCall()[0];

    PendingSpawn ps;
    ps.label    = label;
    ps.warpInto = warpInto;
    if (!callPin(ps.holder, task)) {
        return "Game returned no valid spawn task";
    }

    g_pending.push_back(std::move(ps));
    core::log("spawn: requested vehicle '%s' (0x%016llX)", label.c_str(), static_cast<unsigned long long>(modelKey));
    return "";
}

void tick() {
    if (g_pending.empty()) return;
    for (auto it = g_pending.begin(); it != g_pending.end();) {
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
                memcpy(&v, &q[5], sizeof(Vehicle));
                if (v.valid()) {
                    if (it->warpInto) {
                        Ped p = N::PLAYER_PED_ID();
                        if (p.valid()) N::SET_PED_INTO_VEHICLE(p, v, -1);
                    }
                    N::SET_VEHICLE_ENGINE_ON(v, TRUE, TRUE, FALSE);
                    core::log("spawn: vehicle '%s' spawned successfully", it->label.c_str());
                    overlay::toast("已刷出载具: " + it->label);
                }
            }
            it = g_pending.erase(it);
        } else if (it->frames >= kMaxFrames) {
            core::log("spawn: vehicle '%s' timed out after %d frames", it->label.c_str(), kMaxFrames);
            overlay::toast("刷出超时: " + it->label);
            it = g_pending.erase(it);
        } else {
            ++it;
        }
    }
}

}  // namespace spawn
