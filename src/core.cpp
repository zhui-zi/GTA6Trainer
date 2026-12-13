#include "core.h"
#include "cash.h"
#include "progress.h"
#include "spawn.h"
#include "natives.h"
#include "overlay.h"
#include "trainer.h"
#include "../third_party/minhook/MinHook.h"

#include <psapi.h>
#include <shlobj.h>
#include <xinput.h>

#include <algorithm>
#include <atomic>
#include <csetjmp>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace core {

namespace {

constexpr uint64_t kPlayerPedId   = 0x6471F11FF69D8A77ull;
constexpr uint64_t kGetFrameCount = 0x030EFF3E882056A7ull;
constexpr uint64_t kThisThread    = 0x9410969FAAADA3CBull;
constexpr int64_t  kElectFrames   = 60;
constexpr int64_t  kLostFrames    = 90;
constexpr int      kFaultCutoff   = 3;

std::wstring g_dataDir;
FILE*        g_logFile = nullptr;
std::mutex   g_logMutex;

uint8_t*     g_base = nullptr;
uint32_t     g_build = 0;
wchar_t      g_imageName[MAX_PATH] = L"";
std::unordered_map<uint64_t, NativeHandler> g_natives;

NativeHandler g_origPlayerPedId = nullptr;
NativeHandler g_frameCount      = nullptr;
NativeHandler g_thisThread      = nullptr;

std::atomic<bool> g_running{false};
std::atomic<bool> g_ticking{false};
int64_t g_lastFrame  = -1;
int64_t g_electStart = -1;
int64_t g_chosen     = -1;
int64_t g_chosenSeen = 0;
struct SeenThread { int64_t id, frames, last; };
std::vector<SeenThread> g_seen;

// Native invocation state (script thread only)
thread_local uint64_t g_args[32];
thread_local uint64_t g_ret[4];
thread_local int32_t  g_argc = 0;
thread_local uint64_t g_id   = 0;

// Thread-local VEH guard for safe native calls under GCC/MinGW
thread_local bool     t_inNative = false;
thread_local DWORD    t_faultCode = 0;
thread_local jmp_buf  t_jmpBuf;
PVOID g_vehHandle = nullptr;

std::mutex g_faultMutex;
std::unordered_map<uint64_t, int> g_faultRun;
std::unordered_set<uint64_t>      g_warned;

// Input state & hooks (block game input while menu is open)
bool g_keyCur[256]  = {};
bool g_keyPrev[256] = {};
WORD g_padCur       = 0;
WORD g_padPrev      = 0;

std::atomic<bool>      g_inputBlocked{false};
std::atomic<ULONGLONG> g_inputBlockAt{0};
std::atomic<ULONGLONG> g_unblockGraceUntil{0};
std::atomic<uint32_t>  g_sdlPadBits{0};
std::atomic<ULONGLONG> g_sdlPadAt{0};

using GetAsyncKeyStateFn = SHORT(WINAPI*)(int);
using GetKeyStateFn      = SHORT(WINAPI*)(int);
using GetKeyboardStateFn = BOOL(WINAPI*)(PBYTE);
using PeekMessageWFn     = BOOL(WINAPI*)(LPMSG, HWND, UINT, UINT, UINT);
using PeekMessageAFn     = BOOL(WINAPI*)(LPMSG, HWND, UINT, UINT, UINT);
using XInputGetStateFn   = DWORD(WINAPI*)(DWORD, XINPUT_STATE*);
using SdlGetBtnFn        = bool(*)(void*, int);
using SdlGetKbStateFn    = const bool*(*)(int*);
using SdlPollEventFn     = bool(*)(void*);

GetAsyncKeyStateFn g_origGetAsyncKeyState = GetAsyncKeyState;
GetKeyStateFn      g_origGetKeyState      = GetKeyState;
GetKeyboardStateFn g_origGetKeyboardState = nullptr;
PeekMessageWFn     g_origPeekMessageW     = nullptr;
PeekMessageAFn     g_origPeekMessageA     = nullptr;
XInputGetStateFn   g_origXInputGetState   = nullptr;
XInputGetStateFn   g_origXInputGetStateEx = nullptr;
SdlGetBtnFn        g_origSdlGetBtn        = nullptr;
SdlGetKbStateFn    g_origSdlGetKbState    = nullptr;
SdlPollEventFn     g_origSdlPollEvent     = nullptr;
bool               g_sdlHooked            = false;
bool               g_zeroSdlKeys[512]     = {};

constexpr WORD kPadNavMask =
    XINPUT_GAMEPAD_DPAD_UP | XINPUT_GAMEPAD_DPAD_DOWN |
    XINPUT_GAMEPAD_DPAD_LEFT | XINPUT_GAMEPAD_DPAD_RIGHT |
    XINPUT_GAMEPAD_A | XINPUT_GAMEPAD_B;

bool isInputBlockedNow() {
    ULONGLONG now = GetTickCount64();
    if (g_inputBlocked.load(std::memory_order_relaxed)) {
        ULONGLONG at = g_inputBlockAt.load(std::memory_order_relaxed);
        if ((now - at) < 500) return true;
    }
    return now < g_unblockGraceUntil.load(std::memory_order_relaxed);
}

bool isMenuKey(int vk) {
    switch (vk) {
        case VK_UP: case VK_DOWN: case VK_LEFT: case VK_RIGHT:
        case VK_RETURN: case VK_BACK: case VK_ESCAPE: case VK_SPACE: case VK_F5:
        case VK_NUMPAD0: case VK_NUMPAD2: case VK_NUMPAD4:
        case VK_NUMPAD5: case VK_NUMPAD6: case VK_NUMPAD8:
            return true;
        default:
            return false;
    }
}

SHORT WINAPI hkGetAsyncKeyState(int vk) {
    if (isInputBlockedNow()) return 0;
    return g_origGetAsyncKeyState(vk);
}

SHORT WINAPI hkGetKeyState(int vk) {
    if (isInputBlockedNow()) return 0;
    return g_origGetKeyState(vk);
}

BOOL WINAPI hkGetKeyboardState(PBYTE lpKeyState) {
    BOOL ok = g_origGetKeyboardState(lpKeyState);
    if (ok && lpKeyState && isInputBlockedNow()) {
        memset(lpKeyState, 0, 256);
    }
    return ok;
}

bool shouldSwallowWinMsg(const MSG* msg, UINT wRemoveMsg) {
    if (!msg || !(wRemoveMsg & PM_REMOVE) || !isInputBlockedNow()) return false;
    if (msg->message == WM_KEYDOWN || msg->message == WM_SYSKEYDOWN) {
        return isMenuKey(static_cast<int>(msg->wParam));
    }
    if (msg->message == WM_CHAR) {
        return true;
    }
    return false;
}

BOOL WINAPI hkPeekMessageW(LPMSG lpMsg, HWND hWnd, UINT wMsgFilterMin, UINT wMsgFilterMax, UINT wRemoveMsg) {
    for (int guard = 0; guard < 32; ++guard) {
        BOOL r = g_origPeekMessageW(lpMsg, hWnd, wMsgFilterMin, wMsgFilterMax, wRemoveMsg);
        if (!r) return FALSE;
        if (!shouldSwallowWinMsg(lpMsg, wRemoveMsg)) return TRUE;
    }
    return FALSE;
}

BOOL WINAPI hkPeekMessageA(LPMSG lpMsg, HWND hWnd, UINT wMsgFilterMin, UINT wMsgFilterMax, UINT wRemoveMsg) {
    for (int guard = 0; guard < 32; ++guard) {
        BOOL r = g_origPeekMessageA(lpMsg, hWnd, wMsgFilterMin, wMsgFilterMax, wRemoveMsg);
        if (!r) return FALSE;
        if (!shouldSwallowWinMsg(lpMsg, wRemoveMsg)) return TRUE;
    }
    return FALSE;
}

DWORD WINAPI hkXInputGetState(DWORD idx, XINPUT_STATE* st) {
    DWORD r = g_origXInputGetState(idx, st);
    if (r == ERROR_SUCCESS && st && isInputBlockedNow()) {
        st->Gamepad.wButtons &= ~kPadNavMask;
    }
    return r;
}

DWORD WINAPI hkXInputGetStateEx(DWORD idx, XINPUT_STATE* st) {
    DWORD r = g_origXInputGetStateEx(idx, st);
    if (r == ERROR_SUCCESS && st && isInputBlockedNow()) {
        st->Gamepad.wButtons &= ~kPadNavMask;
    }
    return r;
}

bool hkSdlGetGamepadButton(void* pad, int btn) {
    bool down = g_origSdlGetBtn(pad, btn);
    if (btn >= 0 && btn < 20) {
        uint32_t mask = 1u << btn;
        if (down) g_sdlPadBits.fetch_or(mask, std::memory_order_relaxed);
        else      g_sdlPadBits.fetch_and(~mask, std::memory_order_relaxed);
        g_sdlPadAt.store(GetTickCount64(), std::memory_order_relaxed);
    }
    if (down && isInputBlockedNow()) {
        // SDL3: 0=South(A), 1=East(B), 11=Up, 12=Down, 13=Left, 14=Right
        if (btn == 0 || btn == 1 || (btn >= 11 && btn <= 14)) return false;
    }
    return down;
}

const bool* hkSdlGetKeyboardState(int* numkeys) {
    const bool* real = g_origSdlGetKbState(numkeys);
    if (isInputBlockedNow()) {
        if (numkeys && *numkeys > 512) *numkeys = 512;
        return g_zeroSdlKeys;
    }
    return real;
}

bool hkSdlPollEvent(void* ev) {
    for (int guard = 0; guard < 64; ++guard) {
        bool has = g_origSdlPollEvent(ev);
        if (!has || !ev) return has;
        if (!isInputBlockedNow()) return true;

        uint32_t type = 0;
        memcpy(&type, ev, sizeof(type));
        // SDL3: 0x300=KEY_DOWN, 0x302=TEXT_EDITING, 0x303=TEXT_INPUT
        if (type == 0x300u || type == 0x302u || type == 0x303u) {
            continue;
        }
        // SDL3: 0x651=GAMEPAD_BUTTON_DOWN (button byte at offset 20)
        if (type == 0x651u) {
            uint8_t btn = reinterpret_cast<const uint8_t*>(ev)[20];
            if (btn == 0 || btn == 1 || (btn >= 11 && btn <= 14)) {
                continue;
            }
        }
        return true;
    }
    return false;
}

LONG CALLBACK nativeVehHandler(PEXCEPTION_POINTERS info) {
    if (!t_inNative) return EXCEPTION_CONTINUE_SEARCH;
    DWORD code = info->ExceptionRecord->ExceptionCode;
    if (code == EXCEPTION_ACCESS_VIOLATION ||
        code == EXCEPTION_ILLEGAL_INSTRUCTION ||
        code == EXCEPTION_INT_DIVIDE_BY_ZERO ||
        code == EXCEPTION_FLT_DIVIDE_BY_ZERO ||
        code == EXCEPTION_PRIV_INSTRUCTION ||
        code == EXCEPTION_IN_PAGE_ERROR) {
        t_inNative = false;
        t_faultCode = code;
        longjmp(t_jmpBuf, 1);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

void initDataDir() {
    wchar_t localApp[MAX_PATH] = {};
    if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, localApp))) {
        g_dataDir = std::wstring(localApp) + L"\\GTA6Trainer";
        CreateDirectoryW(g_dataDir.c_str(), nullptr);
    } else {
        g_dataDir = L".";
    }
}

