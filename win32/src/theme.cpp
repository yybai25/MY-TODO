#include "theme.h"

namespace todo {

Argb transparency(Argb c, double factor)
{
    const auto a = static_cast<Argb>(((c >> 24) & 0xFF) * factor);
    return (a << 24) | (c & 0x00FFFFFF);
}

Palette makePalette(bool dark, bool acrylic, Argb accent)
{
    Palette p{};
    p.dark = dark;
    p.acrylic = acrylic;
    p.accent = accent;
    if (dark) {
        p.onAccent = 0xFF000000;
        p.card = acrylic ? 0x0DFFFFFF : 0xFF2C2C2C;
        p.cardStroke = 0x1FFFFFFF;
        p.text1 = 0xFFFFFFFF;
        p.text2 = 0xC5FFFFFF;
        p.text3 = 0x87FFFFFF;
        p.text4 = 0x5DFFFFFF;
        p.subtleHover = 0x0FFFFFFF;
        p.subtlePressed = 0x0AFFFFFF;
        p.subtleSelected = 0x15FFFFFF;
        p.controlFill = 0x19000000;
        p.controlStroke = 0x8BFFFFFF;
        p.input = 0xFF1F1F1F;
        p.inputStroke = 0x12FFFFFF;
        p.inputBottom = 0x8BFFFFFF;
        p.buttonFill = 0x0FFFFFFF;
        p.buttonStroke = 0x12FFFFFF;
        p.tooltip = 0xFF2C2C2C;
        p.tooltipStroke = 0x33000000;
        p.divider = 0x15FFFFFF;
    } else {
        p.onAccent = 0xFFFFFFFF;
        p.card = acrylic ? 0x80FFFFFF : 0xFFF9F9F9;
        p.cardStroke = 0x1F000000;
        p.text1 = 0xE4000000;
        p.text2 = 0x9E000000;
        p.text3 = 0x72000000;
        p.text4 = 0x5C000000;
        p.subtleHover = 0x09000000;
        p.subtlePressed = 0x06000000;
        p.subtleSelected = 0x0F000000;
        p.controlFill = 0x06000000;
        p.controlStroke = 0x72000000;
        p.input = 0xFFFFFFFF;
        p.inputStroke = 0x0F000000;
        p.inputBottom = 0x72000000;
        p.buttonFill = 0xB3FFFFFF;
        p.buttonStroke = 0x1A000000;
        p.tooltip = 0xFFF9F9F9;
        p.tooltipStroke = 0x0F000000;
        p.divider = 0x14000000;
    }
    return p;
}

} // namespace todo
