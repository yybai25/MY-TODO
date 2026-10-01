// ============================================================================
//  app.h
//
//  主窗口。对应 Qt 版 ui.h/ui.cpp 中的 TODOApplication 及其各面板：
//
//    头部面板      日历图标 + "N个待办事项"（折叠/展开列表）+ 已完成 + 添加 + 设置
//    设置面板      深色模式 / 锁定位置
//    添加新待办    输入框 + 确认 / 取消
//    全部待办      复选框 + 文字；勾选后鼠标移出面板即移入"已完成"；"全部完成"
//    已完成        最近完成的待办（默认保留 365 天），可恢复为待办或删除；滚轮滚动
//
//  右键待办条目可修改其内容：复用"添加新待办"面板，标题改为"修改待办"。
//
//  整个窗口是一个分层窗口（WS_EX_LAYERED），所有内容用 GDI+ 画进一块预乘 alpha
//  的位图，再用 UpdateLayeredWindow 提交——没有任何子控件。唯一的例外是输入框：
//  为了原生的中文输入法与编辑体验，它是一个叠放在面板上方的 EDIT 弹出窗口。
//
//  坐标约定：布局与绘制使用逻辑像素（与 Qt 版源码中的数字一一对应），
//  窗口位置、阴影与位图使用物理像素，二者之间差一个 DPI 缩放系数。
// ============================================================================

#pragma once

#include "anim.h"
#include "backdrop.h"
#include "confirm.h"
#include "gfx.h"
#include "icons.h"
#include "storage.h"
#include "theme.h"
#include "tooltip.h"

namespace todo {

enum class Action {
    None,
    Unfold,
    Settings,
    Add,
    Done,
    CompleteAll,
    Confirm,
    Cancel,
    DarkMode,
    LockPosition,
    TodoCheck,
    Restore,
    DeleteDone,
    ClearDone,
};

enum class ButtonKind {
    Toggle,   ///< SiToggleButton：可切换，背景色随状态缓动
    Simple,   ///< SiSimpleButton：不可切换
    CheckBox, ///< SiCheckBox 的方框
    Switch,   ///< SiSwitch：拉杆开关
};

struct Button
{
    Action action = Action::None;
    ButtonKind kind = ButtonKind::Simple;

    Gdiplus::RectF rect;  ///< 逻辑坐标（窗口内）
    Gdiplus::RectF clip;  ///< 所在面板的可见区域
    bool visible = false; ///< 本帧是否参与绘制与命中测试

    bool checked = false;
    Argb offColor = 0x00FFFFFF;
    Argb onColor = 0x00FFFFFF;

    ExpAnim bg = colorAnim();
    ExpAnim hover = colorAnim(step::BUTTON_OVERLAY_FACTOR, step::BUTTON_OVERLAY_BIAS);
    ExpAnim flash = colorAnim(step::BUTTON_OVERLAY_FACTOR, step::BUTTON_OVERLAY_BIAS);
    ExpAnim lever{1, step::SWITCH_FACTOR, step::WIDGET_BIAS}; ///< 开关拉杆的 x（3 ~ 23）

    std::wstring text;
    FontId font = FontId::SBold;
    float textWidth = 0;
    Icon icon = Icon::None;
    std::wstring hint;

    bool hit(float x, float y) const
    {
        return visible && rect.Contains(x, y) && clip.Contains(x, y);
    }
    bool animating() const { return bg.active() || hover.active() || flash.active() || lever.active(); }
    void step()
    {
        bg.step();
        hover.step();
        flash.step();
        lever.step();
    }
};

struct TodoItem
{
    std::wstring text;
    Button check;
    int lines = 1;
    Gdiplus::RectF row; ///< 整行区域（逻辑坐标），用于右键命中
};

struct DoneItem
{
    std::wstring text;
    int64_t time = 0;
    std::wstring when; ///< 显示用的完成时间
    Button restore;
    Button remove;
    int lines = 1;
};

struct Card
{
    ExpAnim height{1, step::WIDGET_FACTOR, step::WIDGET_BIAS};
    bool open = false;
    Backdrop backdrop; ///< 磨砂底板（仅在启用磨砂时创建）

    float h() const { return static_cast<float>(height.cur[0]); }
    float placeholder() const { return open ? 12.0f : 0.0f; }
};

class App
{
public:
    App();
    bool init(HINSTANCE instance);
    int run();

private:
    static LRESULT CALLBACK wndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    static LRESULT CALLBACK editHostProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    LRESULT handle(UINT msg, WPARAM wp, LPARAM lp);

    // ---- 布局与绘制 ----
    void layout();
    void render();
    void drawCard(Canvas &c, float y, float h, const wchar_t *title) const;
    void chooseDirection();      ///< 头部下方放不下时改为向上展开
    POINT windowOrigin() const;  ///< 窗口左上角（物理像素）
    Gdiplus::RectF headerRect() const;
    void updateBackdrops();      ///< 让磨砂底板跟随各面板的位置与尺寸
    void restackBackdrops();     ///< 主窗口层级变化后，把底板放回它的正下方
    void ensureBackdrops();      ///< 按当前是否启用磨砂创建或销毁底板
    void refreshSystemStyle();   ///< 系统强调色 / 透明效果设置变化
    void drawButton(Canvas &c, const Button &b) const;
    std::vector<Button *> buttons();
    float windowHeight() const;
    float todoCardHeight() const;
    int itemHeight(const TodoItem &item) const;
    int doneItemHeight(const DoneItem &item) const;
    float doneContentHeight() const;
    float doneBodyHeight() const;
    float doneCardHeight() const;
    float doneMaxScroll() const;

