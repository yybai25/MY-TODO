#include "app.h"

#include <shellapi.h>
#include <shellscalingapi.h>

#include <cmath>

namespace todo {

namespace {

const wchar_t *kMainClass = L"MyTODOs.Main";
const wchar_t *kEditHostClass = L"MyTODOs.EditHost";
constexpr UINT kTimerId = 1;
constexpr UINT kTrayMessage = WM_APP + 1;

// ---- 布局常量（逻辑像素，与 Qt 版源码一致）----
constexpr float kPad = 48;       ///< 窗口四周留给阴影的空白（padding_）
constexpr float kCardW = 404;    ///< 面板宽度 500 - 2 * 48
constexpr float kInset = 32;     ///< 面板内容左右内边距（ThemedOptionCardPlane::setSpacing(32)）
constexpr float kBodyW = 340;    ///< 面板内容宽度 404 - 2 * 32
constexpr float kHeaderH = 60;   ///< 头部面板（背景 48 + 间隔 12）
constexpr float kRowH = 98;      ///< 设置项：标题 19 + 2 + 说明 19 + 2 + 4 + 2 + 控件 32 + 2 + 16
constexpr float kRowPitch = 106; ///< 设置项之间再隔 8
constexpr float kAddCardH = 200;
constexpr float kTodoTextW = 292; ///< 待办文字宽度：条目宽 340 - 48
constexpr float kTodoTextX = 52;  ///< 复选框（20 + 8 + 空格宽）+ 间距 16

// 阴影：由 Qt 版截图实测标定（blurRadius 48，颜色 #50000000）
constexpr float kShadowTau = 8.0f;
constexpr float kShadowStrength = 0.43f;

constexpr float settingsCardHeight()
{
    // 头部 64 + 7 个设置项 + "基于 PyQt-SiliconUI 编写"(32) + 末尾占位 16 + 8 个间距 + 3
    return 64 + 7 * kRowH + 32 + 16 + 8 * 8 + 3;
}

const wchar_t *const kRowTitles[7] = {L"深色模式", L"锁定位置", L"退出程序", L"第三方资源",
                                      L"开源许可证", L"关于此软件", L"赞助作者"};
const wchar_t *const kRowDescriptions[7] = {
    L"在深色主题的计算机上提供更佳的视觉效果",
    L"阻止拖动窗口以保持位置不变",
    L"保存全部待办与设置后退出",
    L"本项目使用了 FlatIcon 提供的图标",
    L"本项目采用 GNU General Public License v3.0",
    L"制作者 霏泠Ice 保留所有权利",
    L"为爱发电，您的支持是我最大的动力",
};

void setupButton(Button &b, Action action, ButtonKind kind, const wchar_t *text = L"", Icon icon = Icon::None,
                 const wchar_t *hint = L"")
{
    b.action = action;
    b.kind = kind;
    b.text = text;
    b.icon = icon;
    b.hint = hint;
    b.bg.setColorNow(0x00FFFFFF);
    b.hover.setColorNow(0x00FFFFFF);
    b.flash.setColorNow(0x00FFFFFF);
    b.lever.setNow(3);
}

void place(Button &b, const Gdiplus::RectF &rect, const Gdiplus::RectF &clip)
{
    b.rect = rect;
    b.clip = clip;
    b.visible = clip.Width > 0 && clip.Height > 0 && rect.IntersectsWith(clip);
}

Gdiplus::RectF textButtonRect(const Button &b, float x, float y)
{
    return Gdiplus::RectF(x, y, std::max(32.0f, b.textWidth + 24), 32);
}

/// 把带 alpha 的前景色合成到不透明背景上（EDIT 控件只接受不透明颜色）
COLORREF composite(Argb fg, Argb bg)
{
    const double a = ((fg >> 24) & 0xFF) / 255.0;
    auto ch = [&](int shift) {
        const double f = (fg >> shift) & 0xFF;
        const double b = (bg >> shift) & 0xFF;
        return static_cast<BYTE>(std::lround(f * a + b * (1 - a)));
    };
    return RGB(ch(16), ch(8), ch(0));
}

float monitorScale(HMONITOR m)
{
    UINT dx = 96, dy = 96;
    if (FAILED(GetDpiForMonitor(m, MDT_EFFECTIVE_DPI, &dx, &dy))) {
        dx = 96;
    }
    return dx / 96.0f;
}

} // namespace

App::App()
    : settings_(L"./options.ini")
    , store_(L"./todos.ini")
{
}

// ===========================================================================
//  初始化
// ===========================================================================
bool App::init(HINSTANCE instance)
{
    instance_ = instance;
    if (!Fonts::instance().init()) {
        return false;
    }

    dark_ = settings_.getBool(L"USE_DARK_MODE", false);
    locked_ = settings_.getBool(L"FIXED_POSITION", false);
    palette_ = makePalette(dark_);

    // ---- 按钮 ----
    setupButton(unfold_, Action::Unfold, ButtonKind::Toggle);
    setupButton(addBtn_, Action::Add, ButtonKind::Toggle, L"", Icon::AppsAdd, L"添加新待办");
    setupButton(settingsBtn_, Action::Settings, ButtonKind::Toggle, L"", Icon::MenuBurger, L"设置");
    setupButton(completeAll_, Action::CompleteAll, ButtonKind::Simple, L"", Icon::ListCheck, L"全部完成");
    setupButton(confirm_, Action::Confirm, ButtonKind::Simple, L"", Icon::Check, L"确认并添加");
    setupButton(cancel_, Action::Cancel, ButtonKind::Simple, L"", Icon::Cross, L"取消");
    setupButton(darkSwitch_, Action::DarkMode, ButtonKind::Switch);
    setupButton(lockSwitch_, Action::LockPosition, ButtonKind::Switch);
    setupButton(quitBtn_, Action::Quit, ButtonKind::Simple, L"退出");
    setupButton(flaticon_, Action::Flaticon, ButtonKind::Simple, L"前往 FlatIcon");
    setupButton(license_, Action::License, ButtonKind::Simple, L"在 Github 上查看");
    setupButton(github_, Action::Github, ButtonKind::Simple, L"Github 主页");
    setupButton(bilibili_, Action::Bilibili, ButtonKind::Simple, L"哔哩哔哩 主页");
    setupButton(donation_, Action::Donation, ButtonKind::Simple, L"在 Github 上扫码赞助");
    setupButton(siliconUi_, Action::SiliconUI, ButtonKind::Simple, L"基于 PyQt-SiliconUI 编写");
    siliconUi_.font = FontId::SNormal;
    siliconUi_.dimText = true;

    unfold_.checked = true;
    darkSwitch_.checked = dark_;
    darkSwitch_.lever.setNow(dark_ ? 23 : 3);
    lockSwitch_.checked = locked_;
    lockSwitch_.lever.setNow(locked_ ? 23 : 3);

    // ---- 主窗口 ----
    WNDCLASSW wc{};
    wc.lpfnWndProc = &App::wndProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = kMainClass;
    RegisterClassW(&wc);

    const POINT start = ensureOnScreen(logicalToPhysical(settings_.getInt(L"FIXED_POSITION_X", 0),
                                                         settings_.getInt(L"FIXED_POSITION_Y", 0)));
    fixedPos_ = start;
    pos_.setNow(start.x, start.y);

    hwnd_ = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOOLWINDOW, kMainClass, L"My-TODOs", WS_POPUP, start.x, start.y, 1,
                            1, nullptr, nullptr, instance, this);
    if (hwnd_ == nullptr) {
        return false;
    }
    scale_ = GetDpiForWindow(hwnd_) / 96.0f;
    taskbarCreatedMsg_ = RegisterWindowMessageW(L"TaskbarCreated");