IMAGE_NT_HEADERS64* ntOf(uint8_t* base) {
    auto dos = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return nullptr;
    auto nt = reinterpret_cast<IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return nullptr;
    return nt;
}

bool isReadable(const void* p, size_t len) {
    MEMORY_BASIC_INFORMATION mbi{};
    const uint8_t* cur = static_cast<const uint8_t*>(p);
    const uint8_t* end = cur + len;
    while (cur < end) {
        if (!VirtualQuery(cur, &mbi, sizeof(mbi))) return false;
        if (mbi.State != MEM_COMMIT) return false;
        if (mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) return false;
        cur = static_cast<const uint8_t*>(mbi.BaseAddress) + mbi.RegionSize;
    }
    return true;
}

bool namesGamePdb(uint8_t* base) {
    constexpr char kPdb[] = "game_scarlett_master.pdb";
    if (!isReadable(base, sizeof(IMAGE_DOS_HEADER))) return false;
    auto nt = ntOf(base);
    if (!nt) return false;
    DWORD imgSize = nt->OptionalHeader.SizeOfImage;
    auto& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_DEBUG];
    if (!dir.VirtualAddress || uint64_t(dir.VirtualAddress) + dir.Size > imgSize) return false;
    if (!isReadable(base + dir.VirtualAddress, dir.Size)) return false;
    auto entry = reinterpret_cast<IMAGE_DEBUG_DIRECTORY*>(base + dir.VirtualAddress);
    DWORD count = dir.Size / sizeof(IMAGE_DEBUG_DIRECTORY);
    for (DWORD i = 0; i < count; ++i, ++entry) {
        DWORD rva = entry->AddressOfRawData;
        DWORD n   = entry->SizeOfData;
        if (entry->Type != IMAGE_DEBUG_TYPE_CODEVIEW || !rva || n <= 24 || uint64_t(rva) + n > imgSize)
            continue;
        if (!isReadable(base + rva, n)) continue;
        if (memcmp(base + rva, "RSDS", 4) != 0) continue;
        const char* path = reinterpret_cast<const char*>(base + rva + 24);
        size_t len = strnlen(path, n - 24);
        if (len >= sizeof(kPdb) - 1 && _stricmp(path + len - (sizeof(kPdb) - 1), kPdb) == 0)
            return true;
    }
    return false;
}

