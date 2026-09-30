// ============================================================================
//  tooltip.h
//
//  跟随光标的工具提示窗口，对应 Qt 版 siui::ToolTipWindow：
//
//    * 淡入淡出（透明度指数动画）、尺寸随文字缓动变化、文字变化时白色闪光；
//    * 位置跟随光标（光标右上方），带缓动；
//    * 置顶、不接受鼠标输入、不抢焦点。
//
//  与 Qt 版不同的是：完全隐藏后销毁像素缓冲并停止跟随，空闲时不占 CPU。
// ============================================================================

#pragma once

#include "anim.h"
#include "gfx.h"
#include "theme.h"

namespace todo {

class Tooltip
{
public:
    bool create(HINSTANCE instance);
    void destroy();

    void setPalette(const Palette *palette) { palette_ = palette; }

    /// 显示并设置文字（文字变化时闪光）
    void show(const std::wstring &text);
    /// 淡出
    void hide();

    /// 推进一帧。返回 true 表示仍需要后续帧
    bool tick();

    /// 是否可见（可见时光标移动需要驱动它跟随）
    bool visible() const { return !hidden_; }

private:
    void render();
    POINT followTarget() const;
    float scale() const;

    HWND hwnd_ = nullptr;
    const Palette *palette_ = nullptr;
    Surface surface_;

    ExpAnim opacity_{1, step::WIDGET_FACTOR, step::OPACITY_BIAS};
    ExpAnim pos_{2, step::WIDGET_FACTOR, step::WIDGET_BIAS};  ///< 物理像素
    ExpAnim size_{2, step::WIDGET_FACTOR, step::WIDGET_BIAS}; ///< 逻辑像素，含四周 8px 边距
    ExpAnim flash_ = colorAnim();

    std::wstring text_;
    float labelW_ = 16;
    float labelH_ = 35;
    bool hidden_ = true;
};

} // namespace todo
