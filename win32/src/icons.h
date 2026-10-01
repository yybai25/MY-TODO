// ============================================================================
//  icons.h
//
//  本应用用到的 8 个图标（5 个 FlatIcon 图标 + 头部内联的日历图标 + 2 个同风格的手绘图标）。
//
//  Qt 版用 QtSvg 渲染 SVG 文本；这里不引入任何 SVG 库，而是直接解析图标里的
//  path 数据（M/L/H/V/C/S/Q/T/A/Z 及其相对形式）与 rect 元素，
//  构造成 GDI+ 的 GraphicsPath，按非零环绕规则填充——与 SVG 默认 fill-rule 一致。
// ============================================================================

#pragma once

#include "common.h"

namespace todo {

enum class Icon {
    AppsAdd,    ///< fi-rr-apps-add：添加新待办
    Check,      ///< fi-rr-check：确认 / 复选框对勾
    Cross,      ///< fi-rr-cross：取消
    ListCheck,  ///< fi-rr-list-check：全部完成
    MenuBurger, ///< fi-rr-menu-burger：设置
    Calendar,   ///< 头部日历图标
    Clock,      ///< 已完成记录（本版新增，按 fi-rr 风格手绘：2px 线宽、圆头）
    Undo,       ///< 恢复为待办（同上）
    None,
};

/// 在 dest 区域内（viewBox 0 0 24 24 等比缩放）以指定颜色填充图标
void fillIcon(Gdiplus::Graphics &g, Icon icon, const Gdiplus::RectF &dest, Argb color);

} // namespace todo
