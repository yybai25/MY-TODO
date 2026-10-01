// ============================================================================
//  theme.h
//
//  Windows 11（Fluent）配色。数值取自 WinUI 的主题资源
//  （TextFillColor* / SubtleFillColor* / ControlStrongStrokeColor* 等）。
//
//  有磨砂时卡片底色是叠在 Acrylic 上的一层半透明色；没有磨砂时（Windows 10、
//  关闭了透明效果）退回到 Win 11 的不透明回退色。强调色跟随系统设置。
// ============================================================================

#pragma once

#include "common.h"

namespace todo {

struct Palette
{
    bool dark = false;
    bool acrylic = false;

    Argb accent;   ///< 强调色：复选框、开关、输入框焦点线、头部日历图标
    Argb onAccent; ///< 强调色上的文字 / 图标

    Argb card;       ///< 卡片底色（磨砂时半透明）
    Argb cardStroke; ///< 卡片 1px 描边

    Argb text1, text2, text3, text4; ///< 主要 / 次要 / 第三级 / 禁用文字

    Argb subtleHover;    ///< 透明按钮悬停
    Argb subtlePressed;  ///< 透明按钮按下
    Argb subtleSelected; ///< 头部切换按钮处于选中状态

    Argb controlFill;   ///< 复选框、开关未选中时的底色
    Argb controlStroke; ///< 复选框、开关未选中时的描边与拉杆

    Argb input;       ///< 输入框底色（不透明，原生 EDIT 只接受不透明颜色）
    Argb inputStroke; ///< 输入框描边
    Argb inputBottom; ///< 输入框未聚焦时的底边

    Argb buttonFill;   ///< 标准按钮（弹窗里的"取消"）底色
    Argb buttonStroke; ///< 标准按钮描边

    Argb tooltip, tooltipStroke;
    Argb divider;
};

/// 把 alpha 乘以系数
Argb transparency(Argb c, double factor);

Palette makePalette(bool dark, bool acrylic, Argb accent);

} // namespace todo