    // ---- 帧循环 ----
    void requestFrames();
    void onFrame();

    // ---- 输入 ----
    POINT cursorLocal() const; ///< 光标在窗口内的逻辑坐标
    Button *hitButton(float x, float y);
    void updateHover(float x, float y);
    void setHover(Button *b);
    void onMouseMove(float x, float y, bool leftDown);
    void onMouseDown(float x, float y);
    void onMouseUp(float x, float y);
    void onMouseLeave();
    void checkTodoLeave(float x, float y, bool inside);
    void click(Button &b);
    void setChecked(Button &b, bool checked);
    void onToggled(Button &b);

    // ---- 业务 ----
    void setCardOpen(Card &card, bool open, float fullHeight);
    void addTodo(const std::wstring &text, bool persist);
    void removeCheckedTodos();
    void loadDone();
    void restoreDone(const Button &b);
    void deleteDone(int64_t time, const std::wstring &text);
    void clearDone();
    /// 弹出确认框（水平居中于面板、垂直对准光标），确认返回 true。
    /// 弹窗期间主窗口照常处理消息，列表可能被重建，调用前不要持有条目或按钮的引用
    bool confirm(const ConfirmText &text);
    int doneIndexOf(const Button &b) const;
    void pruneDone();
    void onDoneChanged();
    void scrollDone(float delta);
    void saveDone();
    void updateCount();
    void saveTodos();
    void saveSettings();
    void applyTheme(bool animate);
    void remeasure();
    void quit();

    // ---- 窗口位置 ----
    void moveTo(int x, int y);
    POINT logicalToPhysical(int lx, int ly) const;
    POINT physicalToLogical(POINT p) const;
    POINT ensureOnScreen(POINT p) const;
    /// 让头部面板完整落在 probe 所在屏幕的工作区内（不压住任务栏）
    POINT clampHeader(POINT p, POINT probe) const;

    // ---- 输入框 ----
    void createEdit();
    void updateEditPopup();
    void updateEditStyle();
    std::wstring takeEditText();

    // ---- 托盘 ----
    void addTrayIcon();
    void removeTrayIcon();
    void showTrayMenu();
    void showHeaderMenu(); ///< 头部右键菜单：隐藏到托盘 / 退出程序
    void showTodoMenu(TodoItem &item); ///< 待办右键菜单：修改
    void beginEdit(TodoItem &item);
    void endEdit();
    void toggleVisible();

    HINSTANCE instance_ = nullptr;
    HWND hwnd_ = nullptr;
    float scale_ = 1.0f;
    bool visible_ = true;

    Settings settings_;
    TodoStore store_;
    DoneStore doneStore_;
    int keepDays_ = 365;
    bool dark_ = false;
    bool locked_ = false;
    bool acrylic_ = false;
    Palette palette_{};

    Surface surface_;
    Tooltip tooltip_;

    // 面板
    Backdrop headerBackdrop_;
    Card settingsCard_;
    Card addCard_;
    Card todoCard_;
    Card doneCard_;

    // 按钮
    Button unfold_, settingsBtn_, addBtn_, doneBtn_;
    Button completeAll_, confirm_, cancel_, clearDone_;
    Button darkSwitch_, lockSwitch_;
    std::vector<std::unique_ptr<TodoItem>> todos_;
    std::vector<std::unique_ptr<DoneItem>> done_; ///< 最新完成的在前

    // 布局结果（逻辑坐标）
    float settingsY_ = 0, addY_ = 0, todoY_ = 0, doneY_ = 0;
    float headerTop_ = 48; ///< 头部面板在窗口内的 y；向上展开时面板都在它上方
    bool up_ = false;      ///< 是否向上展开
    ExpAnim doneScroll_{1, step::WIDGET_FACTOR, step::WIDGET_BIAS}; ///< 已完成列表的滚动偏移
    Gdiplus::RectF editRect_;

    // 交互状态
    Button *hover_ = nullptr;
    Button *pressed_ = nullptr;
    bool dragging_ = false;
    POINT anchor_{};       ///< 拖动时光标相对窗口左上角的偏移（物理像素）
    bool mouseInside_ = false;
    bool insideTodo_ = false;

    // 窗口位置（物理像素）
    ExpAnim pos_{2, step::WIDGET_FACTOR, step::WIDGET_BIAS};
    POINT fixedPos_{};

    bool timerOn_ = false;
    bool quitting_ = false;

    // 输入框弹窗
    HWND editHost_ = nullptr;
    HWND edit_ = nullptr;
    HFONT editFont_ = nullptr;
    HBRUSH editBrush_ = nullptr;
    RECT editPlaced_{};
    bool editShown_ = false;
    bool editFocused_ = false;
    bool focusEditPending_ = false; ///< 输入框显示出来后把焦点交给它
    TodoItem *editing_ = nullptr;   ///< 正在修改的待办；为空时面板用于添加新待办

    // 托盘
    UINT taskbarCreatedMsg_ = 0;
    HICON trayIcon_ = nullptr;
    bool trayAdded_ = false;
};

} // namespace todo