    tooltip_.create(instance);
    tooltip_.setPalette(&palette_);
    createEdit();

    // ---- 初始状态：设置、添加面板收起，待办列表展开 ----
    settingsCard_.height.setNow(0);
    addCard_.height.setNow(0);
    todoCard_.open = true;

    remeasure();
    for (const std::wstring &text : store_.todos()) {
        addTodo(text, false); // 内容与文件一致，载入时不写盘
    }
    todoCard_.height.setNow(todoCardHeight());
    updateCount();
    applyTheme(false);

    render();
    ShowWindow(hwnd_, SW_SHOW);
    addTrayIcon();
    return true;
}

int App::run()
{
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        // 多行 EDIT 默认不支持 Ctrl+A 全选
        if (msg.message == WM_KEYDOWN && msg.hwnd == edit_ && msg.wParam == 'A' && GetKeyState(VK_CONTROL) < 0) {
            SendMessageW(edit_, EM_SETSEL, 0, -1);
            continue;
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    Fonts::instance().release();
    return static_cast<int>(msg.wParam);
}

// ===========================================================================
//  窗口过程
// ===========================================================================
LRESULT CALLBACK App::wndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == WM_NCCREATE) {
        auto *cs = reinterpret_cast<CREATESTRUCTW *>(lp);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
        static_cast<App *>(cs->lpCreateParams)->hwnd_ = hwnd;
    }
    auto *app = reinterpret_cast<App *>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (app != nullptr) {
        return app->handle(msg, wp, lp);
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

LRESULT App::handle(UINT msg, WPARAM wp, LPARAM lp)
{
    auto localX = [&]() { return static_cast<short>(LOWORD(lp)) / scale_; };
    auto localY = [&]() { return static_cast<short>(HIWORD(lp)) / scale_; };

    if (msg == taskbarCreatedMsg_ && taskbarCreatedMsg_ != 0) {
        // 资源管理器重启后托盘图标会丢失，需要重新添加
        trayAdded_ = false;
        addTrayIcon();
        return 0;
    }

    switch (msg) {
    case WM_TIMER:
        if (wp == kTimerId) {
            onFrame();
        }
        return 0;
    case WM_MOUSEMOVE:
        onMouseMove(localX(), localY(), (wp & MK_LBUTTON) != 0);
        return 0;
    case WM_LBUTTONDOWN:
        onMouseDown(localX(), localY());
        return 0;
    case WM_LBUTTONUP:
        onMouseUp(localX(), localY());
        return 0;
    case WM_RBUTTONUP:
        // 头部面板右键：弹出菜单，可直接退出程序
        if (pressed_ == nullptr && !dragging_
            && Gdiplus::RectF(kPad, kPad, kCardW, 48).Contains(localX(), localY())) {
            showHeaderMenu();
        }
        return 0;
    case WM_MOUSELEAVE:
        onMouseLeave();
        return 0;
    case WM_CAPTURECHANGED:
        if (reinterpret_cast<HWND>(lp) != hwnd_) {
            pressed_ = nullptr;
            dragging_ = false;
        }
        return 0;
    case WM_DPICHANGED:
        scale_ = HIWORD(wp) / 96.0f;
        remeasure();
        updateEditStyle();
        render();
        return 0;
    case kTrayMessage:
        switch (LOWORD(lp)) {
        case WM_LBUTTONUP:
            toggleVisible();
            break;
        case WM_RBUTTONUP:
        case WM_CONTEXTMENU:
            showTrayMenu();
            break;
        default:
            break;
        }
        return 0;
    case WM_QUERYENDSESSION:
        saveTodos();
        saveSettings();
        return TRUE;
    case WM_ENDSESSION:
        if (wp) {
            saveTodos();
            saveSettings();
        }
        return 0;
    case WM_CLOSE:
        quit();
        return 0;
    case WM_DESTROY:
        KillTimer(hwnd_, kTimerId);
        PostQuitMessage(0);
        return 0;
    default:
        break;
    }
    return DefWindowProcW(hwnd_, msg, wp, lp);
}

// ===========================================================================
//  布局
// ===========================================================================
int App::itemHeight(const TodoItem &item) const
{
    // Qt 版自动换行 QLabel 的实测高度：每行 19，另加 11（含上下 padding 各 2）
    return static_cast<int>(item.lines * Fonts::instance().lineHeight(FontId::SNormal) + 11);
}

float App::todoCardHeight() const
{
    float body = 0;
    for (const auto &item : todos_) {
        body += itemHeight(*item);
    }
    if (!todos_.empty()) {
        body += 8.0f * (todos_.size() - 1);
    }
    return 64 + body + 64 + 3;
}

float App::windowHeight() const
{
    // 与 Qt 版 TODOApplication::adjustSize 相同的公式
    return kHeaderH + 12 + settingsCard_.h() + 12 + addCard_.h() + 12 + todoCard_.h() + 2 * kPad;
}

std::vector<Button *> App::buttons()
{
    std::vector<Button *> list = {&unfold_,   &addBtn_,   &settingsBtn_, &darkSwitch_, &lockSwitch_,
                                  &quitBtn_,  &flaticon_, &license_,     &github_,     &bilibili_,
                                  &donation_, &siliconUi_, &cancel_,     &confirm_,    &completeAll_};
    for (auto &item : todos_) {
        list.push_back(&item->check);
    }
    return list;
}

void App::layout()
{
    // ---- 头部 ----
    const Gdiplus::RectF headerClip(kPad, kPad, kCardW, kHeaderH);
    place(unfold_, Gdiplus::RectF(kPad + 52, kPad + 8, std::max(32.0f, unfold_.textWidth + 24), 32), headerClip);
    place(addBtn_, Gdiplus::RectF(kPad + 308, kPad + 8, 32, 32), headerClip);
    place(settingsBtn_, Gdiplus::RectF(kPad + 356, kPad + 8, 32, 32), headerClip);

    float y = kPad + kHeaderH;
    settingsY_ = y;
    y += settingsCard_.h() + settingsCard_.placeholder();
    addY_ = y;
    y += addCard_.h() + addCard_.placeholder();
    todoY_ = y;

    const float x0 = kPad + kInset;

    // ---- 设置 ----
    {
        const Gdiplus::RectF clip(kPad, settingsY_, kCardW, settingsCard_.h());
        const float y0 = settingsY_ + 64;
        auto widgetY = [&](int row) { return y0 + row * kRowPitch + 48; };
        place(darkSwitch_, Gdiplus::RectF(x0, widgetY(0), 40, 32), clip);
        place(lockSwitch_, Gdiplus::RectF(x0, widgetY(1), 40, 32), clip);
        place(quitBtn_, textButtonRect(quitBtn_, x0, widgetY(2)), clip);
        place(flaticon_, textButtonRect(flaticon_, x0, widgetY(3)), clip);
        place(license_, textButtonRect(license_, x0, widgetY(4)), clip);
        place(github_, textButtonRect(github_, x0, widgetY(5)), clip);
        place(bilibili_, textButtonRect(bilibili_, x0 + github_.rect.Width + 16, widgetY(5)), clip);
        place(donation_, textButtonRect(donation_, x0, widgetY(6)), clip);
        const Gdiplus::RectF si = textButtonRect(siliconUi_, 0, y0 + 7 * kRowPitch);
        place(siliconUi_, Gdiplus::RectF(x0 + (kBodyW - si.Width) / 2, si.Y, si.Width, si.Height), clip);
    }

    // ---- 添加新待办 ----
    {
        const Gdiplus::RectF clip(kPad, addY_, kCardW, addCard_.h());
        place(cancel_, Gdiplus::RectF(x0 + 308, addY_ + 16, 32, 32), clip);
        place(confirm_, Gdiplus::RectF(x0 + 260, addY_ + 16, 32, 32), clip);
        editRect_ = Gdiplus::RectF(x0, addY_ + 98, kBodyW, 70);
    }

    // ---- 全部待办 ----
    {
        const float h = todoCard_.h();
        const Gdiplus::RectF clip(kPad, todoY_, kCardW, h);
        float iy = todoY_ + 64;
        for (auto &item : todos_) {
            place(item->check, Gdiplus::RectF(x0, iy + 6, 20, 20), clip);
            iy += itemHeight(*item) + 8;
        }
        // 页脚贴着面板底部，面板展开/收起时随底边一起移动
        place(completeAll_, Gdiplus::RectF(x0 + 308, todoY_ + h - 3 - 64 + 16, 32, 32), clip);
    }
}

// ===========================================================================
//  绘制
// ===========================================================================
void App::drawCard(Canvas &c, float y, float h, const wchar_t *title) const
{
    Gdiplus::Graphics &g = c.g;
    // 底层：主题色，露出底部 2px 色条（ThemedOptionCardPlane 的 outfit_label_lower_）
    if (h > 8) {
        fillRoundRect(g, Gdiplus::RectF(kPad, y + 8, kCardW, h - 8), 8, palette_.panelTheme);
    }
    // 上层：背景 + 无底边的边框
    fillRoundRect(g, Gdiplus::RectF(kPad, y, kCardW, h - 2), 8, palette_.background);
    strokeRoundRect(g, Gdiplus::RectF(kPad, y, kCardW, h - 2), 8, palette_.border, false);
    // 标题左侧的指示条
    fillRoundRect(g, Gdiplus::RectF(kPad, y + 24, 4, 18), 2, palette_.panelTheme);
    Fonts::instance().draw(c, title, FontId::MBold, Gdiplus::RectF(kPad + kInset, y + 16, kBodyW, 32),
                           palette_.textA, false, false, true);
}

void App::drawButton(Canvas &c, const Button &b) const
{
    if (!b.visible) {
        return;
    }
    Gdiplus::Graphics &g = c.g;
    const Gdiplus::RectF &r = b.rect;
    switch (b.kind) {
    case ButtonKind::Toggle:
    case ButtonKind::Simple: {
        fillRoundRect(g, r, 4, b.bg.color());
        fillRoundRect(g, r, 4, b.hover.color());
        fillRoundRect(g, r, 4, b.flash.color());
        if (b.icon != Icon::None) {
            fillIcon(g, b.icon, Gdiplus::RectF(r.X + (r.Width - 16) / 2, r.Y + (r.Height - 16) / 2, 16, 16),
                     palette_.icon);
        }
        if (!b.text.empty()) {
            // SiIconLabel：文字标签高 20，在按钮内居中后再上移 1px
            const Gdiplus::RectF tr(r.X + (r.Width - b.textWidth) / 2, r.Y + (r.Height - 20) / 2 - 1,
                                    b.textWidth + 1, 20);
            Fonts::instance().draw(c, b.text, b.font, tr, b.dimText ? palette_.textE : palette_.textB, false,
                                   false, true);
        }
        break;
    }
    case ButtonKind::CheckBox:
        if (b.checked) {
            fillRoundRect(g, r, 4, palette_.theme);
            fillIcon(g, Icon::Check, Gdiplus::RectF(r.X + 4, r.Y + 4, 12, 12), 0xFF000000);
        } else {
            strokeRoundRect(g, r, 4, palette_.textD);
        }
        fillRoundRect(g, r, 4, b.hover.color());
        fillRoundRect(g, r, 4, b.flash.color());
        break;
    case ButtonKind::Switch: {
        const Gdiplus::RectF frame(r.X, r.Y, 40, 20);
        const float lx = static_cast<float>(b.lever.cur[0]);
        const Gdiplus::RectF lever(r.X + lx, r.Y + 3, 14, 14);
        if ((lx - 3) / 20 >= 0.5f) {
            Gdiplus::GraphicsPath path;
            roundRectPath(path, frame, 10);
            Gdiplus::LinearGradientBrush brush(Gdiplus::PointF(frame.X, frame.Y),
                                               Gdiplus::PointF(frame.X + frame.Width, frame.Y + frame.Height),
                                               toColor(palette_.transitionA), toColor(palette_.transitionB));
            g.FillPath(&brush, &path);
            fillRoundRect(g, lever, 7, palette_.switchActivate);
        } else {
            strokeRoundRect(g, frame, 10, palette_.switchDeactivate);
            fillRoundRect(g, lever, 7, palette_.switchDeactivate);
        }
        break;
    }
    }
}

void App::render()
{
    if (hwnd_ == nullptr || quitting_) {
        return;
    }
    layout();
    const float s = scale_;
    const float H = windowHeight();
    surface_.ensure(static_cast<int>(std::ceil(500 * s)), static_cast<int>(std::ceil(H * s)));
    surface_.clear();

    // ---- 阴影 ----
    std::vector<ShadowRect> shadows;
    auto addShadow = [&](float y, float h) {
        if (h > 0) {
            shadows.push_back(ShadowRect{kPad * s, y * s, kCardW * s, h * s});
        }
    };
    addShadow(kPad, 48);
    addShadow(settingsY_, settingsCard_.h());
    addShadow(addY_, addCard_.h());
    addShadow(todoY_, todoCard_.h());
    paintShadows(surface_, shadows, kShadowTau * s, kShadowStrength);

    {
        Gdiplus::Bitmap bitmap(surface_.width(), surface_.height(), surface_.width() * 4, PixelFormat32bppPARGB,
                               reinterpret_cast<BYTE *>(surface_.bits()));
        Gdiplus::Graphics g(&bitmap);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
        g.ScaleTransform(s, s);
        const Gdiplus::RectF whole(0, 0, 500, H);
        Canvas c{surface_, g, s, whole};
        Fonts &fonts = Fonts::instance();
        const float x0 = kPad + kInset;

        // ---- 头部 ----
        fillRoundRect(g, Gdiplus::RectF(kPad, kPad, kCardW, 48), 8, palette_.background);
        strokeRoundRect(g, Gdiplus::RectF(kPad, kPad, kCardW, 48), 8, palette_.border);
        fillIcon(g, Icon::Calendar, Gdiplus::RectF(kPad + 24, kPad + 16, 16, 16), palette_.svg);
        drawButton(c, unfold_);
        drawButton(c, addBtn_);
        drawButton(c, settingsBtn_);

        // ---- 设置 ----
        if (settingsCard_.h() > 0) {
            c.setClip(Gdiplus::RectF(kPad, settingsY_, kCardW, settingsCard_.h()));
            drawCard(c, settingsY_, settingsCard_.h(), L"设置");
            const float y0 = settingsY_ + 64;
            for (int i = 0; i < 7; ++i) {
                const float ry = y0 + i * kRowPitch;
                fonts.draw(c, kRowTitles[i], FontId::SBold, Gdiplus::RectF(x0, ry, kBodyW, 19), palette_.textB);
                fonts.draw(c, kRowDescriptions[i], FontId::SNormal, Gdiplus::RectF(x0, ry + 21, kBodyW, 19),
                           palette_.textD);
            }
            for (Button *b : {&darkSwitch_, &lockSwitch_, &quitBtn_, &flaticon_, &license_, &github_, &bilibili_,
                              &donation_, &siliconUi_}) {
                drawButton(c, *b);
            }
            c.setClip(whole);
        }

        // ---- 添加新待办 ----
        if (addCard_.h() > 0) {
            c.setClip(Gdiplus::RectF(kPad, addY_, kCardW, addCard_.h()));
            drawCard(c, addY_, addCard_.h(), L"添加新待办");
            fonts.draw(c, L"请输入待办内容", FontId::SBold, Gdiplus::RectF(x0, addY_ + 64, kBodyW, 30),
                       palette_.textB, false, false, true);
            fillRoundRect(g, editRect_, 4, palette_.backgroundDark);
            strokeRoundRect(g, editRect_, 4, palette_.border);
            drawButton(c, confirm_);
            drawButton(c, cancel_);
            c.setClip(whole);
        }

        // ---- 全部待办 ----
        if (todoCard_.h() > 0) {
            const Gdiplus::RectF card(kPad, todoY_, kCardW, todoCard_.h());
            c.setClip(card);
            drawCard(c, todoY_, todoCard_.h(), L"全部待办");
            if (todos_.empty()) {
                fonts.draw(c, L"当前没有待办哦", FontId::SNormal, Gdiplus::RectF(kPad, todoY_, kCardW, 150),
                           palette_.textE, false, true, true);
            }
            float iy = todoY_ + 64;
            const float lineH = fonts.lineHeight(FontId::SNormal);
            for (const auto &item : todos_) {
                const int h = itemHeight(*item);
                // 文字宽 292，超出条目（宽 340）右边界的部分被裁掉，与 Qt 版一致
                Gdiplus::RectF itemClip(x0, iy, kBodyW, static_cast<float>(h));
                Gdiplus::RectF::Intersect(itemClip, itemClip, card);
                c.setClip(itemClip);
                fonts.draw(c, item->text, FontId::SNormal,
                           Gdiplus::RectF(x0 + kTodoTextX, iy + 5.5f, kTodoTextW, item->lines * lineH + 1),
                           palette_.textB, true);
                c.setClip(card);
                drawButton(c, item->check);
                iy += h + 8;
            }
            drawButton(c, completeAll_);
            c.setClip(whole);
        }
        g.Flush(Gdiplus::FlushIntentionSync);
    }

    POINT dst{static_cast<LONG>(pos_.cur[0]), static_cast<LONG>(pos_.cur[1])};
    SIZE size{surface_.width(), surface_.height()};
    POINT src{0, 0};
    BLENDFUNCTION blend{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    UpdateLayeredWindow(hwnd_, nullptr, &dst, &size, surface_.dc(), &src, 0, &blend, ULW_ALPHA);
    updateEditPopup();
}

// ===========================================================================
//  帧循环：只在有动画（或提示窗可见）时运行
// ===========================================================================
void App::requestFrames()
{
    if (!timerOn_ && hwnd_ != nullptr) {
        SetTimer(hwnd_, kTimerId, 15, nullptr);
        timerOn_ = true;
    }
}

void App::onFrame()
{
    for (Button *b : buttons()) {
        b->step();
    }
    settingsCard_.height.step();
    addCard_.height.step();
    todoCard_.height.step();

    if (pos_.active()) {
        pos_.step();
        if (!locked_) {
            fixedPos_ = POINT{static_cast<LONG>(pos_.cur[0]), static_cast<LONG>(pos_.cur[1])};
        }
        // 拖动结束（移动动画收敛）后保存位置
        if (!pos_.active() && !locked_ && !dragging_) {
            saveSettings();
        }
    }

    bool active = tooltip_.tick();
    if (mouseInside_ && pressed_ == nullptr && !dragging_) {
        // 面板伸缩时控件会移动到静止的光标下方，同样要更新悬停状态
        const POINT c = cursorLocal();
        updateHover(static_cast<float>(c.x), static_cast<float>(c.y));
    }
    render();

    for (Button *b : buttons()) {
        active = active || b->animating();
    }
    active = active || settingsCard_.height.active() || addCard_.height.active() || todoCard_.height.active()
             || pos_.active();
    if (!active) {
        KillTimer(hwnd_, kTimerId);
        timerOn_ = false;
        // 空闲时把位图收缩到恰好的尺寸
        surface_.shrinkTo(surface_.width(), surface_.height());
    }
}

// ===========================================================================
//  输入
// ===========================================================================
POINT App::cursorLocal() const
{
    POINT c{};
    GetCursorPos(&c);
    return POINT{static_cast<LONG>((c.x - pos_.cur[0]) / scale_), static_cast<LONG>((c.y - pos_.cur[1]) / scale_)};
}

Button *App::hitButton(float x, float y)
{
    for (Button *b : buttons()) {
        if (b->hit(x, y)) {
            return b;
        }
    }
    return nullptr;
}

void App::setHover(Button *b)
{
    if (b == hover_) {
        return;
    }
    if (hover_ != nullptr) {
        hover_->hover.setColorTarget(transparency(palette_.buttonHover, 0.0));
        if (!hover_->hint.empty()) {
            tooltip_.hide();
        }
    }
    hover_ = b;
    if (hover_ != nullptr && hover_->kind != ButtonKind::Switch) {
        hover_->hover.setColorTarget(palette_.buttonHover);
        if (!hover_->hint.empty()) {
            tooltip_.show(hover_->hint);
        }
    }
    requestFrames();
}

void App::updateHover(float x, float y)
{
    setHover(hitButton(x, y));
    checkTodoLeave(x, y, true);
}

void App::checkTodoLeave(float x, float y, bool inside)
{
    const bool now = inside && Gdiplus::RectF(kPad, todoY_, kCardW, todoCard_.h()).Contains(x, y);
    const bool left = insideTodo_ && !now;
    insideTodo_ = now;
    if (left) {
        // 鼠标移出"全部待办"面板：真正删除勾选过的待办（与 Qt 版 leaveEvent 一致）
        removeCheckedTodos();
    }
}

void App::onMouseMove(float x, float y, bool leftDown)
{
    if (!mouseInside_) {
        mouseInside_ = true;
        TRACKMOUSEEVENT tme{sizeof(tme), TME_LEAVE, hwnd_, 0};
        TrackMouseEvent(&tme);
    }
    if (dragging_ && leftDown) {
        POINT c{};
        GetCursorPos(&c);
        moveTo(c.x - anchor_.x, c.y - anchor_.y);
        return;
    }
    if (pressed_ == nullptr && !dragging_) {
        updateHover(x, y);
    }
    if (tooltip_.visible()) {
        requestFrames(); // 提示窗跟随光标
    }
}

void App::onMouseDown(float x, float y)
{
    Button *b = hitButton(x, y);
    SetCapture(hwnd_);
    if (b != nullptr) {
        pressed_ = b;
        return;
    }
    // 按在空白处：开始拖动窗口
    dragging_ = true;
    POINT c{};
    GetCursorPos(&c);
    anchor_ = POINT{c.x - static_cast<LONG>(pos_.cur[0]), c.y - static_cast<LONG>(pos_.cur[1])};
}

void App::onMouseUp(float x, float y)
{
    Button *b = pressed_;
    const bool wasDragging = dragging_;
    pressed_ = nullptr;
    dragging_ = false;
    ReleaseCapture();

    if (b != nullptr && b->hit(x, y)) {
        click(*b);
    }
    if (wasDragging) {
        if (locked_) {
            // 锁定位置时松手弹回原位
            moveTo(fixedPos_.x, fixedPos_.y);
        } else if (!pos_.active()) {
            saveSettings();
        }
    }
    updateHover(x, y);
}

void App::onMouseLeave()
{
    mouseInside_ = false;
    if (pressed_ == nullptr && !dragging_) {
        setHover(nullptr);
    }
    checkTodoLeave(0, 0, false);
}

void App::click(Button &b)
{
    if (b.kind != ButtonKind::Switch) {
        b.flash.setColorNow(palette_.buttonFlash);
        b.flash.setColorTarget(transparency(palette_.buttonFlash, 0.0));
    }
    requestFrames();

    if (b.kind != ButtonKind::Simple) {
        setChecked(b, !b.checked);
        return;
    }

    switch (b.action) {
    case Action::CompleteAll:
        for (auto &item : todos_) {
            setChecked(item->check, true);
        }
        break;
    case Action::Confirm: {
        std::wstring text = takeEditText();
        setChecked(addBtn_, false);
        while (!text.empty() && text.back() == L'\n') {
            text.pop_back();
        }
        text = TodoStore::sanitize(text);
        if (text.find_first_not_of(L" \t\r\n　") == std::wstring::npos) {
            break; // 只有空白字符的内容不算待办
        }
        addTodo(text, true);
        break;
    }
    case Action::Cancel:
        takeEditText();
        setChecked(addBtn_, false);
        break;
    case Action::Quit: quit(); break;
    case Action::Flaticon: openUrl(L"https://flaticon.com/"); break;
    case Action::License: openUrl(L"https://github.com/ChinaIceF/My-TODOs/blob/main/LICENSE"); break;
    case Action::Github: openUrl(L"https://github.com/ChinaIceF"); break;
    case Action::Bilibili: openUrl(L"https://space.bilibili.com/390832893"); break;
    case Action::Donation:
        openUrl(L"https://github.com/ChinaIceF/My-TODOs?tab=readme-ov-file#%E8%B5%9E%E5%8A%A9");
        break;
    case Action::SiliconUI: openUrl(L"https://github.com/ChinaIceF/PyQt-SiliconUI"); break;
    default: break;
    }
}

void App::setChecked(Button &b, bool checked)
{
    if (b.checked == checked) {
        return;
    }
    b.checked = checked;
    onToggled(b);
}

void App::onToggled(Button &b)
{
    requestFrames();
    switch (b.kind) {
    case ButtonKind::Toggle: b.bg.setColorTarget(b.checked ? b.onColor : b.offColor); break;
    case ButtonKind::Switch: b.lever.setTarget(b.checked ? 23 : 3); break;
    default: break;
    }

    switch (b.action) {
    case Action::Unfold: setCardOpen(todoCard_, b.checked, todoCardHeight()); break;
    case Action::Settings: setCardOpen(settingsCard_, b.checked, settingsCardHeight()); break;
    case Action::Add: setCardOpen(addCard_, b.checked, kAddCardH); break;
    case Action::DarkMode:
        dark_ = b.checked;
        applyTheme(true);
        settings_.setBool(L"USE_DARK_MODE", dark_);
        settings_.write();
        break;
    case Action::LockPosition:
        locked_ = b.checked;
        settings_.setBool(L"FIXED_POSITION", locked_);
        settings_.write();
        break;
    default: break;
    }
}

// ===========================================================================
//  业务
// ===========================================================================
void App::setCardOpen(Card &card, bool open, float fullHeight)
{
    card.open = open;
    card.height.setTarget(open ? fullHeight : 0);
    requestFrames();
}

void App::addTodo(const std::wstring &text, bool persist)
{
    auto item = std::make_unique<TodoItem>();
    item->text = text;
    setupButton(item->check, Action::TodoCheck, ButtonKind::CheckBox);
    item->lines = Fonts::instance().wrappedLines(text, FontId::SNormal, kTodoTextW);
    todos_.push_back(std::move(item));

    if (!unfold_.checked) {
        setChecked(unfold_, true); // 新增待办时自动展开列表
    } else if (todoCard_.open) {
        todoCard_.height.setTarget(todoCardHeight());
        requestFrames();
    }
    updateCount();
    if (persist) {
        saveTodos();
    }
}

void App::removeCheckedTodos()
{
    const auto removed = std::remove_if(todos_.begin(), todos_.end(),
                                        [](const std::unique_ptr<TodoItem> &item) { return item->check.checked; });
    if (removed == todos_.end()) {
        return;
    }
    for (auto it = removed; it != todos_.end(); ++it) {
        if (hover_ == &(*it)->check) {
            hover_ = nullptr;
        }
        if (pressed_ == &(*it)->check) {
            pressed_ = nullptr;
        }
    }
    todos_.erase(removed, todos_.end());
    saveTodos(); // 勾选即"完成"，移除后立刻落盘

    if (todoCard_.open) {
        todoCard_.height.setTarget(todoCardHeight());
    }
    updateCount();
    requestFrames();
}

void App::updateCount()
{
    unfold_.text = todos_.empty() ? std::wstring(L"没有待办") : std::to_wstring(todos_.size()) + L"个待办事项";
    unfold_.textWidth = Fonts::instance().textWidth(unfold_.text, unfold_.font);
}

void App::saveTodos()
{
    std::vector<std::wstring> list;
    for (const auto &item : todos_) {
        // 勾选过的条目视为已完成，不再写回
        if (!item->check.checked) {
            list.push_back(item->text);
        }
    }
    store_.setTodos(list);
    store_.write();
}

void App::saveSettings()
{
    const POINT logical = physicalToLogical(fixedPos_);
    settings_.setInt(L"FIXED_POSITION_X", logical.x);
    settings_.setInt(L"FIXED_POSITION_Y", logical.y);
    settings_.write();
}

void App::applyTheme(bool animate)
{
    palette_ = makePalette(dark_);
    struct Group {
        std::vector<Button *> buttons;
        Argb off, on;
    };
    const Group groups[] = {
        {{&unfold_, &addBtn_, &settingsBtn_}, palette_.toggleOffBg, palette_.toggleOnBg},
        {{&completeAll_, &confirm_, &cancel_, &siliconUi_}, 0x00FFFFFF, 0x00FFFFFF},
        {{&quitBtn_, &flaticon_, &license_, &github_, &bilibili_, &donation_},
         palette_.simpleButtonBg,
         palette_.simpleButtonBg},
    };
    for (const Group &group : groups) {
        for (Button *b : group.buttons) {
            b->offColor = group.off;
            b->onColor = group.on;
            const Argb target = b->checked ? b->onColor : b->offColor;
            if (animate) {
                b->bg.setColorTarget(target);
            } else {
                b->bg.setColorNow(target);
            }
        }
    }
    updateEditStyle();
    if (animate) {
        requestFrames();
    }
}

void App::remeasure()
{
    Fonts &fonts = Fonts::instance();
    fonts.setScale(scale_);
    for (Button *b : buttons()) {
        b->textWidth = fonts.textWidth(b->text, b->font);
    }
    for (auto &item : todos_) {
        item->lines = fonts.wrappedLines(item->text, FontId::SNormal, kTodoTextW);
    }
    if (todoCard_.open) {
        todoCard_.height.setNow(todoCardHeight());
    }
}

void App::openUrl(const wchar_t *url)
{
    ShellExecuteW(nullptr, L"open", url, nullptr, nullptr, SW_SHOWNORMAL);
}

void App::quit()
{
    if (quitting_) {
        return;
    }
    // 退出时再保存一次作为兜底；真正的保障是每次改动后的即时保存
    saveTodos();
    saveSettings();
    quitting_ = true;
    removeTrayIcon();
    tooltip_.destroy();
    if (editHost_ != nullptr) {
        DestroyWindow(editHost_);
        editHost_ = nullptr;
    }
    DestroyWindow(hwnd_);
}

// ===========================================================================
//  窗口位置
//
//  options.ini 中保存的是 Qt 的逻辑坐标：每块屏幕的原点保持物理坐标不变，
//  屏幕内的偏移再除以该屏的缩放系数。这里按同样的规则换算，与 Qt 版互通。
// ===========================================================================
void App::moveTo(int x, int y)
{
    pos_.setTarget(x, y);
    requestFrames();
}

POINT App::physicalToLogical(POINT p) const
{
    HMONITOR m = MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi{sizeof(mi)};
    GetMonitorInfoW(m, &mi);
    const float sc = monitorScale(m);
    return POINT{mi.rcMonitor.left + static_cast<LONG>(std::lround((p.x - mi.rcMonitor.left) / sc)),
                 mi.rcMonitor.top + static_cast<LONG>(std::lround((p.y - mi.rcMonitor.top) / sc))};
}

POINT App::logicalToPhysical(int lx, int ly) const
{
    struct Ctx {
        int lx, ly;
        bool found;
        POINT out;
    } ctx{lx, ly, false, {lx, ly}};
    EnumDisplayMonitors(
        nullptr, nullptr,
        [](HMONITOR m, HDC, LPRECT, LPARAM data) -> BOOL {
            auto *c = reinterpret_cast<Ctx *>(data);
            MONITORINFO mi{sizeof(mi)};
            GetMonitorInfoW(m, &mi);
            const float sc = monitorScale(m);
            const RECT &r = mi.rcMonitor;
            const float right = r.left + (r.right - r.left) / sc;
            const float bottom = r.top + (r.bottom - r.top) / sc;
            if (c->lx >= r.left && c->lx < right && c->ly >= r.top && c->ly < bottom) {
                c->out = POINT{r.left + static_cast<LONG>(std::lround((c->lx - r.left) * sc)),
                               r.top + static_cast<LONG>(std::lround((c->ly - r.top) * sc))};
                c->found = true;
                return FALSE;
            }
            return TRUE;
        },
        reinterpret_cast<LPARAM>(&ctx));
    return ctx.out;
}

POINT App::ensureOnScreen(POINT p) const
{
    const float sc = monitorScale(MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST));
    // 窗口四周是阴影留白，真正可见、可拖动的是头部面板
    const RECT header{p.x + static_cast<LONG>(kPad * sc), p.y + static_cast<LONG>(kPad * sc),
                      p.x + static_cast<LONG>((kPad + kCardW) * sc), p.y + static_cast<LONG>((kPad + 48) * sc)};
    struct Ctx {
        RECT header;
        bool ok;
    } ctx{header, false};
    EnumDisplayMonitors(
        nullptr, nullptr,
        [](HMONITOR m, HDC, LPRECT, LPARAM data) -> BOOL {
            auto *c = reinterpret_cast<Ctx *>(data);
            MONITORINFO mi{sizeof(mi)};
            GetMonitorInfoW(m, &mi);
            RECT v{};
            if (IntersectRect(&v, &mi.rcWork, &c->header)) {
                // 头部至少有一半落在某块屏幕的可用区域内，才认为用户还能拿到它
                if ((v.right - v.left) * 2 >= c->header.right - c->header.left
                    && (v.bottom - v.top) * 2 >= c->header.bottom - c->header.top) {
                    c->ok = true;
                    return FALSE;
                }
            }
            return TRUE;
        },
        reinterpret_cast<LPARAM>(&ctx));
    if (ctx.ok) {
        return p;
    }
    // 放到主屏可用区域的右上角
    HMONITOR primary = MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY);
    MONITORINFO mi{sizeof(mi)};
    GetMonitorInfoW(primary, &mi);
    const float psc = monitorScale(primary);
    return POINT{mi.rcWork.right - static_cast<LONG>(500 * psc), mi.rcWork.top};
}

