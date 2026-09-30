#include "theme.h"

namespace todo {

Argb transparency(Argb c, double factor)
{
    const auto a = static_cast<Argb>(((c >> 24) & 0xFF) * factor);
    return (a << 24) | (c & 0x00FFFFFF);
}

Palette makePalette(bool dark)
{
    Palette p{};
    if (dark) {
        // ---------- 深色主题 ----------
        p.theme = 0xFFE1D9E8;
        p.panelTheme = 0xFF0F85D3;
        p.background = 0xFF252229;
        p.backgroundDark = 0xFF1C191F; // INTERFACE_BG_A
        p.border = 0xFF3B373F;
        p.tooltipBg = 0xEF413A47;
        p.svg = p.theme;
        p.icon = 0xFFE1D9E8;
        p.transitionA = 0xFF52389A;
        p.transitionB = 0xFF9C4E8B;
        p.textA = 0xFFFFFFFF;
        p.textB = 0xFFE1D9E8;
        p.textC = transparency(p.theme, 0.75);
        p.textD = transparency(p.theme, 0.6);
        p.textE = transparency(p.theme, 0.5);
        p.switchDeactivate = 0xFFD2D2D2;
        p.switchActivate = 0xFF100912;
        p.buttonHover = 0x10FFFFFF;
        p.buttonFlash = 0x20FFFFFF;
        p.simpleButtonBg = transparency(p.theme, 0.1);
    } else {
        // ---------- 亮色主题 ----------
        p.theme = 0xFF0F85D3;
        p.panelTheme = 0xFF0F85D3;
        p.background = 0xFFF3F3F3;
        p.backgroundDark = 0xFFE8E8E8;
        p.border = 0xFFD0D0D0;
        p.tooltipBg = 0xFFF3F3F3;
        p.svg = p.theme;
        p.icon = 0xFF0F85D3;
        p.transitionA = 0xFF2ABED8;
        p.transitionB = 0xFF2AD98E;
        p.textA = 0xFF1F1F2F;
        p.textB = transparency(p.textA, 0.85);
        p.textC = transparency(p.textA, 0.75);
        p.textD = transparency(p.textA, 0.6);
        p.textE = transparency(p.textA, 0.5);
        p.switchDeactivate = 0xFFBEC1C7;
        p.switchActivate = 0xFFF3F3F3;
        p.buttonHover = transparency(p.theme, 0.0625);
        p.buttonFlash = transparency(p.theme, 0.43);
        p.simpleButtonBg = transparency(p.theme, 0.6);
    }
    p.toggleOffBg = transparency(p.theme, 0.0);
    p.toggleOnBg = transparency(p.theme, 0.1);
    return p;
}

} // namespace todo
