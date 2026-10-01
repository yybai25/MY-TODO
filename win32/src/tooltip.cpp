#include "tooltip.h"

#include <cmath>

namespace todo {

namespace {

const wchar_t *kClassName = L"MyTODOs.Tooltip";
constexpr float kMargin = 8;   ///< 窗口四周留白
constexpr float kPadX = 8;     ///< 文字左右内边距（Win 11 ToolTip）
constexpr float kPadY = 5;     ///< 文字上下内边距

} // namespace

bool Tooltip::create(HINSTANCE instance)
{
    WNDCLASSW wc{};
    wc.lpfnWndProc = DefWindowProcW;
    wc.hInstance = instance;
    wc.lpszClassName = kClassName;
    RegisterClassW(&wc);

    hwnd_ = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
                            kClassName, L"", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, instance, nullptr);
    // 初始状态与 Qt 版一致：完全隐藏、尺寸 (16, 52)
    size_.setNow(2 * kMargin, 36 + 2 * kMargin);
    opacity_.setNow(0);
    return hwnd_ != nullptr;
}

void Tooltip::destroy()
{
    if (hwnd_ != nullptr) {
        DestroyWindow(hwnd_);
        hwnd_ = nullptr;
    }
    surface_.release();
}

float Tooltip::scale() const
{
    // 与主窗口共用同一套按缩放系数创建的字体，因此也使用同一缩放系数
    return Fonts::instance().scale();
}

POINT Tooltip::followTarget() const
{
    POINT c{};
    GetCursorPos(&c);
    const float s = scale();
    // Qt 版：moveTo(pos.x() + 4, pos.y() - height())
    return POINT{c.x + static_cast<LONG>(std::lround(4 * s)),
                 c.y - static_cast<LONG>(std::lround(size_.cur[1] * s))};
}

void Tooltip::show(const std::wstring &text)
{
    if (hwnd_ == nullptr) {
        return;
    }
    if (hidden_) {
        // 隐藏期间不跟随光标，重新出现时先瞬移到光标处，避免从旧位置"飞过来"
        hidden_ = false;
        const POINT t = followTarget();
        pos_.setNow(t.x, t.y);
        ShowWindow(hwnd_, SW_SHOWNOACTIVATE);
    }
    opacity_.setTarget(1.0);

    const bool changed = (text != text_);
    text_ = text;
    const Fonts &fonts = Fonts::instance();
    labelW_ = std::ceil(fonts.textWidth(text_, FontId::Caption)) + 2 * kPadX;
    labelH_ = fonts.lineHeight(FontId::Caption) + 2 * kPadY;
    if (changed) {
        size_.setNow(labelW_ + 2 * kMargin, labelH_ + 2 * kMargin); // Win 11 的提示框不做尺寸动画
    }
}

void Tooltip::hide()
{
    opacity_.setTarget(0.0);
}

bool Tooltip::tick()
{
    if (hidden_) {
        return false;
    }
    const POINT t = followTarget();
    pos_.setTarget(t.x, t.y);
    opacity_.step();
    pos_.step();
    size_.step();

    if (!opacity_.active() && opacity_.cur[0] == 0.0) {
        // 完全隐藏：恢复初始尺寸、清空文字、隐藏窗口并归还像素缓冲
        hidden_ = true;
        size_.setNow(2 * kMargin, 36 + 2 * kMargin);
        text_.clear();
        ShowWindow(hwnd_, SW_HIDE);
        surface_.release();
        return false;
    }
    render();
    // 光标静止且各动画都已收敛时不再需要后续帧；光标一动，主窗口会重新请求帧
    return opacity_.active() || pos_.active() || size_.active();
}

void Tooltip::render()
{
    if (palette_ == nullptr) {
        return;
    }
    const float s = scale();
    const float w = static_cast<float>(size_.cur[0]);
    const float h = static_cast<float>(size_.cur[1]);
    const int pw = static_cast<int>(std::ceil(w * s));
    const int ph = static_cast<int>(std::ceil(h * s));
    surface_.ensure(pw, ph);
    surface_.clear();
    {
        Gdiplus::Bitmap bitmap(surface_.width(), surface_.height(), surface_.width() * 4, PixelFormat32bppPARGB,
                               reinterpret_cast<BYTE *>(surface_.bits()));
        Gdiplus::Graphics g(&bitmap);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
        g.ScaleTransform(s, s);
        Canvas c{surface_, g, s, Gdiplus::RectF(0, 0, w, h)};

        const Gdiplus::RectF box(kMargin, kMargin, w - 2 * kMargin, h - 2 * kMargin);
        paintShadows(surface_, {ShadowRect{box.X * s, box.Y * s, box.Width * s, box.Height * s}}, 3 * s, 0.18f);
        fillRoundRect(g, box, 4, palette_->tooltip);
        strokeRoundRect(g, box, 4, palette_->tooltipStroke);
        c.setClip(box);
        Fonts::instance().draw(c, text_, FontId::Caption,
                               Gdiplus::RectF(box.X + kPadX, box.Y + kPadY, labelW_, labelH_ - 2 * kPadY),
                               palette_->text1);
        g.ResetClip();
        g.Flush(Gdiplus::FlushIntentionSync);
    }

    POINT dst{static_cast<LONG>(pos_.cur[0]), static_cast<LONG>(pos_.cur[1])};
    SIZE size{surface_.width(), surface_.height()};
    POINT src{0, 0};
    BLENDFUNCTION blend{AC_SRC_OVER, 0, static_cast<BYTE>(std::lround(opacity_.cur[0] * 255)), AC_SRC_ALPHA};
    UpdateLayeredWindow(hwnd_, nullptr, &dst, &size, surface_.dc(), &src, 0, &blend, ULW_ALPHA);
}

} // namespace todo