uint8_t* findGameImage() {
    static const wchar_t* const kPrefixes[] = {L"victory-image-", L"darner-image-", L"larp-image-", L"vodka-image-"};
    HMODULE mods[1024];
    DWORD need = 0;
    if (!EnumProcessModules(GetCurrentProcess(), mods, sizeof(mods), &need)) return nullptr;
    DWORD count = std::min<DWORD>(need / sizeof(HMODULE), 1024);
    uint8_t* best = nullptr;
    DWORD bestSize = 0;
    for (DWORD i = 0; i < count; ++i) {
        auto base = reinterpret_cast<uint8_t*>(mods[i]);
        wchar_t name[MAX_PATH] = {};
        if (!GetModuleBaseNameW(GetCurrentProcess(), mods[i], name, MAX_PATH)) continue;
        bool known = namesGamePdb(base);
        for (const wchar_t* p : kPrefixes) {
            if (_wcsnicmp(name, p, wcslen(p)) == 0) known = true;
        }
        if (!known) continue;
        auto nt = ntOf(base);
        if (!nt) continue;
        DWORD size = nt->OptionalHeader.SizeOfImage;
        if (size > bestSize) {
            best = base;
            bestSize = size;
            wcsncpy(g_imageName, name, MAX_PATH - 1);
            g_imageName[MAX_PATH - 1] = L'\0';
        }
    }
    return bestSize >= (64u << 20) ? best : nullptr;
}

