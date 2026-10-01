// ============================================================================
//  icons.h
//
//  图标有两套来源：
//
//    * Windows 11：系统自带的 Segoe Fluent Icons 字体，与系统界面的图标完全一致；
//    * 其他系统：回退到 SVG 路径（5 个 FlatIcon 图标 + 日历 + 2 个同风格的手绘图标），
//      没有对应 SVG 的图标（菜单项图标）在回退时不绘制。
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
    Delete,     ///< 删除记录（SVG 回退为 Cross）
    Edit,       ///< 菜单：修改（仅 Fluent）
    Hide,       ///< 菜单：隐藏（仅 Fluent）
    Show,       ///< 菜单：显示（仅 Fluent）
    Power,      ///< 菜单：退出（仅 Fluent）
    None,
};

/// 在 dest 区域内（viewBox 0 0 24 24 等比缩放）以指定颜色填充 SVG 图标
void fillIcon(Gdiplus::Graphics &g, Icon icon, const Gdiplus::RectF &dest, Argb color);

struct Canvas;

/// 在 dest（正方形，逻辑坐标）内居中绘制图标：有 Fluent 图标字体时用字形，否则用 SVG。
/// dest 边长 <= 12 时使用 12px 的字形
void drawIcon(Canvas &c, Icon icon, const Gdiplus::RectF &dest, Argb color);

/// 当前图标在 SVG 回退下是否有图形（菜单据此决定是否留出图标位）
bool iconAvailable(Icon icon);

} // namespace todo
