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

constexpr ULONGLONG kToastDurationMs = 3600;
constexpr ULONGLONG kToastFadeMs     = 350;
constexpr wchar_t   kWndClass[]      = L"GTA6TrainerOverlayWnd";

std::mutex           g_cmdMutex;
std::vector<DrawCmd> g_building;
std::vector<DrawCmd> g_published;
bool                 g_dirty = false;

std::mutex             g_toastMutex;
std::vector<ToastItem> g_toasts;

std::atomic<bool> g_running{false};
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

DWORD WINAPI overlayThread(LPVOID) {
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    WNDCLASSEXW wc{};
    wc.cbSize        = sizeof(wc);
    wc.lpfnWndProc   = wndProc;
    wc.hInstance     = GetModuleHandleW(nullptr);
    wc.lpszClassName = kWndClass;
    RegisterClassExW(&wc);

    HWND hwnd = CreateWindowExW(
        WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
        kWndClass, L"GTA6TrainerOverlay", WS_POPUP,
        0, 0, 1, 1, nullptr, nullptr, wc.hInstance, nullptr);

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

    HDC     memDC   = CreateCompatibleDC(nullptr);
    HGDIOBJ origBmp = nullptr;
    HBITMAP dib     = nullptr;
    void*   pixels  = nullptr;
    int     dibW    = 0;
    int     dibH    = 0;
    bool    shown   = false;

    auto ensureDib = [&](int w, int h) -> bool {
        if (w <= 0 || h <= 0) return false;
        if (dib && dibW == w && dibH == h) return true;
        if (dib) {
            if (origBmp) SelectObject(memDC, origBmp);
            DeleteObject(dib);
            dib = nullptr;
        }
        BITMAPINFO bi{};
        bi.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth       = w;
        bi.bmiHeader.biHeight      = -h;
        bi.bmiHeader.biPlanes      = 1;
        bi.bmiHeader.biBitCount    = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        dib = CreateDIBSection(memDC, &bi, DIB_RGB_COLORS, &pixels, nullptr, 0);
        if (!dib) return false;
        HGDIOBJ prev = SelectObject(memDC, dib);
        if (!origBmp) origBmp = prev;
        dibW = w;
        dibH = h;
        return true;
    };

    core::log("Overlay thread started (D2D=%s)", rt ? "yes" : "no");

    while (g_running.load()) {
        WaitForSingleObject(g_wake, 33);
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (!g_running.load()) break;

        std::vector<DrawCmd> cmds;
        bool needDraw = false;
        {
            std::lock_guard<std::mutex> lock(g_cmdMutex);
            cmds = g_published;
            needDraw = g_dirty;
            g_dirty = false;
        }

        // Gather active toasts
        ULONGLONG now = GetTickCount64();
        std::vector<ToastItem> activeToasts;
        {
            std::lock_guard<std::mutex> lock(g_toastMutex);
            g_toasts.erase(std::remove_if(g_toasts.begin(), g_toasts.end(),
                                          [now](const ToastItem& t) { return now >= t.until; }),
                           g_toasts.end());
            activeToasts = g_toasts;
        }
        if (!activeToasts.empty()) needDraw = true;

        HWND gameHwnd = findGameWindow();
        if (!gameHwnd || (cmds.empty() && activeToasts.empty())) {
            if (shown) {
                ShowWindow(hwnd, SW_HIDE);
                shown = false;
            }
            continue;
        }

        RECT rc{};
        if (!GetClientRect(gameHwnd, &rc) || rc.right <= 0 || rc.bottom <= 0) continue;
        POINT origin{0, 0};
        ClientToScreen(gameHwnd, &origin);
        int gw = rc.right - rc.left;
        int gh = rc.bottom - rc.top;

        // Append toast draw commands in top-right corner
        if (!activeToasts.empty()) {
            float ty = 24.0f;
            float tw = 340.0f;
            float th = 34.0f;
            float tx = static_cast<float>(gw) - tw - 24.0f;
            for (const auto& t : activeToasts) {
                ULONGLONG rem = (t.until > now) ? (t.until - now) : 0;
                float alpha = (rem < kToastFadeMs) ? (static_cast<float>(rem) / kToastFadeMs) : 1.0f;
                uint32_t aBg  = static_cast<uint32_t>(alpha * 225.0f) & 0xFF;
                uint32_t aAcc = static_cast<uint32_t>(alpha * 255.0f) & 0xFF;
                uint32_t aTxt = static_cast<uint32_t>(alpha * 255.0f) & 0xFF;
                cmds.push_back({Kind::FillRect, tx, ty, tw, th, 6.0f, 0.0f, (0x121420u << 8) | aBg, 0, false, L""});
                cmds.push_back({Kind::FillRect, tx, ty + 4.0f, 4.0f, th - 8.0f, 2.0f, 0.0f, (0x00E5FFu << 8) | aAcc, 0, false, L""});
                cmds.push_back({Kind::Text, tx + 14.0f, ty, tw - 24.0f, th, 14.0f, 0.0f, (0xF0F4FFu << 8) | aTxt, ALIGN_LEFT, false, t.text});
                ty += th + 8.0f;
            }
        }

        if (!needDraw && shown) continue;

        // Compute tight bounding box around all draw commands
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
        if (bw <= 0 || bh <= 0) continue;

        if (!ensureDib(bw, bh)) continue;
        memset(pixels, 0, static_cast<size_t>(bw) * static_cast<size_t>(bh) * 4);

        if (rt && brush) {
            RECT bindRc{0, 0, bw, bh};
            if (SUCCEEDED(rt->BindDC(memDC, &bindRc))) {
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
                if (rt->EndDraw() == D2DERR_RECREATE_TARGET) {
                    createRenderTarget();
                }
            }
        }

        POINT ptDst{origin.x + bx, origin.y + by};
        SIZE  szWnd{bw, bh};
        POINT ptSrc{0, 0};
        BLENDFUNCTION bf{};
        bf.BlendOp             = AC_SRC_OVER;
        bf.SourceConstantAlpha = 255;
        bf.AlphaFormat         = AC_SRC_ALPHA;
        UpdateLayeredWindow(hwnd, nullptr, &ptDst, &szWnd, memDC, &ptSrc, 0, &bf, ULW_ALPHA);

        if (!shown) {
            SetWindowPos(hwnd, HWND_TOPMOST, ptDst.x, ptDst.y, bw, bh,
                         SWP_NOACTIVATE | SWP_SHOWWINDOW | SWP_NOSIZE | SWP_NOMOVE);
            shown = true;
        }
    }

    for (auto& kv : formats) {
        if (kv.second) kv.second->Release();
    }
    if (brush) brush->Release();
    if (rt) rt->Release();
    if (dwFactory) dwFactory->Release();
    if (d2dFactory) d2dFactory->Release();
    if (dib) {
        if (origBmp && memDC) SelectObject(memDC, origBmp);
        DeleteObject(dib);
    }
    if (memDC) DeleteDC(memDC);
    if (hwnd) DestroyWindow(hwnd);
    UnregisterClassW(kWndClass, wc.hInstance);
    CoUninitialize();
    return 0;
}

}  // namespace

void start() {
    if (g_running.exchange(true)) return;
    g_wake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    g_thread = CreateThread(nullptr, 0, overlayThread, nullptr, 0, nullptr);
}

void stop() {
    if (!g_running.exchange(false)) return;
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

void toast(const std::string& utf8) {
    {
        std::lock_guard<std::mutex> lock(g_toastMutex);
        g_toasts.push_back({toWide(utf8), GetTickCount64() + kToastDurationMs});
        if (g_toasts.size() > 5) g_toasts.erase(g_toasts.begin());
    }
    if (g_wake) SetEvent(g_wake);
}

}  // namespace overlay