IMAGE_SECTION_HEADER* findTextSection(uint8_t* base) {
    auto nt = ntOf(base);
    if (!nt) return nullptr;
    auto sec = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
        if (memcmp(sec[i].Name, ".text", 6) == 0) return &sec[i];
    }
    return nullptr;
}

size_t scanNatives() {
    auto nt = ntOf(g_base);
    auto text = findTextSection(g_base);
    if (!nt || !text) return 0;
    auto& pd = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION];
    if (!pd.VirtualAddress || !pd.Size) return 0;
    auto funcs = reinterpret_cast<RUNTIME_FUNCTION*>(g_base + pd.VirtualAddress);
    size_t count = pd.Size / sizeof(RUNTIME_FUNCTION);
    uint32_t t0 = text->VirtualAddress;
    uint32_t t1 = t0 + text->Misc.VirtualSize;

    std::unordered_map<uint64_t, int> seen;
    seen.reserve(8192);
    g_natives.reserve(8192);

    for (size_t i = 0; i < count; ++i) {
        uint32_t begin = funcs[i].BeginAddress;
        uint32_t end   = funcs[i].EndAddress;
        if (begin < t0 || end > t1 || end - begin < 0x10) continue;
        uint8_t* f = g_base + begin;
        uint32_t len = std::min<uint32_t>(end - begin, 0x50);
        for (uint32_t o = 0; o + 4 <= len; ++o) {
            if (f[o] != 0x83 || f[o + 1] != 0x79 || f[o + 2] != 0x10 || f[o + 3] != 0x00)
                continue;
            uint8_t* tgt = nullptr;
            for (uint32_t k = o + 4; k < o + 16 && k + 6 <= end - begin; ++k) {
                if (f[k] == 0x78) {
                    tgt = f + k + 2 + static_cast<int8_t>(f[k + 1]);
                    break;
                }
                if (f[k] == 0x0F && f[k + 1] == 0x88) {
                    int32_t disp = 0;
                    memcpy(&disp, f + k + 2, 4);
                    tgt = f + k + 6 + disp;
                    break;
                }
            }
            if (!tgt || tgt < g_base + t0 || tgt + 24 > g_base + t1) break;
            for (int k = 0; k < 14; ++k) {
                if ((tgt[k] == 0x48 || tgt[k] == 0x49) && tgt[k + 1] >= 0xB8 && tgt[k + 1] <= 0xBF) {
                    uint64_t id = 0;
                    memcpy(&id, tgt + k + 2, 8);
                    if (++seen[id] == 1) {
                        g_natives[id] = reinterpret_cast<NativeHandler>(f);
                    } else {
                        g_natives.erase(id);
                    }
                    break;
                }
            }
            break;
        }
    }
    return g_natives.size();
}

int64_t callIntRaw(NativeHandler h) {
    uint64_t ret[4] = {};
    NativeContext ctx{nullptr, ret, 0, 1};
    h(&ctx);
    return static_cast<int64_t>(static_cast<int32_t>(ret[0]));
}

