#include "confirm.h"

#include <cmath>

#include "backdrop.h"
#include "gfx.h"

namespace todo {

namespace {

const wchar_t *kClassName = L"MyTODOs.Confirm";

// ---- 布局（逻辑像素，参照 Win 11 ContentDialog，按小窗口缩小）----
constexpr float kMargin = 24;  ///< 内容窗口四周留给阴影的空白
constexpr float kWidth = 340;  ///< 弹窗宽度
constexpr float kPad = 24;     ///< 内边距
constexpr float kButtonH = 32;
constexpr float kButtonGap = 8;
constexpr float kRadius = 8;

class Dialog
{
public:
    Dialog(HINSTANCE instance, const ConfirmText &text, const Palette &palette, float scale)
        : instance_(instance)
        , text_(text)
        , palette_(palette)
        , scale_(scale)
    {
    }

    bool run(POINT center);

private:
    enum Part { None = -1, Confirm = 0, Cancel = 1 };

    static LRESULT CALLBACK proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    LRESULT handle(UINT msg, WPARAM wp, LPARAM lp);

    void measure();
    void render();
    Gdiplus::RectF buttonRect(int part) const; ///< 内容窗口内的逻辑坐标
    int partAt(float x, float y) const;
    void finish(bool ok);

    HINSTANCE instance_;
    const ConfirmText &text_;
    const Palette &palette_;
    float scale_;

