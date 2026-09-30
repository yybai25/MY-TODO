// ============================================================================
//  theme.h
//
//  深浅两套配色。数值与 Qt 版 app/theme.cpp 的 loadColors() 完全一致，
//  其中 transparency() 与 Qt 版 Color::transparency 一样把 alpha 乘以系数后截断取整。
// ============================================================================

#pragma once

#include "common.h"

namespace todo {

struct Palette
{
    Argb theme;               ///< THEME
    Argb panelTheme;          ///< PANEL_THEME：卡片底部色条与标题指示条
    Argb background;          ///< BACKGROUND_COLOR
    Argb backgroundDark;      ///< BACKGROUND_DARK_COLOR：输入框底色
    Argb border;              ///< BORDER_COLOR
    Argb tooltipBg;           ///< TOOLTIP_BG
    Argb svg;                 ///< SVG_A：头部日历图标
    Argb icon;                ///< 图标字典的填充色
    Argb transitionA;         ///< THEME_TRANSITION_A：开关渐变起点
    Argb transitionB;         ///< THEME_TRANSITION_B：开关渐变终点
    Argb textA, textB, textC, textD, textE;
    Argb switchDeactivate;
    Argb switchActivate;
    Argb buttonHover;
    Argb buttonFlash;
    Argb simpleButtonBg;
    Argb toggleOffBg;
    Argb toggleOnBg;
};

/// 把 alpha 乘以系数（与 Qt 版 Color::transparency 一致）
Argb transparency(Argb c, double factor);

Palette makePalette(bool dark);

} // namespace todo