bool isElectedThread(int64_t frame, int64_t thread) {
    if (g_chosen >= 0) {
        if (thread == g_chosen) {
            g_chosenSeen = frame;
            return true;
        }
        if (frame - g_chosenSeen < kLostFrames) return false;
        log("Script thread %lld stopped; re-electing", static_cast<long long>(g_chosen));
        g_chosen = -1;
        g_electStart = -1;
    }
    if (g_electStart < 0) {
        g_electStart = frame;
        g_seen.clear();
    }
    auto it = std::find_if(g_seen.begin(), g_seen.end(), [&](const SeenThread& s) { return s.id == thread; });
    if (it == g_seen.end()) {
        g_seen.push_back({thread, 1, frame});
    } else if (it->last != frame) {
        it->frames++;
        it->last = frame;
    }
    if (frame - g_electStart < kElectFrames || g_seen.empty()) return false;
    auto best = std::max_element(g_seen.begin(), g_seen.end(), [](const SeenThread& a, const SeenThread& b) {
        return a.frames != b.frames ? a.frames < b.frames : a.id > b.id;
    });
    g_chosen = best->id;
    g_chosenSeen = frame;
    log("Elected script thread %lld (%lld/%lld frames)",
        static_cast<long long>(g_chosen),
        static_cast<long long>(best->frames),
        static_cast<long long>(frame - g_electStart));
    return g_chosen == thread;
}

void tryHookSdl3() {
    if (g_sdlHooked) return;
    HMODULE sdl = GetModuleHandleW(L"SDL3.dll");
    if (!sdl) return;

    bool any = false;
    if (void* fn = reinterpret_cast<void*>(GetProcAddress(sdl, "SDL_GetGamepadButton"))) {
        void* tramp = nullptr;
        if (MH_CreateHook(fn, reinterpret_cast<void*>(&hkSdlGetGamepadButton), &tramp) == MH_OK) {
            g_origSdlGetBtn = reinterpret_cast<SdlGetBtnFn>(tramp);
            if (MH_EnableHook(fn) == MH_OK) {
                any = true;
                log("Hooked SDL3.dll!SDL_GetGamepadButton");
            } else {
                g_origSdlGetBtn = nullptr;
                MH_RemoveHook(fn);
            }
        }
    }
    if (void* fn = reinterpret_cast<void*>(GetProcAddress(sdl, "SDL_GetKeyboardState"))) {
        void* tramp = nullptr;
        if (MH_CreateHook(fn, reinterpret_cast<void*>(&hkSdlGetKeyboardState), &tramp) == MH_OK) {
            g_origSdlGetKbState = reinterpret_cast<SdlGetKbStateFn>(tramp);
            if (MH_EnableHook(fn) == MH_OK) {
                any = true;
                log("Hooked SDL3.dll!SDL_GetKeyboardState");
            } else {
                g_origSdlGetKbState = nullptr;
                MH_RemoveHook(fn);
            }
        }
    }
    if (void* fn = reinterpret_cast<void*>(GetProcAddress(sdl, "SDL_PollEvent"))) {
        void* tramp = nullptr;
        if (MH_CreateHook(fn, reinterpret_cast<void*>(&hkSdlPollEvent), &tramp) == MH_OK) {
            g_origSdlPollEvent = reinterpret_cast<SdlPollEventFn>(tramp);
            if (MH_EnableHook(fn) == MH_OK) {
                any = true;
                log("Hooked SDL3.dll!SDL_PollEvent");
            } else {
                g_origSdlPollEvent = nullptr;
                MH_RemoveHook(fn);
            }
        }
    }
    if (any) g_sdlHooked = true;
}

