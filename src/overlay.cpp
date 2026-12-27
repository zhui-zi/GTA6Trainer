#include "overlay.h"
#include "core.h"

#include <windows.h>
#include <d2d1.h>
#include <dwrite.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace overlay {

namespace {

enum class Kind { FillRect, StrokeRect, Text };

struct DrawCmd {
    Kind         kind;
    float        x, y, w, h;
    float        param;   // corner radius or font size
    float        thick;   // border thickness
    uint32_t     rgba;
    int          align;
    bool         bold;
    std::wstring text;

    bool operator==(const DrawCmd& o) const {
        return kind == o.kind && x == o.x && y == o.y && w == o.w && h == o.h &&
               param == o.param && thick == o.thick && rgba == o.rgba &&
               align == o.align && bold == o.bold && text == o.text;
    }
};

struct ToastItem {
    std::wstring text;
    ULONGLONG    until;
};

constexpr ULONGLONG kToastDurationMs = 3200;
constexpr wchar_t   kWndClass[]      = L"GTA6TrainerOverlayWnd";

std::mutex           g_cmdMutex;
std::vector<DrawCmd> g_building;
std::vector<DrawCmd> g_published;
bool                 g_dirty = false;

std::mutex             g_toastMutex;
std::vector<ToastItem> g_toasts;
uint64_t               g_toastSeq = 0;
int                    g_vehicleSpeed = -1;

std::atomic<bool> g_running{false};
std::atomic<bool> g_menuVisible{false};
HANDLE            g_thread = nullptr;
HANDLE            g_wake   = nullptr;

std::wstring toWide(const std::string& utf8) {
    if (utf8.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), static_cast<int>(utf8.size()), nullptr, 0);
    if (n <= 0) return {};
    std::wstring out(static_cast<size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), static_cast<int>(utf8.size()), out.data(), n);
    return out;
}

D2D1_COLOR_F toColor(uint32_t rgba) {
    return D2D1::ColorF(
        ((rgba >> 24) & 0xFF) / 255.0f,
        ((rgba >> 16) & 0xFF) / 255.0f,
        ((rgba >> 8)  & 0xFF) / 255.0f,
        ( rgba        & 0xFF) / 255.0f);
}

HWND findGameWindow() {
    struct Best { HWND hwnd; long area; } best{nullptr, 0};
    EnumWindows([](HWND h, LPARAM lp) -> BOOL {
        DWORD pid = 0;
        GetWindowThreadProcessId(h, &pid);
        if (pid != GetCurrentProcessId() || !IsWindowVisible(h)) return TRUE;
        wchar_t cls[64] = {};
        GetClassNameW(h, cls, 64);
        if (wcscmp(cls, kWndClass) == 0 || wcscmp(cls, L"ConsoleWindowClass") == 0) return TRUE;
        RECT r{};
        if (!GetClientRect(h, &r)) return TRUE;
        long area = (r.right - r.left) * (r.bottom - r.top);
        auto* b = reinterpret_cast<Best*>(lp);
        if (area > b->area) *b = {h, area};
        return TRUE;
    }, reinterpret_cast<LPARAM>(&best));
    return best.hwnd;
}

LRESULT CALLBACK wndProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_NCHITTEST) return HTTRANSPARENT;
    return DefWindowProcW(h, msg, wp, lp);
}

struct FormatKey {
    int  sizeTenths;
    int  align;
    bool bold;
    bool operator==(const FormatKey& o) const {
        return sizeTenths == o.sizeTenths && align == o.align && bold == o.bold;
    }
};

struct FormatKeyHash {
    size_t operator()(const FormatKey& k) const {
        return (static_cast<size_t>(k.sizeTenths) << 4) ^ (static_cast<size_t>(k.align) << 1) ^ (k.bold ? 1 : 0);
    }
};

struct LayeredSurface {
    HWND    hwnd    = nullptr;
    HDC     memDC   = nullptr;
    HGDIOBJ origBmp = nullptr;
    HBITMAP dib     = nullptr;
    void*   pixels  = nullptr;
    int     dibW    = 0;
    int     dibH    = 0;
    bool    shown   = false;

    void create(HINSTANCE inst, const wchar_t* title) {
        hwnd = CreateWindowExW(
            WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
            kWndClass, title, WS_POPUP,
            0, 0, 1, 1, nullptr, nullptr, inst, nullptr);
        memDC = CreateCompatibleDC(nullptr);
    }

