#include "menu.h"

#include <cmath>

#include "backdrop.h"
#include "gfx.h"

namespace todo {

namespace {

const wchar_t *kClassName = L"MyTODOs.Menu";

// ---- 布局（逻辑像素，参照 Win 11 资源管理器的右键菜单）----
constexpr float kMargin = 16;    ///< 内容窗口四周留给阴影的空白
constexpr float kPadY = 4;       ///< 菜单上下内边距
constexpr float kItemH = 32;     ///< 菜单项高度
constexpr float kSeparatorH = 9; ///< 分隔线占高
constexpr float kMinWidth = 160;
constexpr float kRadius = 8;

class Menu
{
public:
    Menu(HINSTANCE instance, const std::vector<MenuItem> &items, const Palette &palette, float scale)
        : instance_(instance)
        , items_(items)
        , palette_(palette)
        , scale_(scale)
    {
    }

    int run(POINT at);

private:
    static LRESULT CALLBACK proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    LRESULT handle(UINT msg, WPARAM wp, LPARAM lp);

    void measure();
    void render();
    int itemAt(float x, float y) const; ///< 内容窗口内的逻辑坐标 -> 菜单项下标，-1 表示无
    void moveHover(int dir);
    void finish(int id);

    HINSTANCE instance_;
    const std::vector<MenuItem> &items_;
    const Palette &palette_;
    float scale_;