void initInputHooks() {
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    if (user32) {
        if (void* fn = reinterpret_cast<void*>(GetProcAddress(user32, "GetAsyncKeyState"))) {
            void* tramp = nullptr;
            if (MH_CreateHook(fn, reinterpret_cast<void*>(&hkGetAsyncKeyState), &tramp) == MH_OK) {
                g_origGetAsyncKeyState = reinterpret_cast<GetAsyncKeyStateFn>(tramp);
                if (MH_EnableHook(fn) == MH_OK) log("Hooked user32!GetAsyncKeyState");
                else g_origGetAsyncKeyState = GetAsyncKeyState;
            }
        }
        if (void* fn = reinterpret_cast<void*>(GetProcAddress(user32, "GetKeyState"))) {
            void* tramp = nullptr;
            if (MH_CreateHook(fn, reinterpret_cast<void*>(&hkGetKeyState), &tramp) == MH_OK) {
                g_origGetKeyState = reinterpret_cast<GetKeyStateFn>(tramp);
                if (MH_EnableHook(fn) == MH_OK) log("Hooked user32!GetKeyState");
                else g_origGetKeyState = GetKeyState;
            }
        }
        if (void* fn = reinterpret_cast<void*>(GetProcAddress(user32, "GetKeyboardState"))) {
            void* tramp = nullptr;
            if (MH_CreateHook(fn, reinterpret_cast<void*>(&hkGetKeyboardState), &tramp) == MH_OK) {
                g_origGetKeyboardState = reinterpret_cast<GetKeyboardStateFn>(tramp);
                if (MH_EnableHook(fn) == MH_OK) log("Hooked user32!GetKeyboardState");
                else { g_origGetKeyboardState = nullptr; MH_RemoveHook(fn); }
            }
        }
        if (void* fn = reinterpret_cast<void*>(GetProcAddress(user32, "PeekMessageW"))) {
            void* tramp = nullptr;
            if (MH_CreateHook(fn, reinterpret_cast<void*>(&hkPeekMessageW), &tramp) == MH_OK) {
                g_origPeekMessageW = reinterpret_cast<PeekMessageWFn>(tramp);
                if (MH_EnableHook(fn) == MH_OK) log("Hooked user32!PeekMessageW");
                else { g_origPeekMessageW = nullptr; MH_RemoveHook(fn); }
            }
        }
        if (void* fn = reinterpret_cast<void*>(GetProcAddress(user32, "PeekMessageA"))) {
            void* tramp = nullptr;
            if (MH_CreateHook(fn, reinterpret_cast<void*>(&hkPeekMessageA), &tramp) == MH_OK) {
                g_origPeekMessageA = reinterpret_cast<PeekMessageAFn>(tramp);
                if (MH_EnableHook(fn) == MH_OK) log("Hooked user32!PeekMessageA");
                else { g_origPeekMessageA = nullptr; MH_RemoveHook(fn); }
            }
        }
    }

    HMODULE xmod = GetModuleHandleW(L"xinput1_4.dll");
    if (!xmod) xmod = LoadLibraryW(L"xinput1_4.dll");
    if (!xmod) xmod = LoadLibraryW(L"xinput9_1_0.dll");
    if (xmod) {
        if (void* fn = reinterpret_cast<void*>(GetProcAddress(xmod, "XInputGetState"))) {
            void* tramp = nullptr;
            if (MH_CreateHook(fn, reinterpret_cast<void*>(&hkXInputGetState), &tramp) == MH_OK) {
                g_origXInputGetState = reinterpret_cast<XInputGetStateFn>(tramp);
                if (MH_EnableHook(fn) == MH_OK) log("Hooked XInputGetState");
                else g_origXInputGetState = reinterpret_cast<XInputGetStateFn>(fn);
            } else {
                g_origXInputGetState = reinterpret_cast<XInputGetStateFn>(fn);
            }
        }
        // Ordinal 100 = XInputGetStateEx in xinput1_4.dll
        if (void* fn = reinterpret_cast<void*>(GetProcAddress(xmod, MAKEINTRESOURCEA(100)))) {
            void* tramp = nullptr;
            if (MH_CreateHook(fn, reinterpret_cast<void*>(&hkXInputGetStateEx), &tramp) == MH_OK) {
                g_origXInputGetStateEx = reinterpret_cast<XInputGetStateFn>(tramp);
                if (MH_EnableHook(fn) == MH_OK) log("Hooked XInputGetStateEx");
                else { g_origXInputGetStateEx = nullptr; MH_RemoveHook(fn); }
            }
        }
    }
    tryHookSdl3();
}

void pollInput() {
    tryHookSdl3();
    memcpy(g_keyPrev, g_keyCur, sizeof(g_keyCur));
    for (int vk = 1; vk < 256; ++vk) {
        g_keyCur[vk] = (g_origGetAsyncKeyState(vk) & 0x8000) != 0;
    }
    g_padPrev = g_padCur;
    g_padCur = 0;
    if (g_origXInputGetState) {
        for (DWORD i = 0; i < 4; ++i) {
            XINPUT_STATE st{};
            if (g_origXInputGetState(i, &st) == ERROR_SUCCESS) {
                g_padCur |= st.Gamepad.wButtons;
            }
        }
    }
    if (g_sdlHooked && (GetTickCount64() - g_sdlPadAt.load(std::memory_order_relaxed)) < 2000) {
        uint32_t b = g_sdlPadBits.load(std::memory_order_relaxed);
        if (b & (1u << 0))  g_padCur |= XINPUT_GAMEPAD_A;
        if (b & (1u << 1))  g_padCur |= XINPUT_GAMEPAD_B;
        if (b & (1u << 10)) g_padCur |= XINPUT_GAMEPAD_RIGHT_SHOULDER;
        if (b & (1u << 11)) g_padCur |= XINPUT_GAMEPAD_DPAD_UP;
        if (b & (1u << 12)) g_padCur |= XINPUT_GAMEPAD_DPAD_DOWN;
        if (b & (1u << 13)) g_padCur |= XINPUT_GAMEPAD_DPAD_LEFT;
        if (b & (1u << 14)) g_padCur |= XINPUT_GAMEPAD_DPAD_RIGHT;
    }
}