    void hide() {
        if (shown && hwnd) {
            ShowWindow(hwnd, SW_HIDE);
            shown = false;
        }
    }

    bool ensureDib(int w, int h) {
        if (w <= 0 || h <= 0 || !memDC) return false;
        if (dib && w <= dibW && h <= dibH) return true;
        int allocW = std::max(w, (w + 63) & ~63);
        int allocH = std::max(h, (h + 63) & ~63);
        if (dib) {
            if (origBmp) SelectObject(memDC, origBmp);
            DeleteObject(dib);
            dib = nullptr;
            pixels = nullptr;
        }
        BITMAPINFO bi{};
        bi.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth       = allocW;
        bi.bmiHeader.biHeight      = -allocH;
        bi.bmiHeader.biPlanes      = 1;
        bi.bmiHeader.biBitCount    = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        dib = CreateDIBSection(memDC, &bi, DIB_RGB_COLORS, &pixels, nullptr, 0);
        if (!dib) return false;
        HGDIOBJ prev = SelectObject(memDC, dib);
        if (!origBmp) origBmp = prev;
        dibW = allocW;
        dibH = allocH;
        return true;
    }

    void destroy() {
        if (dib) {
            if (origBmp && memDC) SelectObject(memDC, origBmp);
            DeleteObject(dib);
            dib = nullptr;
            pixels = nullptr;
        }
        if (memDC) {
            DeleteDC(memDC);
            memDC = nullptr;
        }
        if (hwnd) {
            DestroyWindow(hwnd);
            hwnd = nullptr;
        }
        shown = false;
    }
};

