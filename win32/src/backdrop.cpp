#include "backdrop.h"

#include <dwmapi.h>

namespace todo {

namespace {

const wchar_t *kClassName = L"MyTODOs.Backdrop";

// 旧版 SDK 里可能没有这些常量，直接用数值
constexpr DWORD kUseImmersiveDarkMode = 20;  // DWMWA_USE_IMMERSIVE_DARK_MODE
constexpr DWORD kWindowCornerPreference = 33; // DWMWA_WINDOW_CORNER_PREFERENCE
constexpr DWORD kBorderColor = 34;            // DWMWA_BORDER_COLOR
constexpr DWORD kSystemBackdropType = 38;     // DWMWA_SYSTEMBACKDROP_TYPE
constexpr int kCornerRound = 2;               // DWMWCP_ROUND
constexpr int kBackdropTransient = 3;         // DWMSBT_TRANSIENTWINDOW（Acrylic）
constexpr COLORREF kColorNone = 0xFFFFFFFE;   // DWMWA_COLOR_NONE：不画系统边框，边框由内容窗口绘制

} // namespace

LRESULT CALLBACK Backdrop::proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_NCACTIVATE:
        // 始终保持"激活"外观，DWM 才会持续绘制磨砂而不是退回纯色
        return DefWindowProcW(hwnd, msg, TRUE, lp);
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;
    case WM_NCHITTEST:
        return HTTRANSPARENT;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        // 客户区全部填黑（alpha 为 0），让 DWM 的系统背景完整透出
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        FillRect(dc, &ps.rcPaint, static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
        EndPaint(hwnd, &ps);
        return 0;
    }
    default:
        break;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

bool Backdrop::create(HINSTANCE instance, bool topmost)
{
    static bool registered = false;
    if (!registered) {
        WNDCLASSW wc{};
        wc.lpfnWndProc = &Backdrop::proc;
        wc.hInstance = instance;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.lpszClassName = kClassName;
        RegisterClassW(&wc);
        registered = true;
    }
    DWORD ex = WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE;
    if (topmost) {
        ex |= WS_EX_TOPMOST;
    }
    hwnd_ = CreateWindowExW(ex, kClassName, L"", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, instance, nullptr);
    if (hwnd_ == nullptr) {
        return false;
    }
    DwmSetWindowAttribute(hwnd_, kWindowCornerPreference, &kCornerRound, sizeof(kCornerRound));
    DwmSetWindowAttribute(hwnd_, kBorderColor, &kColorNone, sizeof(kColorNone));
    const MARGINS margins{-1, -1, -1, -1};
    DwmExtendFrameIntoClientArea(hwnd_, &margins);
    DwmSetWindowAttribute(hwnd_, kSystemBackdropType, &kBackdropTransient, sizeof(kBackdropTransient));
    DefWindowProcW(hwnd_, WM_NCACTIVATE, TRUE, 0);
    return true;
}

void Backdrop::destroy()
{
    if (hwnd_ != nullptr) {
        DestroyWindow(hwnd_);
        hwnd_ = nullptr;
    }
    shown_ = false;
}

void Backdrop::setDark(bool dark)
{
    if (hwnd_ != nullptr) {
        const BOOL value = dark ? TRUE : FALSE;
        DwmSetWindowAttribute(hwnd_, kUseImmersiveDarkMode, &value, sizeof(value));
    }
}

void Backdrop::place(const RECT &rect, HWND above)
{
    if (hwnd_ == nullptr) {
        return;
    }
    if (rect.right <= rect.left || rect.bottom <= rect.top) {
        hide();
        return;
    }
    UINT flags = SWP_NOACTIVATE | SWP_NOOWNERZORDER;
    if (shown_ && EqualRect(&rect, &placed_)) {
        flags |= SWP_NOMOVE | SWP_NOSIZE; // 只调整层级
    }
    if (!shown_) {
        flags |= SWP_SHOWWINDOW;
    }
    SetWindowPos(hwnd_, above, rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top, flags);
    placed_ = rect;
    shown_ = true;
}

void Backdrop::hide()
{
    if (hwnd_ != nullptr && shown_) {
        ShowWindow(hwnd_, SW_HIDE);
        shown_ = false;
    }
}

} // namespace todo