// ===========================================================================
//  输入框：叠放在"添加新待办"面板上的原生 EDIT，支持中文输入法
// ===========================================================================
LRESULT CALLBACK App::editHostProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    auto *app = reinterpret_cast<App *>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (app != nullptr) {
        switch (msg) {
        case WM_CTLCOLOREDIT: {
            const HDC dc = reinterpret_cast<HDC>(wp);
            SetTextColor(dc, composite(app->palette_.textB, app->palette_.backgroundDark));
            SetBkColor(dc, composite(app->palette_.backgroundDark, 0xFF000000));
            return reinterpret_cast<LRESULT>(app->editBrush_);
        }
        case WM_ERASEBKGND: {
            RECT rc;
            GetClientRect(hwnd, &rc);
            FillRect(reinterpret_cast<HDC>(wp), &rc, app->editBrush_);
            return 1;
        }
        case WM_SETFOCUS:
            SetFocus(app->edit_);
            return 0;
        default:
            break;
        }
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

void App::createEdit()
{
    WNDCLASSW wc{};
    wc.lpfnWndProc = &App::editHostProc;
    wc.hInstance = instance_;
    wc.hCursor = LoadCursorW(nullptr, IDC_IBEAM);
    wc.lpszClassName = kEditHostClass;
    RegisterClassW(&wc);

    editHost_ = CreateWindowExW(WS_EX_TOOLWINDOW, kEditHostClass, L"", WS_POPUP | WS_CLIPCHILDREN, 0, 0, 1, 1, hwnd_,
                                nullptr, instance_, nullptr);
    SetWindowLongPtrW(editHost_, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
    edit_ = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN, 0,
                            0, 1, 1, editHost_, nullptr, instance_, nullptr);
    updateEditStyle();
}

void App::updateEditStyle()
{
    if (edit_ == nullptr) {
        return;
    }
    if (editBrush_ != nullptr) {
        DeleteObject(editBrush_);
    }
    editBrush_ = CreateSolidBrush(composite(palette_.backgroundDark, 0xFF000000));

    HFONT font = CreateFontW(-static_cast<int>(std::lround(14 * scale_)), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                             DEFAULT_PITCH, L"Microsoft YaHei");
    SendMessageW(edit_, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
    if (editFont_ != nullptr) {
        DeleteObject(editFont_);
    }
    editFont_ = font;
    editPlaced_ = RECT{};
    InvalidateRect(editHost_, nullptr, TRUE);
    InvalidateRect(edit_, nullptr, TRUE);
}

void App::updateEditPopup()
{
    if (editHost_ == nullptr) {
        return;
    }
    // 只在面板完全展开到能露出整个输入框时显示
    const bool want = visible_ && !quitting_ && addCard_.open
                      && editRect_.Y + editRect_.Height <= addY_ + addCard_.h() - 3;
    if (!want) {
        if (editShown_) {
            ShowWindow(editHost_, SW_HIDE);
            editShown_ = false;
        }
        return;
    }
    const float s = scale_;
    // 覆盖在 1px 边框之内，边框本身由主窗口绘制
    const RECT r{static_cast<LONG>(pos_.cur[0] + std::lround((editRect_.X + 1) * s)),
                 static_cast<LONG>(pos_.cur[1] + std::lround((editRect_.Y + 1) * s)),
                 static_cast<LONG>(pos_.cur[0] + std::lround((editRect_.X + editRect_.Width - 1) * s)),
                 static_cast<LONG>(pos_.cur[1] + std::lround((editRect_.Y + editRect_.Height - 1) * s))};
    if (!editShown_ || !EqualRect(&r, &editPlaced_)) {
        const int w = r.right - r.left;
        const int h = r.bottom - r.top;
        SetWindowPos(editHost_, nullptr, r.left, r.top, w, h, SWP_NOACTIVATE | SWP_NOZORDER | SWP_SHOWWINDOW);
        const int corner = static_cast<int>(std::lround(6 * s));
        SetWindowRgn(editHost_, CreateRoundRectRgn(0, 0, w + 1, h + 1, corner, corner), TRUE);
        // QTextEdit：左右 padding 8 + 文档边距 4，上下文档边距 4
        const int px = static_cast<int>(std::lround(12 * s));
        const int py = static_cast<int>(std::lround(4 * s));
        MoveWindow(edit_, px, py, w - 2 * px, h - 2 * py, TRUE);
        editPlaced_ = r;
        editShown_ = true;
    }
}

std::wstring App::takeEditText()
{
    const int len = GetWindowTextLengthW(edit_);
    std::wstring text(static_cast<size_t>(len) + 1, L'\0');
    GetWindowTextW(edit_, &text[0], len + 1);
    text.resize(len);
    SetWindowTextW(edit_, L"");

    // EDIT 的换行是 \r\n，统一成 \n（与 QTextEdit::toPlainText 一致）
    std::wstring out;
    out.reserve(text.size());
    for (wchar_t ch : text) {
        if (ch != L'\r') {
            out.push_back(ch);
        }
    }
    return out;
}

// ===========================================================================
//  托盘：窗口不在任务栏显示，托盘是唯一的常驻入口
// ===========================================================================
void App::addTrayIcon()
{
    if (trayAdded_ || quitting_) {
        return;
    }
    if (trayIcon_ == nullptr) {
        const int size = GetSystemMetricsForDpi(SM_CXSMICON, GetDpiForWindow(hwnd_));
        Gdiplus::Bitmap bitmap(size, size, PixelFormat32bppARGB);
        {
            Gdiplus::Graphics g(&bitmap);
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
            g.Clear(Gdiplus::Color(0, 0, 0, 0));
            fillIcon(g, Icon::Calendar, Gdiplus::RectF(0, 0, static_cast<float>(size), static_cast<float>(size)),
                     0xFF0F85D3);
        }
        bitmap.GetHICON(&trayIcon_);
    }
    NOTIFYICONDATAW nid{};
    nid.cbSize = sizeof(nid);
    nid.hWnd = hwnd_;
    nid.uID = 1;
    nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    nid.uCallbackMessage = kTrayMessage;
    nid.hIcon = trayIcon_;
    wcscpy_s(nid.szTip, L"My-TODOs");
    trayAdded_ = Shell_NotifyIconW(NIM_ADD, &nid) != FALSE;
}

void App::removeTrayIcon()
{
    if (trayAdded_) {
        NOTIFYICONDATAW nid{};
        nid.cbSize = sizeof(nid);
        nid.hWnd = hwnd_;
        nid.uID = 1;
        Shell_NotifyIconW(NIM_DELETE, &nid);
        trayAdded_ = false;
    }
    if (trayIcon_ != nullptr) {
        DestroyIcon(trayIcon_);
        trayIcon_ = nullptr;
    }
}

void App::showHeaderMenu()
{
    POINT pt{};
    GetCursorPos(&pt);
    HMENU menu = CreatePopupMenu();
    AppendMenuW(menu, MF_STRING, 1, L"隐藏到托盘");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, 2, L"退出程序");
    SetForegroundWindow(hwnd_);
    const int cmd = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd_, nullptr);
    PostMessageW(hwnd_, WM_NULL, 0, 0);
    DestroyMenu(menu);
    if (cmd == 1) {
        toggleVisible();
    } else if (cmd == 2) {
        quit();
    }
}

void App::showTrayMenu()
{
    POINT pt{};
    GetCursorPos(&pt);
    HMENU menu = CreatePopupMenu();
    AppendMenuW(menu, MF_STRING, 1, visible_ ? L"隐藏窗口" : L"显示窗口");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, 2, L"退出程序");
    SetForegroundWindow(hwnd_);
    const int cmd = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd_, nullptr);
    PostMessageW(hwnd_, WM_NULL, 0, 0);
    DestroyMenu(menu);
    if (cmd == 1) {
        toggleVisible();
    } else if (cmd == 2) {
        quit();
    }
}

void App::toggleVisible()
{
    visible_ = !visible_;
    if (visible_) {
        ShowWindow(hwnd_, SW_SHOW);
        SetForegroundWindow(hwnd_);
        render();
    } else {
        setHover(nullptr);
        ShowWindow(hwnd_, SW_HIDE);
        updateEditPopup();
    }
}

} // namespace todo