    HWND hwnd_ = nullptr;
    Backdrop backdrop_;
    Surface surface_;
    std::vector<float> tops_; ///< 每项的顶部（相对菜单框）
    float width_ = kMinWidth;
    float height_ = 0;
    float textX_ = 16;
    POINT origin_{}; ///< 内容窗口左上角（物理像素）
    int hover_ = -1;
    bool done_ = false;
    int result_ = 0;
};

void Menu::measure()
{
    Fonts &fonts = Fonts::instance();
    bool icons = false;
    float textW = 0;
    for (const MenuItem &item : items_) {
        if (!item.separator) {
            icons = icons || iconAvailable(item.icon);
            textW = std::max(textW, fonts.textWidth(item.text, FontId::SNormal));
        }
    }
    textX_ = icons ? 44.0f : 16.0f;
    width_ = std::max(kMinWidth, std::ceil(textX_ + textW + 28));
    float y = kPadY;
    tops_.clear();
    for (const MenuItem &item : items_) {
        tops_.push_back(y);
        y += item.separator ? kSeparatorH : kItemH;
    }
    height_ = y + kPadY;
}

int Menu::itemAt(float x, float y) const
{
    x -= kMargin;
    y -= kMargin;
    if (x < 0 || x >= width_) {
        return -1;
    }
    for (size_t i = 0; i < items_.size(); ++i) {
        if (!items_[i].separator && y >= tops_[i] && y < tops_[i] + kItemH) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

void Menu::moveHover(int dir)
{
    const int n = static_cast<int>(items_.size());
    int i = hover_;
    for (int k = 0; k < n; ++k) {
        i = (i < 0) ? (dir > 0 ? 0 : n - 1) : (i + dir + n) % n;
        if (!items_[i].separator) {
            hover_ = i;
            render();
            return;
        }
    }
}

void Menu::finish(int id)
{
    // 只认第一次结果：收尾时 ReleaseCapture / DestroyWindow 引发的失去捕获、失去激活不能把选择改成"取消"
    if (done_) {
        return;
    }
    result_ = id;
    done_ = true;
}

void Menu::render()
{
    const float s = scale_;
    const float W = width_ + 2 * kMargin;
    const float H = height_ + 2 * kMargin;
    surface_.ensure(static_cast<int>(std::ceil(W * s)), static_cast<int>(std::ceil(H * s)));
    surface_.clear();
    paintShadows(surface_, {ShadowRect{kMargin * s, kMargin * s, width_ * s, height_ * s}}, 6 * s, 0.32f);
    {
        Gdiplus::Bitmap bitmap(surface_.width(), surface_.height(), surface_.width() * 4, PixelFormat32bppPARGB,
                               reinterpret_cast<BYTE *>(surface_.bits()));
        Gdiplus::Graphics g(&bitmap);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
        g.ScaleTransform(s, s);
        Canvas c{surface_, g, s, Gdiplus::RectF(0, 0, W, H)};
        Fonts &fonts = Fonts::instance();

        const Gdiplus::RectF box(kMargin, kMargin, width_, height_);
        clearRoundRect(g, box, kRadius);
        fillRoundRect(g, box, kRadius, palette_.card);
        strokeRoundRect(g, box, kRadius, palette_.cardStroke);

        const float lineH = fonts.lineHeight(FontId::SNormal);
        for (size_t i = 0; i < items_.size(); ++i) {
            const MenuItem &item = items_[i];
            const float y = kMargin + tops_[i];
            if (item.separator) {
                fillRoundRect(g, Gdiplus::RectF(kMargin, y + 4, width_, 1), 0, palette_.divider);
                continue;
            }
            if (static_cast<int>(i) == hover_) {
                fillRoundRect(g, Gdiplus::RectF(kMargin + 4, y + 2, width_ - 8, kItemH - 4), 4, palette_.subtleHover);
            }
            if (iconAvailable(item.icon)) {
                drawIcon(c, item.icon, Gdiplus::RectF(kMargin + 16, y + (kItemH - 16) / 2, 16, 16), palette_.text1);
            }
            fonts.draw(c, item.text, FontId::SNormal,
                       Gdiplus::RectF(kMargin + textX_, y + (kItemH - lineH) / 2, width_ - textX_, lineH),
                       palette_.text1);
        }
        g.Flush(Gdiplus::FlushIntentionSync);
    }
    SIZE size{surface_.width(), surface_.height()};
    POINT src{0, 0};
    BLENDFUNCTION blend{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    UpdateLayeredWindow(hwnd_, nullptr, &origin_, &size, surface_.dc(), &src, 0, &blend, ULW_ALPHA);
}

int Menu::run(POINT at)
{
    static bool registered = false;
    if (!registered) {
        WNDCLASSW wc{};
        wc.lpfnWndProc = &Menu::proc;
        wc.hInstance = instance_;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.lpszClassName = kClassName;
        RegisterClassW(&wc);
        registered = true;
    }
    measure();
    const float s = scale_;

    // 默认在光标右下方展开，超出工作区时翻到另一侧
    MONITORINFO mi{sizeof(mi)};
    GetMonitorInfoW(MonitorFromPoint(at, MONITOR_DEFAULTTONEAREST), &mi);
    const RECT &work = mi.rcWork;
    const LONG pw = static_cast<LONG>(std::lround(width_ * s));
    const LONG ph = static_cast<LONG>(std::lround(height_ * s));
    LONG left = at.x;
    LONG top = at.y;
    if (left + pw > work.right) {
        left = std::max(work.left, at.x - pw);
    }
    if (top + ph > work.bottom) {
        top = std::max(work.top, at.y - ph);
    }
    const LONG margin = static_cast<LONG>(std::lround(kMargin * s));
    origin_ = POINT{left - margin, top - margin};

    hwnd_ = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_TOPMOST, kClassName, L"", WS_POPUP, origin_.x,
                            origin_.y, 1, 1, nullptr, nullptr, instance_, this);
    if (hwnd_ == nullptr) {
        return 0;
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

LRESULT CALLBACK Menu::proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == WM_NCCREATE) {
        auto *cs = reinterpret_cast<CREATESTRUCTW *>(lp);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
    }
    auto *menu = reinterpret_cast<Menu *>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (menu != nullptr && menu->hwnd_ == hwnd) {
        return menu->handle(msg, wp, lp);
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

LRESULT Menu::handle(UINT msg, WPARAM wp, LPARAM lp)
{
    const float x = static_cast<short>(LOWORD(lp)) / scale_;
    const float y = static_cast<short>(HIWORD(lp)) / scale_;
    switch (msg) {
    case WM_MOUSEMOVE: {
        const int i = itemAt(x, y);
        if (i != hover_) {
            hover_ = i;
            render();
        }
        return 0;
    }
    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN:
    case WM_MBUTTONDOWN:
        if (itemAt(x, y) < 0) {
            // 点在菜单之外（或分隔线上）：在菜单框外则取消
            const bool inBox = x >= kMargin && x < kMargin + width_ && y >= kMargin && y < kMargin + height_;
            if (!inBox) {
                finish(0);
            }
        }
        return 0;
    case WM_LBUTTONUP:
    case WM_RBUTTONUP: {
        const int i = itemAt(x, y);
        if (i >= 0) {
            finish(items_[i].id);
        }
        return 0;
    }
    case WM_KEYDOWN:
        switch (wp) {
        case VK_UP: moveHover(-1); break;
        case VK_DOWN: moveHover(1); break;
        case VK_RETURN:
        case VK_SPACE:
            if (hover_ >= 0) {
                finish(items_[hover_].id);
            }
            break;
        case VK_ESCAPE:
        case VK_MENU: finish(0); break;
        default: break;
        }
        return 0;
    case WM_ACTIVATE:
        if (LOWORD(wp) == WA_INACTIVE) {
            finish(0);
        }
        return 0;
    case WM_CAPTURECHANGED:
        if (reinterpret_cast<HWND>(lp) != hwnd_) {
            finish(0);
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

int showPopupMenu(HINSTANCE instance, POINT at, const std::vector<MenuItem> &items, const Palette &palette,
                  float scale)
{
    Menu menu(instance, items, palette, scale);
    return menu.run(at);
}

} // namespace todo