void hookPlayerPedId(NativeContext* ctx) {
    g_origPlayerPedId(ctx);
    if (!g_running.load(std::memory_order_relaxed)) return;
    if (g_ticking.exchange(true, std::memory_order_acquire)) return;

    int64_t frame = callIntRaw(g_frameCount);
    if (frame != g_lastFrame) {
        int64_t thread = callIntRaw(g_thisThread);
        if (thread > 0 && isElectedThread(frame, thread)) {
            g_lastFrame = frame;
            pollInput();
            trainer::onTick();
        }
    }

    g_ticking.store(false, std::memory_order_release);
}

DWORD WINAPI initThread(LPVOID) {
    log("Waiting for GTA VI game image...");
    while (g_running.load()) {
        g_base = findGameImage();
        if (g_base) break;
        Sleep(250);
    }
    if (!g_base || !g_running.load()) return 0;

    auto nt = ntOf(g_base);
    g_build = nt ? nt->FileHeader.TimeDateStamp : 0;
    log("Found game image %ls at %p (TimeDateStamp=%u)", g_imageName, g_base, g_build);

    size_t n = scanNatives();
    log("Scanned %zu native handlers", n);
    cash::init(g_base);
    spawn::init(g_base);
    progress::init(g_base);

    auto itPed   = g_natives.find(kPlayerPedId);
    auto itFrame = g_natives.find(kGetFrameCount);
    auto itThr   = g_natives.find(kThisThread);
    if (itPed == g_natives.end() || itFrame == g_natives.end() || itThr == g_natives.end()) {
        log("ERROR: Required core natives not found (PLAYER_PED_ID/GET_FRAME_COUNT/GET_ID_OF_THIS_THREAD)");
        return 1;
    }

    g_frameCount = itFrame->second;
    g_thisThread = itThr->second;

    g_vehHandle = AddVectoredExceptionHandler(1, nativeVehHandler);

    if (MH_Initialize() != MH_OK) {
        log("ERROR: MH_Initialize failed");
        return 1;
    }
    initInputHooks();
    if (MH_CreateHook(reinterpret_cast<LPVOID>(itPed->second),
                      reinterpret_cast<LPVOID>(&hookPlayerPedId),
                      reinterpret_cast<LPVOID*>(&g_origPlayerPedId)) != MH_OK) {
        log("ERROR: MH_CreateHook failed");
        return 1;
    }
    if (MH_EnableHook(reinterpret_cast<LPVOID>(itPed->second)) != MH_OK) {
        log("ERROR: MH_EnableHook failed");
        return 1;
    }

    log("Hook installed on PLAYER_PED_ID (%p)", reinterpret_cast<void*>(itPed->second));
    overlay::start();
    trainer::init();
    return 0;
}

}  // namespace

void log(const char* fmt, ...) {
    std::lock_guard<std::mutex> lock(g_logMutex);
    if (!g_logFile) return;
    SYSTEMTIME st;
    GetLocalTime(&st);
    fprintf(g_logFile, "[%02d:%02d:%02d.%03d] ", st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);
    va_list ap;
    va_start(ap, fmt);
    vfprintf(g_logFile, fmt, ap);
    va_end(ap);
    fputc('\n', g_logFile);
    fflush(g_logFile);
}

const std::wstring& dataDir() { return g_dataDir; }
uint8_t* gameBase() { return g_base; }
uint32_t gameBuild() { return g_build; }
size_t   nativeCount() { return g_natives.size(); }