DWORD WINAPI overlayThread(LPVOID) {
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    WNDCLASSEXW wc{};
    wc.cbSize        = sizeof(wc);
    wc.lpfnWndProc   = wndProc;
    wc.hInstance     = GetModuleHandleW(nullptr);
    wc.lpszClassName = kWndClass;
    RegisterClassExW(&wc);

    // Keep menu and toasts in separate small layered windows so a toast in the
    // top-right never expands the menu surface across a 4K display and stalls DWM/FSR FG.
    LayeredSurface menuSurf;
    LayeredSurface toastSurf;
    menuSurf.create(wc.hInstance, L"GTA6TrainerMenu");
    toastSurf.create(wc.hInstance, L"GTA6TrainerToast");
    const auto hideAll = [&] {
        g_menuVisible = false;
        menuSurf.hide();
        toastSurf.hide();
    };

    ID2D1Factory*         d2dFactory = nullptr;
    ID2D1DCRenderTarget*  rt         = nullptr;
    ID2D1SolidColorBrush* brush      = nullptr;
    IDWriteFactory*       dwFactory  = nullptr;

    D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &d2dFactory);
    DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), reinterpret_cast<IUnknown**>(&dwFactory));

    auto createRenderTarget = [&]() {
        if (brush) { brush->Release(); brush = nullptr; }
        if (rt) { rt->Release(); rt = nullptr; }
        if (!d2dFactory) return;
        D2D1_RENDER_TARGET_PROPERTIES props = D2D1::RenderTargetProperties(
            D2D1_RENDER_TARGET_TYPE_SOFTWARE,
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED),
            96.0f, 96.0f, D2D1_RENDER_TARGET_USAGE_NONE, D2D1_FEATURE_LEVEL_DEFAULT);
        if (SUCCEEDED(d2dFactory->CreateDCRenderTarget(&props, &rt)) && rt) {
            rt->CreateSolidColorBrush(D2D1::ColorF(1, 1, 1, 1), &brush);
            rt->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
        }
    };
    createRenderTarget();

    std::unordered_map<FormatKey, IDWriteTextFormat*, FormatKeyHash> formats;
    auto getFormat = [&](float sizePx, int align, bool bold) -> IDWriteTextFormat* {
        if (!dwFactory) return nullptr;
        FormatKey key{static_cast<int>(std::round(sizePx * 10.0f)), align, bold};
        auto it = formats.find(key);
        if (it != formats.end()) return it->second;
        IDWriteTextFormat* fmt = nullptr;
        if (SUCCEEDED(dwFactory->CreateTextFormat(
                L"Microsoft YaHei UI", nullptr,
                bold ? DWRITE_FONT_WEIGHT_BOLD : DWRITE_FONT_WEIGHT_SEMI_LIGHT,
                DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
                sizePx, L"zh-CN", &fmt)) && fmt) {
            fmt->SetTextAlignment(
                align == ALIGN_CENTER ? DWRITE_TEXT_ALIGNMENT_CENTER :
                align == ALIGN_RIGHT  ? DWRITE_TEXT_ALIGNMENT_TRAILING :
                                        DWRITE_TEXT_ALIGNMENT_LEADING);
            fmt->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            fmt->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
        }
        formats[key] = fmt;
        return fmt;
    };

    auto renderSurface = [&](LayeredSurface& surf, const std::vector<DrawCmd>& cmds,
                             POINT origin, int gw, int gh) {
        if (cmds.empty() || !surf.hwnd) {
            surf.hide();
            return;
        }

        float minX = static_cast<float>(gw), minY = static_cast<float>(gh);
        float maxX = 0.0f, maxY = 0.0f;
        for (const auto& c : cmds) {
            minX = std::min(minX, c.x - 4.0f);
            minY = std::min(minY, c.y - 4.0f);
            maxX = std::max(maxX, c.x + c.w + 4.0f);
            maxY = std::max(maxY, c.y + c.h + 4.0f);
        }
        int bx = std::max(0, static_cast<int>(std::floor(minX)));
        int by = std::max(0, static_cast<int>(std::floor(minY)));
        int bw = std::min(gw - bx, static_cast<int>(std::ceil(maxX)) - bx);
        int bh = std::min(gh - by, static_cast<int>(std::ceil(maxY)) - by);
        if (bw <= 0 || bh <= 0) {
            surf.hide();
            return;
        }

        if (!dwFactory || !surf.ensureDib(bw, bh)) return surf.hide();
        memset(surf.pixels, 0, static_cast<size_t>(surf.dibW) * static_cast<size_t>(bh) * 4);

        if (!rt || !brush) createRenderTarget();
        bool drawn = false;
        if (rt && brush) {
            RECT bindRc{0, 0, bw, bh};
            if (SUCCEEDED(rt->BindDC(surf.memDC, &bindRc))) {
                rt->BeginDraw();
                rt->SetTransform(D2D1::Matrix3x2F::Translation(-static_cast<float>(bx), -static_cast<float>(by)));
                for (const auto& c : cmds) {
                    brush->SetColor(toColor(c.rgba));
                    D2D1_RECT_F r = D2D1::RectF(c.x, c.y, c.x + c.w, c.y + c.h);
                    if (c.kind == Kind::FillRect) {
                        if (c.param > 0.0f) {
                            rt->FillRoundedRectangle(D2D1::RoundedRect(r, c.param, c.param), brush);
                        } else {
                            rt->FillRectangle(r, brush);
                        }
                    } else if (c.kind == Kind::StrokeRect) {
                        if (c.param > 0.0f) {
                            rt->DrawRoundedRectangle(D2D1::RoundedRect(r, c.param, c.param), brush, c.thick);
                        } else {
                            rt->DrawRectangle(r, brush, c.thick);
                        }
                    } else if (c.kind == Kind::Text && !c.text.empty()) {
                        if (auto* fmt = getFormat(c.param, c.align, c.bold)) {
                            rt->DrawTextW(c.text.c_str(), static_cast<UINT32>(c.text.size()), fmt, r, brush);
                        }
                    }
                }
                const HRESULT result = rt->EndDraw();
                drawn = SUCCEEDED(result);
                if (result == D2DERR_RECREATE_TARGET) createRenderTarget();
            }
        }
        if (!drawn) return surf.hide();

        POINT ptDst{origin.x + bx, origin.y + by};
        SIZE  szWnd{bw, bh};
        POINT ptSrc{0, 0};
        BLENDFUNCTION bf{};
        bf.BlendOp             = AC_SRC_OVER;
        bf.SourceConstantAlpha = 255;
        bf.AlphaFormat         = AC_SRC_ALPHA;
        if (!UpdateLayeredWindow(surf.hwnd, nullptr, &ptDst, &szWnd, surf.memDC, &ptSrc, 0, &bf, ULW_ALPHA))
            return surf.hide();

        if (!surf.shown) {
            surf.shown = SetWindowPos(surf.hwnd, HWND_TOPMOST, ptDst.x, ptDst.y, bw, bh,
                                      SWP_NOACTIVATE | SWP_SHOWWINDOW | SWP_NOSIZE | SWP_NOMOVE) != FALSE;
        }
    };

    core::log("Overlay thread started (D2D=%s, split-surface)", rt ? "yes" : "no");

    HWND      cachedGameHwnd = nullptr;
    POINT     lastOrigin{-1, -1};
    int       lastGw = 0, lastGh = 0;
    uint64_t  renderedToastSeq = 0;
    size_t    renderedToastCount = 0;
    DWORD     nextWaitMs = INFINITE;

    while (g_running.load()) {
        MsgWaitForMultipleObjects(1, &g_wake, FALSE, nextWaitMs, QS_ALLINPUT);
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (!g_running.load()) break;

        std::vector<DrawCmd> menuCmds;
        bool menuDirty = false;
        {
            std::lock_guard<std::mutex> lock(g_cmdMutex);
            menuCmds  = g_published;
            menuDirty = g_dirty;
            g_dirty   = false;
        }

        ULONGLONG now = GetTickCount64();
        std::vector<ToastItem> activeToasts;
        uint64_t curToastSeq = 0;
        int vehicleSpeed = -1;
        ULONGLONG nextExpiry = 0;
        {
            std::lock_guard<std::mutex> lock(g_toastMutex);
            size_t before = g_toasts.size();
            g_toasts.erase(std::remove_if(g_toasts.begin(), g_toasts.end(),
                                          [now](const ToastItem& t) { return now >= t.until; }),
                           g_toasts.end());
            if (g_toasts.size() != before) ++g_toastSeq;
            activeToasts = g_toasts;
            vehicleSpeed = g_vehicleSpeed;
            curToastSeq  = g_toastSeq;
            for (const auto& t : activeToasts) {
                if (t.until > now && (nextExpiry == 0 || t.until < nextExpiry)) {
                    nextExpiry = t.until;
                }
            }
        }

        if (nextExpiry > now) {
            ULONGLONG diff = (nextExpiry - now) + 15;
            nextWaitMs = static_cast<DWORD>(std::min<ULONGLONG>(diff, 5000));
        } else {
            // Sleep completely until menu/toast state changes (zero idle polling)
            nextWaitMs = INFINITE;
        }

        const bool hudEmpty = activeToasts.empty() && vehicleSpeed < 0;
        if (menuCmds.empty() && hudEmpty) {
            hideAll();
            renderedToastSeq   = curToastSeq;
            renderedToastCount = 0;
            continue;
        }

        if (!cachedGameHwnd || !IsWindow(cachedGameHwnd) || !IsWindowVisible(cachedGameHwnd)) {
            cachedGameHwnd = findGameWindow();
        }
        if (!cachedGameHwnd) {
            hideAll();
            nextWaitMs = 500;
            continue;
        }

        // Static menus and HUD elements receive no redraw events on focus changes.
        nextWaitMs = std::min<DWORD>(nextWaitMs, 250);
        if (IsIconic(cachedGameHwnd) || GetForegroundWindow() != cachedGameHwnd) {
            hideAll();
            continue;
        }

        RECT rc{};
        if (!GetClientRect(cachedGameHwnd, &rc) || rc.right <= 0 || rc.bottom <= 0) {
            hideAll();
            nextWaitMs = 500;
            continue;
        }
        POINT origin{0, 0};
        ClientToScreen(cachedGameHwnd, &origin);
        int gw = rc.right - rc.left;
        int gh = rc.bottom - rc.top;
        bool geomChanged = (origin.x != lastOrigin.x || origin.y != lastOrigin.y || gw != lastGw || gh != lastGh);
        lastOrigin = origin;
        lastGw = gw;
        lastGh = gh;

        if (menuCmds.empty()) {
            menuSurf.hide();
        } else if (menuDirty || geomChanged || !menuSurf.shown) {
            renderSurface(menuSurf, menuCmds, origin, gw, gh);
        }
        g_menuVisible = menuSurf.shown;

        bool toastDirty = (curToastSeq != renderedToastSeq || activeToasts.size() != renderedToastCount);
        if (hudEmpty) {
            toastSurf.hide();
            renderedToastSeq   = curToastSeq;
            renderedToastCount = 0;
        } else if (toastDirty || geomChanged || !toastSurf.shown) {
            std::vector<DrawCmd> toastCmds;
            toastCmds.reserve(activeToasts.size() * 3 + 2);
            float ty = 24.0f;
            float tw = 340.0f;
            float th = 34.0f;
            float tx = static_cast<float>(gw) - tw - 24.0f;
            if (vehicleSpeed >= 0) {
                constexpr float width = 116.0f;
                const float x = tx + tw - width;
                toastCmds.push_back({Kind::FillRect, x, ty, width, th, 6.0f, 0.0f, 0x121420E1u, 0, false, L""});
                toastCmds.push_back({Kind::Text, x, ty, width, th, 17.0f, 0.0f, 0x00E5FFFFu, ALIGN_CENTER, true,
                                     std::to_wstring(vehicleSpeed) + L" km/h"});
                ty += th + 8.0f;
            }
            for (const auto& t : activeToasts) {
                toastCmds.push_back({Kind::FillRect, tx, ty, tw, th, 6.0f, 0.0f, 0x121420E1u, 0, false, L""});
                toastCmds.push_back({Kind::FillRect, tx, ty + 4.0f, 4.0f, th - 8.0f, 2.0f, 0.0f, 0x00E5FFFFu, 0, false, L""});
                toastCmds.push_back({Kind::Text, tx + 14.0f, ty, tw - 24.0f, th, 14.0f, 0.0f, 0xF0F4FFFFu, ALIGN_LEFT, false, t.text});
                ty += th + 8.0f;
            }
            renderSurface(toastSurf, toastCmds, origin, gw, gh);
            renderedToastSeq   = curToastSeq;
            renderedToastCount = activeToasts.size();
        }
    }

    for (auto& kv : formats) {
        if (kv.second) kv.second->Release();
    }
    if (brush) brush->Release();
    if (rt) rt->Release();
    if (dwFactory) dwFactory->Release();
    if (d2dFactory) d2dFactory->Release();
    menuSurf.destroy();
    toastSurf.destroy();
    UnregisterClassW(kWndClass, wc.hInstance);
    CoUninitialize();
    return 0;
}

}  // namespace