    HWND hwnd_ = nullptr;
    Backdrop backdrop_;
    Surface surface_;
    float height_ = 0;
    float messageH_ = 0;
    POINT origin_{};
    int hover_ = None;
    int pressed_ = None;
    bool done_ = false;
    bool result_ = false;
};

void Dialog::measure()
{
    Fonts &fonts = Fonts::instance();
    const float lineH = fonts.lineHeight(FontId::SNormal);
    messageH_ = fonts.wrappedLines(text_.message, FontId::SNormal, kWidth - 2 * kPad) * lineH;
    // 标题 26 + 间距 12 + 说明 + 间距 24 + 按钮 32，上下内边距各 24
    height_ = kPad + fonts.lineHeight(FontId::MBold) + 12 + messageH_ + 24 + kButtonH + kPad;
}

Gdiplus::RectF Dialog::buttonRect(int part) const
{
    const float w = (kWidth - 2 * kPad - kButtonGap) / 2;
    const float y = kMargin + height_ - kPad - kButtonH;
    const float x = kMargin + kPad + (part == Confirm ? 0 : w + kButtonGap);
    return Gdiplus::RectF(x, y, w, kButtonH);
}

int Dialog::partAt(float x, float y) const
{
    for (int part : {Confirm, Cancel}) {
        if (buttonRect(part).Contains(x, y)) {
            return part;
        }
    }
    return None;
}

void Dialog::finish(bool ok)
{
    // 只认第一次结果：收尾时的失去捕获 / 失去激活不能改写选择
    if (done_) {
        return;
    }
    result_ = ok;
    done_ = true;
}

void Dialog::render()
{
    const float s = scale_;
    const float W = kWidth + 2 * kMargin;
    const float H = height_ + 2 * kMargin;
    surface_.ensure(static_cast<int>(std::ceil(W * s)), static_cast<int>(std::ceil(H * s)));
    surface_.clear();
    paintShadows(surface_, {ShadowRect{kMargin * s, kMargin * s, kWidth * s, height_ * s}}, 10 * s, 0.36f);
    {
        Gdiplus::Bitmap bitmap(surface_.width(), surface_.height(), surface_.width() * 4, PixelFormat32bppPARGB,
                               reinterpret_cast<BYTE *>(surface_.bits()));
        Gdiplus::Graphics g(&bitmap);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
        g.ScaleTransform(s, s);
        Canvas c{surface_, g, s, Gdiplus::RectF(0, 0, W, H)};
        Fonts &fonts = Fonts::instance();

        const Gdiplus::RectF box(kMargin, kMargin, kWidth, height_);
        clearRoundRect(g, box, kRadius);
        fillRoundRect(g, box, kRadius, palette_.card);
        strokeRoundRect(g, box, kRadius, palette_.cardStroke);

        const float titleH = fonts.lineHeight(FontId::MBold);
        fonts.draw(c, text_.title, FontId::MBold, Gdiplus::RectF(kMargin + kPad, kMargin + kPad, kWidth - 2 * kPad, titleH),
                   palette_.text1);
        fonts.draw(c, text_.message, FontId::SNormal,
                   Gdiplus::RectF(kMargin + kPad, kMargin + kPad + titleH + 12, kWidth - 2 * kPad, messageH_ + 1),
                   palette_.text1, true);

        // 主按钮：强调色；次按钮：标准按钮（浅底 + 细描边）。悬停 / 按下时略微变淡
        for (int part : {Confirm, Cancel}) {
            const Gdiplus::RectF r = buttonRect(part);
            const bool hot = hover_ == part;
            const bool down = hot && pressed_ == part;
            if (part == Confirm) {
                const double fade = down ? 0.8 : hot ? 0.9 : 1.0;
                fillRoundRect(g, r, 4, transparency(palette_.accent, fade));
            } else {
                fillRoundRect(g, r, 4, palette_.buttonFill);
                if (hot) {
                    fillRoundRect(g, r, 4, down ? palette_.subtlePressed : palette_.subtleHover);
                }
                strokeRoundRect(g, r, 4, palette_.buttonStroke);
            }
            const std::wstring &label = part == Confirm ? text_.confirm : std::wstring(L"取消");
            fonts.draw(c, label, FontId::SNormal, r, part == Confirm ? palette_.onAccent : palette_.text1, false, true,
                       true);
        }
        g.Flush(Gdiplus::FlushIntentionSync);
    }
    SIZE size{surface_.width(), surface_.height()};
    POINT src{0, 0};
    BLENDFUNCTION blend{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    UpdateLayeredWindow(hwnd_, nullptr, &origin_, &size, surface_.dc(), &src, 0, &blend, ULW_ALPHA);
}

bool Dialog::run(POINT center)
{
    static bool registered = false;
    if (!registered) {
        WNDCLASSW wc{};
        wc.lpfnWndProc = &Dialog::proc;
        wc.hInstance = instance_;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.lpszClassName = kClassName;
        RegisterClassW(&wc);
        registered = true;
    }
    measure();
    const float s = scale_;
    const LONG pw = static_cast<LONG>(std::lround(kWidth * s));
    const LONG ph = static_cast<LONG>(std::lround(height_ * s));
    MONITORINFO mi{sizeof(mi)};
    GetMonitorInfoW(MonitorFromPoint(center, MONITOR_DEFAULTTONEAREST), &mi);
    const RECT &work = mi.rcWork;
    const LONG left = std::max(work.left, std::min(center.x - pw / 2, work.right - pw));
    const LONG top = std::max(work.top, std::min(center.y - ph / 2, work.bottom - ph));
    const LONG margin = static_cast<LONG>(std::lround(kMargin * s));
    origin_ = POINT{left - margin, top - margin};

    hwnd_ = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_TOPMOST, kClassName, L"", WS_POPUP, origin_.x,
                            origin_.y, 1, 1, nullptr, nullptr, instance_, this);
    if (hwnd_ == nullptr) {
        return false;
    }
    render();
    if (palette_.acrylic && backdrop_.create(instance_, true)) {
        backdrop_.setDark(palette_.dark);
        backdrop_.place(RECT{left, top, left + pw, top + ph}, hwnd_);
    }
    ShowWindow(hwnd_, SW_SHOW);
    SetForegroundWindow(hwnd_);
    SetCapture(hwnd_);

    MSG msg;
    while (!done_) {
        const BOOL r = GetMessageW(&msg, nullptr, 0, 0);
        if (r == 0) {
            PostQuitMessage(static_cast<int>(msg.wParam)); // 交还给外层消息循环
            break;
        }
        if (r < 0) {
            break;
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    done_ = true;
    if (GetCapture() == hwnd_) {
        ReleaseCapture();
    }
    backdrop_.destroy();
    DestroyWindow(hwnd_);
    hwnd_ = nullptr;
    return result_;
}

LRESULT CALLBACK Dialog::proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == WM_NCCREATE) {
        auto *cs = reinterpret_cast<CREATESTRUCTW *>(lp);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
    }
    auto *dialog = reinterpret_cast<Dialog *>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (dialog != nullptr && dialog->hwnd_ == hwnd) {
        return dialog->handle(msg, wp, lp);
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

LRESULT Dialog::handle(UINT msg, WPARAM wp, LPARAM lp)
{
    const float x = static_cast<short>(LOWORD(lp)) / scale_;
    const float y = static_cast<short>(HIWORD(lp)) / scale_;
    switch (msg) {
    case WM_MOUSEMOVE: {
        const int part = partAt(x, y);
        if (part != hover_) {
            hover_ = part;
            render();
        }
        return 0;
    }
    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN:
    case WM_MBUTTONDOWN: {
        const bool inBox = x >= kMargin && x < kMargin + kWidth && y >= kMargin && y < kMargin + height_;
        if (!inBox) {
            finish(false); // 点在弹窗外：取消
        } else if (msg == WM_LBUTTONDOWN) {
            pressed_ = partAt(x, y);
            render();
        }
        return 0;
    }
    case WM_LBUTTONUP: {
        const int part = partAt(x, y);
        if (part != None && part == pressed_) {
            finish(part == Confirm);
        }
        pressed_ = None;
        render();
        return 0;
    }
    case WM_KEYDOWN:
        if (wp == VK_RETURN) {
            finish(true);
        } else if (wp == VK_ESCAPE) {
            finish(false);
        }
        return 0;
    case WM_ACTIVATE:
        if (LOWORD(wp) == WA_INACTIVE) {
            finish(false);
        }
        return 0;
    case WM_CAPTURECHANGED:
        if (reinterpret_cast<HWND>(lp) != hwnd_) {
            finish(false);
        }
        return 0;
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;
    default:
        break;
    }
    return DefWindowProcW(hwnd_, msg, wp, lp);
}

} // namespace

bool showConfirm(HINSTANCE instance, POINT center, const ConfirmText &text, const Palette &palette, float scale)
{
    Dialog dialog(instance, text, palette, scale);
    return dialog.run(center);
}

} // namespace todo