std::string layerName() {
    wchar_t exe[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    const wchar_t* base = wcsrchr(exe, L'\\');
    base = base ? base + 1 : exe;
    const char* layer = "Unknown";
    if (_wcsnicmp(base, L"vodka", 5) == 0) layer = "VODKA";
    else if (_wcsnicmp(base, L"larp", 4) == 0 || _wcsnicmp(g_imageName, L"larp-image-", 11) == 0) layer = "larp";
    else if (_wcsnicmp(g_imageName, L"darner-image-", 13) == 0) layer = "darner";
    else if (_wcsnicmp(g_imageName, L"victory-image-", 14) == 0) layer = "VIctory";
    char buf[128];
    char exeUtf8[64] = {};
    WideCharToMultiByte(CP_UTF8, 0, base, -1, exeUtf8, sizeof(exeUtf8), nullptr, nullptr);
    snprintf(buf, sizeof(buf), "%s (%s)", layer, exeUtf8);
    return buf;
}

void nativeInit(uint64_t id) {
    g_id = id;
    g_argc = 0;
}

void nativePush64(uint64_t cell) {
    if (g_argc < 32) g_args[g_argc++] = cell;
}

bool nativeExists(uint64_t id) {
    return g_natives.find(id) != g_natives.end();
}

uint64_t* nativeCall() {
    memset(g_ret, 0, sizeof(g_ret));
    auto it = g_natives.find(g_id);
    if (it == g_natives.end()) {
        std::lock_guard<std::mutex> lock(g_faultMutex);
        if (g_warned.insert(g_id).second) {
            log("Native 0x%016llX not found in this build", static_cast<unsigned long long>(g_id));
        }
        return g_ret;
    }

    {
        std::lock_guard<std::mutex> lock(g_faultMutex);
        if (g_faultRun[g_id] >= kFaultCutoff) return g_ret;
    }

    NativeHandler fn = (g_id == kPlayerPedId && g_origPlayerPedId) ? g_origPlayerPedId : it->second;
    NativeContext ctx{g_args, g_ret, g_argc, 4};

    DWORD fault = 0;
    if (setjmp(t_jmpBuf) == 0) {
        t_inNative = true;
        fn(&ctx);
        t_inNative = false;
    } else {
        fault = t_faultCode;
        memset(g_ret, 0, sizeof(g_ret));
    }

    if (fault != 0) {
        std::lock_guard<std::mutex> lock(g_faultMutex);
        int& run = g_faultRun[g_id];
        run++;
        if (g_warned.insert(g_id).second) {
            log("Native 0x%016llX faulted (0x%08lX)", static_cast<unsigned long long>(g_id), fault);
        }
        if (run == kFaultCutoff) {
            log("Native 0x%016llX disabled after %d consecutive faults", static_cast<unsigned long long>(g_id), kFaultCutoff);
        }
    } else {
        std::lock_guard<std::mutex> lock(g_faultMutex);
        auto fit = g_faultRun.find(g_id);
        if (fit != g_faultRun.end()) fit->second = 0;
    }
    return g_ret;
}

bool keyDown(int vk) { return vk > 0 && vk < 256 && g_keyCur[vk]; }
bool keyPressed(int vk) { return vk > 0 && vk < 256 && g_keyCur[vk] && !g_keyPrev[vk]; }
bool padDown(WORD mask) { return (g_padCur & mask) == mask; }
bool padPressed(WORD mask) { return (g_padCur & mask) == mask && (g_padPrev & mask) != mask; }
void setInputBlocked(bool blocked) {
    bool prev = g_inputBlocked.exchange(blocked, std::memory_order_relaxed);
    ULONGLONG now = GetTickCount64();
    if (blocked) {
        g_inputBlockAt.store(now, std::memory_order_relaxed);
    } else if (prev) {
        // Keep blocking for 220ms after closing the menu so the close key (Esc/Backspace/B/F5)
        // never leaks into the game while still physically held down.
        g_unblockGraceUntil.store(now + 220, std::memory_order_relaxed);
    }
}

void start(HMODULE) {
    initDataDir();
    std::wstring logPath = g_dataDir + L"\\GTA6Trainer.log";
    g_logFile = _wfopen(logPath.c_str(), L"w");
    log("GTA6Trainer v1.0.0 starting (XSEmuLauncher plugin)");
    g_running.store(true);
    HANDLE t = CreateThread(nullptr, 0, initThread, nullptr, 0, nullptr);
    if (t) CloseHandle(t);
}

void shutdown() {
    g_running.store(false);
    overlay::stop();
    MH_DisableHook(MH_ALL_HOOKS);
    MH_Uninitialize();
    if (g_vehHandle) {
        RemoveVectoredExceptionHandler(g_vehHandle);
        g_vehHandle = nullptr;
    }
    std::lock_guard<std::mutex> lock(g_logMutex);
    if (g_logFile) {
        fclose(g_logFile);
        g_logFile = nullptr;
    }
}

}  // namespace core