bool start() {
    if (g_running.exchange(true)) return true;
    g_wake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (g_wake) g_thread = CreateThread(nullptr, 0, overlayThread, nullptr, 0, nullptr);
    if (g_thread) return true;
    stop();
    return false;
}

void stop() {
    if (!g_running.exchange(false)) return;
    g_menuVisible = false;
    if (g_wake) SetEvent(g_wake);
    if (g_thread) {
        WaitForSingleObject(g_thread, 1500);
        CloseHandle(g_thread);
        g_thread = nullptr;
    }
    if (g_wake) {
        CloseHandle(g_wake);
        g_wake = nullptr;
    }
}

bool menuVisible() { return g_menuVisible.load(); }

void beginFrame() {
    g_building.clear();
}

void drawRect(float x, float y, float w, float h, uint32_t rgba, float radius) {
    g_building.push_back({Kind::FillRect, x, y, w, h, radius, 0.0f, rgba, 0, false, L""});
}

void drawBorder(float x, float y, float w, float h, uint32_t rgba, float thickness, float radius) {
    g_building.push_back({Kind::StrokeRect, x, y, w, h, radius, thickness, rgba, 0, false, L""});
}

void drawText(const std::string& utf8, float x, float y, float w, float h, float sizePx, uint32_t rgba,
              Align align, bool bold) {
    g_building.push_back({Kind::Text, x, y, w, h, sizePx, 0.0f, rgba, align, bold, toWide(utf8)});
}

void endFrame() {
    bool changed = false;
    {
        std::lock_guard<std::mutex> lock(g_cmdMutex);
        if (g_building != g_published) {
            g_published = g_building;
            g_dirty = true;
            changed = true;
        }
    }
    if (changed && g_wake) SetEvent(g_wake);
}

void setVehicleSpeed(int kph) {
    {
        std::lock_guard<std::mutex> lock(g_toastMutex);
        if (g_vehicleSpeed == kph) return;
        g_vehicleSpeed = kph;
        ++g_toastSeq;
    }
    if (g_wake) SetEvent(g_wake);
}

void toast(const std::string& utf8) {
    {
        std::lock_guard<std::mutex> lock(g_toastMutex);
        g_toasts.push_back({toWide(utf8), GetTickCount64() + kToastDurationMs});
        if (g_toasts.size() > 5) g_toasts.erase(g_toasts.begin());
        ++g_toastSeq;
    }
    if (g_wake) SetEvent(g_wake);
}

}  // namespace overlay
