// ============================================================================
//  backdrop.h
//
//  Acrylic 磨砂底板：一块只负责"磨砂"的无内容弹出窗口，由 DWM 绘制系统背景
//  （DWMSBT_TRANSIENTWINDOW）并裁成 Win 11 圆角，放在内容窗口的正下方。
//
//  内容（文字、控件、阴影）仍然画在分层窗口里，卡片底色是半透明的，
//  透过它看到的就是底板的磨砂效果。这样既得到每块面板各自的磨砂与圆角，
//  又不必改动绘制、命中测试与输入逻辑。
//
//  DWM 只在窗口处于"激活"状态时绘制磨砂，否则退回纯色；底板从不真正激活，
//  因此创建后手动把非客户区设为激活态，并拦截之后的 WM_NCACTIVATE(FALSE)。
// ============================================================================

#pragma once

#include "common.h"

namespace todo {

class Backdrop
{
public:
    ~Backdrop() { destroy(); }

    bool create(HINSTANCE instance, bool topmost);
    void destroy();

    void setDark(bool dark);

    /// 放到 rect（物理像素）处、紧贴在 above 的下方；rect 为空时隐藏
    void place(const RECT &rect, HWND above);
    void hide();

    HWND hwnd() const { return hwnd_; }

private:
    static LRESULT CALLBACK proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

    HWND hwnd_ = nullptr;
    RECT placed_{};
    bool shown_ = false;
};

} // namespace todo
