#include "icons.h"

#include "gfx.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

namespace todo {

namespace {

// ---------------------------------------------------------------------------
//  图标数据：取自原版 icons.dat（与 Qt 版 icon_library.gen.h 相同），viewBox 均为 24x24
// ---------------------------------------------------------------------------
const char *const kAppsAdd[] = {
    "M7,0H4A4,4,0,0,0,0,4V7a4,4,0,0,0,4,4H7a4,4,0,0,0,4-4V4A4,4,0,0,0,7,0ZM9,7A2,2,0,0,1,7,9H4A2,2,0,0,1,2,7V4A2,"
    "2,0,0,1,4,2H7A2,2,0,0,1,9,4Z",
    "M7,13H4a4,4,0,0,0-4,4v3a4,4,0,0,0,4,4H7a4,4,0,0,0,4-4V17A4,4,0,0,0,7,13Zm2,7a2,2,0,0,1-2,2H4a2,2,0,0,1-2-2V17a2,"
    "2,0,0,1,2-2H7a2,2,0,0,1,2,2Z",
    "M20,13H17a4,4,0,0,0-4,4v3a4,4,0,0,0,4,4h3a4,4,0,0,0,4-4V17A4,4,0,0,0,20,13Zm2,7a2,2,0,0,1-2,2H17a2,2,0,0,1-2-2V17a2,"
    "2,0,0,1,2-2h3a2,2,0,0,1,2,2Z",
    "M14,7h3v3a1,1,0,0,0,2,0V7h3a1,1,0,0,0,0-2H19V2a1,1,0,0,0-2,0V5H14a1,1,0,0,0,0,2Z",
};

const char *const kCheck[] = {
    "M22.319,4.431,8.5,18.249a1,1,0,0,1-1.417,0L1.739,12.9a1,1,0,0,0-1.417,0h0a1,1,0,0,0,0,1.417l5.346,5.345a3.008,"
    "3.008,0,0,0,4.25,0L23.736,5.847a1,1,0,0,0,0-1.416h0A1,1,0,0,0,22.319,4.431Z",
};

const char *const kCross[] = {
    "M23.707.293h0a1,1,0,0,0-1.414,0L12,10.586,1.707.293a1,1,0,0,0-1.414,0h0a1,1,0,0,0,0,1.414L10.586,12,.293,22.293a1,"
    "1,0,0,0,0,1.414h0a1,1,0,0,0,1.414,0L12,13.414,22.293,23.707a1,1,0,0,0,1.414,0h0a1,1,0,0,0,0-1.414L13.414,12,23.707,"
    "1.707A1,1,0,0,0,23.707.293Z",
};

const char *const kListCheck[] = {
    "m4 6a2.982 2.982 0 0 1 -2.122-.879l-1.544-1.374a1 1 0 0 1 1.332-1.494l1.585 1.414a1 1 0 0 0 1.456.04l3.604-3.431a1 "
    "1 0 0 1 1.378 1.448l-3.589 3.414a2.964 2.964 0 0 1 -2.1.862zm20-2a1 1 0 0 0 -1-1h-10a1 1 0 0 0 0 2h10a1 1 0 0 0 "
    "1-1zm-17.9 9.138 3.589-3.414a1 1 0 1 0 -1.378-1.448l-3.6 3.431a1.023 1.023 0 0 1 -1.414 0l-1.59-1.585a1 1 0 0 0 "
    "-1.414 1.414l1.585 1.585a3 3 0 0 0 4.226.017zm17.9-1.138a1 1 0 0 0 -1-1h-10a1 1 0 0 0 0 2h10a1 1 0 0 0 1-1zm-17.9 "
    "9.138 3.585-3.414a1 1 0 1 0 -1.378-1.448l-3.6 3.431a1 1 0 0 1 -1.456-.04l-1.585-1.414a1 1 0 0 0 -1.332 1.494l1.544 "
    "1.374a3 3 0 0 0 4.226.017zm17.9-1.138a1 1 0 0 0 -1-1h-10a1 1 0 0 0 0 2h10a1 1 0 0 0 1-1z",
};

/// fi-rr-menu-burger 由三个 rect 组成：x=0 宽 24 高 2 圆角 1
const char *const kMenuBurger[] = {
    "M1,11H23A1,1,0,0,1,23,13H1A1,1,0,0,1,1,11Z",
    "M1,4H23A1,1,0,0,1,23,6H1A1,1,0,0,1,1,4Z",
    "M1,18H23A1,1,0,0,1,23,20H1A1,1,0,0,1,1,18Z",
};

const char *const kCalendar[] = {
    "M0,8v-1C0,4.243,2.243,2,5,2h1V1c0-.552,.447-1,1-1s1,.448,1,1v1h8V1c0-.552,.447-1,1-1s1,.448,1,1v1h1c2.757,0,5,"
    "2.243,5,5v1H0Zm24,2v9c0,2.757-2.243,5-5,5H5c-2.757,0-5-2.243-5-5V10H24Zm-6.168,3.152c-.384-.397-1.016-.409-1.414-"
    ".026l-4.754,4.582c-.376,.376-1.007,.404-1.439-.026l-2.278-2.117c-.403-.375-1.035-.354-1.413,.052-.376,.404-.353,"
    "1.037,.052,1.413l2.252,2.092c.566,.567,1.32,.879,2.121,.879s1.556-.312,2.108-.866l4.74-4.568c.397-.383,.409-1.017,"
    ".025-1.414Z",
};

/// 时钟：外圈与内圈反向环绕形成 2px 圆环，再加两根圆头指针
const char *const kClock[] = {
    "M12,0A12,12,0,1,0,24,12,12.013,12.013,0,0,0,12,0Zm0,22A10,10,0,1,1,22,12,10.011,10.011,0,0,1,12,22Z",
    "M12,6a1,1,0,0,0-1,1v5a1,1,0,0,0,.293.707l3,3a1,1,0,0,0,1.414-1.414L13,11.586V7A1,1,0,0,0,12,6Z",
};

/// 撤销箭头：左侧圆头尖角 + 向右再绕回的 U 形箭身（两段同向环绕，叠加处仍为实心）
const char *const kUndo[] = {
    "M5.293,1.293l-5,5a1,1,0,0,0,0,1.414l5,5a1,1,0,0,0,1.414-1.414L2.414,7,6.707,2.707A1,1,0,0,0,5.293,1.293Z",
    "M2,8H15a5.5,5.5,0,0,1,0,11H8a1,1,0,0,0,0,2H15a7.5,7.5,0,0,0,0-15H2Z",
};

// ---------------------------------------------------------------------------
//  SVG path 数据解析
// ---------------------------------------------------------------------------
class PathParser
{
public:
    PathParser(const char *d, Gdiplus::GraphicsPath &path)
        : s_(d)
        , path_(path)
    {
    }

    void run()
    {
        char cmd = 0;
        while (true) {
            skipSeparators();
            if (*s_ == '\0') {
                break;
            }
            if (isCommand(*s_)) {
                cmd = *s_++;
            } else if (cmd == 'M') {
                cmd = 'L'; // moveto 之后的隐式坐标按 lineto 处理
            } else if (cmd == 'm') {
                cmd = 'l';
            } else if (cmd == 0) {
                break; // 非法数据
            }
            if (!exec(cmd)) {
                break;
            }
        }
    }

private:
    static bool isCommand(char c) { return std::strchr("MmLlHhVvCcSsQqTtAaZz", c) != nullptr && c != '\0'; }

    void skipSeparators()
    {
        while (*s_ == ' ' || *s_ == ',' || *s_ == '\t' || *s_ == '\n' || *s_ == '\r') {
            ++s_;
        }
    }

    bool number(float &out)
    {
        skipSeparators();
        const char *start = s_;
        const char *p = s_;
        if (*p == '+' || *p == '-') {
            ++p;
        }
        bool digits = false;
        while (*p >= '0' && *p <= '9') {
            ++p;
            digits = true;
        }
        if (*p == '.') {
            ++p;
            while (*p >= '0' && *p <= '9') {
                ++p;
                digits = true;
            }
        }
        if (!digits) {
            return false;
        }
        if (*p == 'e' || *p == 'E') {
            const char *q = p + 1;
            if (*q == '+' || *q == '-') {
                ++q;
            }
            if (*q >= '0' && *q <= '9') {
                p = q;
                while (*p >= '0' && *p <= '9') {
                    ++p;
                }
            }
        }
        out = static_cast<float>(std::strtod(std::string(start, p).c_str(), nullptr));
        s_ = p;
        return true;
    }

    /// 弧线的两个标志位可能不带分隔符地连写（如 "a1 1 0 01 2 2"），逐字符读取
    bool flag(bool &out)
    {
        skipSeparators();
        if (*s_ != '0' && *s_ != '1') {
            return false;
        }
        out = (*s_ == '1');
        ++s_;
        return true;
    }

    void lineTo(float x, float y)
    {
        path_.AddLine(cx_, cy_, x, y);
        cx_ = x;
        cy_ = y;
    }

    void cubicTo(float x1, float y1, float x2, float y2, float x, float y)
    {
        path_.AddBezier(cx_, cy_, x1, y1, x2, y2, x, y);
        lastCtrlX_ = x2;
        lastCtrlY_ = y2;
        cx_ = x;
        cy_ = y;
    }

    void quadTo(float qx, float qy, float x, float y)
    {
        const float c1x = cx_ + 2.0f / 3.0f * (qx - cx_);
        const float c1y = cy_ + 2.0f / 3.0f * (qy - cy_);
        const float c2x = x + 2.0f / 3.0f * (qx - x);
        const float c2y = y + 2.0f / 3.0f * (qy - y);
        path_.AddBezier(cx_, cy_, c1x, c1y, c2x, c2y, x, y);
        lastQuadX_ = qx;
        lastQuadY_ = qy;
        cx_ = x;
        cy_ = y;
    }

    /// SVG 规范 F.6.5：端点参数化的椭圆弧 -> 中心参数化 -> 每段不超过 90° 的三次贝塞尔
    void arcTo(float rxIn, float ryIn, float phiDeg, bool large, bool sweep, float x2, float y2)
    {
        const double x1 = cx_;
        const double y1 = cy_;
        if (x1 == x2 && y1 == y2) {
            return;
        }
        double rx = std::fabs(rxIn);
        double ry = std::fabs(ryIn);
        if (rx == 0 || ry == 0) {
            lineTo(x2, y2);
            return;
        }
        const double pi = 3.14159265358979323846;
        const double phi = phiDeg * pi / 180.0;
        const double cp = std::cos(phi);
        const double sp = std::sin(phi);
        const double dx = (x1 - x2) / 2.0;
        const double dy = (y1 - y2) / 2.0;
        const double x1p = cp * dx + sp * dy;
        const double y1p = -sp * dx + cp * dy;

        const double lambda = (x1p * x1p) / (rx * rx) + (y1p * y1p) / (ry * ry);
        if (lambda > 1) {
            rx *= std::sqrt(lambda);
            ry *= std::sqrt(lambda);
        }
        const double num = rx * rx * ry * ry - rx * rx * y1p * y1p - ry * ry * x1p * x1p;
        const double den = rx * rx * y1p * y1p + ry * ry * x1p * x1p;
        double coef = den == 0 ? 0 : std::sqrt(std::max(0.0, num / den));
        if (large == sweep) {
            coef = -coef;
        }
        const double cxp = coef * rx * y1p / ry;
        const double cyp = -coef * ry * x1p / rx;
        const double ccx = cp * cxp - sp * cyp + (x1 + x2) / 2.0;
        const double ccy = sp * cxp + cp * cyp + (y1 + y2) / 2.0;

        auto angle = [](double ux, double uy, double vx, double vy) {
            return std::atan2(ux * vy - uy * vx, ux * vx + uy * vy);
        };
        const double theta1 = angle(1, 0, (x1p - cxp) / rx, (y1p - cyp) / ry);
        double dtheta = angle((x1p - cxp) / rx, (y1p - cyp) / ry, (-x1p - cxp) / rx, (-y1p - cyp) / ry);
        if (!sweep && dtheta > 0) {
            dtheta -= 2 * pi;
        } else if (sweep && dtheta < 0) {
            dtheta += 2 * pi;
        }

        const int segments = std::max(1, static_cast<int>(std::ceil(std::fabs(dtheta) / (pi / 2) - 1e-9)));
        const double delta = dtheta / segments;
        const double t = 4.0 / 3.0 * std::tan(delta / 4.0);
        auto map = [&](double ux, double uy, float &ox, float &oy) {
            ox = static_cast<float>(ccx + rx * ux * cp - ry * uy * sp);
            oy = static_cast<float>(ccy + rx * ux * sp + ry * uy * cp);
        };
        double a = theta1;
        for (int i = 0; i < segments; ++i) {
            const double b = a + delta;
            float c1x, c1y, c2x, c2y, ex, ey;
            map(std::cos(a) - t * std::sin(a), std::sin(a) + t * std::cos(a), c1x, c1y);
            map(std::cos(b) + t * std::sin(b), std::sin(b) - t * std::cos(b), c2x, c2y);
            map(std::cos(b), std::sin(b), ex, ey);
            path_.AddBezier(cx_, cy_, c1x, c1y, c2x, c2y, ex, ey);
            cx_ = ex;
            cy_ = ey;
            a = b;
        }
        cx_ = x2; // 消除累计误差
        cy_ = y2;
    }

    bool exec(char cmd)
    {
        const bool rel = (cmd >= 'a' && cmd <= 'z');
        const float ox = rel ? cx_ : 0.0f;
        const float oy = rel ? cy_ : 0.0f;
        float a, b, c, d, e, f;
        bool fa, fs;
        const char upper = static_cast<char>(rel ? cmd - 32 : cmd);

        if (upper != 'C' && upper != 'S') {
            lastCtrlX_ = cx_;
            lastCtrlY_ = cy_;
        }
        if (upper != 'Q' && upper != 'T') {
            lastQuadX_ = cx_;
            lastQuadY_ = cy_;
        }

        switch (upper) {
        case 'M':
            if (!number(a) || !number(b)) {
                return false;
            }
            path_.StartFigure();
            cx_ = sx_ = ox + a;
            cy_ = sy_ = oy + b;
            return true;
        case 'L':
            if (!number(a) || !number(b)) {
                return false;
            }
            lineTo(ox + a, oy + b);
            return true;
        case 'H':
            if (!number(a)) {
                return false;
            }
            lineTo(ox + a, cy_);
            return true;
        case 'V':
            if (!number(a)) {
                return false;
            }
            lineTo(cx_, oy + a);
            return true;
        case 'C':
            if (!number(a) || !number(b) || !number(c) || !number(d) || !number(e) || !number(f)) {
                return false;
            }
            cubicTo(ox + a, oy + b, ox + c, oy + d, ox + e, oy + f);
            return true;
        case 'S': {
            if (!number(c) || !number(d) || !number(e) || !number(f)) {
                return false;
            }
            const float rx = 2 * cx_ - lastCtrlX_;
            const float ry = 2 * cy_ - lastCtrlY_;
            cubicTo(rx, ry, ox + c, oy + d, ox + e, oy + f);
            return true;
        }
        case 'Q':
            if (!number(a) || !number(b) || !number(c) || !number(d)) {
                return false;
            }
            quadTo(ox + a, oy + b, ox + c, oy + d);
            return true;
        case 'T': {
            if (!number(c) || !number(d)) {
                return false;
            }
            quadTo(2 * cx_ - lastQuadX_, 2 * cy_ - lastQuadY_, ox + c, oy + d);
            return true;
        }
        case 'A':
            if (!number(a) || !number(b) || !number(c) || !flag(fa) || !flag(fs) || !number(d) || !number(e)) {
                return false;
            }
            arcTo(a, b, c, fa, fs, ox + d, oy + e);
            return true;
        case 'Z':
            path_.CloseFigure();
            cx_ = sx_;
            cy_ = sy_;
            return true;
        default:
            return false;
        }
    }

    const char *s_;
    Gdiplus::GraphicsPath &path_;
    float cx_ = 0, cy_ = 0;
    float sx_ = 0, sy_ = 0;
    float lastCtrlX_ = 0, lastCtrlY_ = 0;
    float lastQuadX_ = 0, lastQuadY_ = 0;
};

template <size_t N>
Gdiplus::GraphicsPath *build(const char *const (&parts)[N])
{
    auto *path = new Gdiplus::GraphicsPath(Gdiplus::FillModeWinding);
    for (const char *d : parts) {
        PathParser(d, *path).run();
        path->StartFigure();
    }
    return path;
}

Gdiplus::GraphicsPath *pathFor(Icon icon)
{
    // 每个图标只解析一次。GDI+ 对象必须在 GdiplusShutdown 之前销毁，
    // 这里的缓存随进程退出由系统回收，main 中在关闭 GDI+ 前不再绘制，因此是安全的。
    static Gdiplus::GraphicsPath *cache[static_cast<int>(Icon::None)] = {};
    const int i = static_cast<int>(icon);
    if (i < 0 || i >= static_cast<int>(Icon::None)) {
        return nullptr;
    }
    if (cache[i] == nullptr) {
        switch (icon) {
        case Icon::AppsAdd: cache[i] = build(kAppsAdd); break;
        case Icon::Check: cache[i] = build(kCheck); break;
        case Icon::Cross: cache[i] = build(kCross); break;
        case Icon::ListCheck: cache[i] = build(kListCheck); break;
        case Icon::MenuBurger: cache[i] = build(kMenuBurger); break;
        case Icon::Calendar: cache[i] = build(kCalendar); break;
        case Icon::Clock: cache[i] = build(kClock); break;
        case Icon::Undo: cache[i] = build(kUndo); break;
        case Icon::Delete: cache[i] = build(kCross); break;
        default: break;
        }
    }
    return cache[i];
}

} // namespace

/// Segoe Fluent Icons 的码位
wchar_t fluentGlyph(Icon icon)
{
    switch (icon) {
    case Icon::AppsAdd: return 0xE710;    // Add
    case Icon::Check: return 0xE73E;      // CheckMark
    case Icon::Cross: return 0xE711;      // Cancel
    case Icon::ListCheck: return 0xE9D5;  // CheckList
    case Icon::MenuBurger: return 0xE713; // Setting
    case Icon::Calendar: return 0xE787;   // Calendar
    case Icon::Clock: return 0xE81C;      // History
    case Icon::Undo: return 0xE7A7;       // Undo
    case Icon::Delete: return 0xE74D;     // Delete
    case Icon::Edit: return 0xE70F;       // Edit
    case Icon::Hide: return 0xED1A;       // Hide
    case Icon::Show: return 0xE890;       // View
    case Icon::Power: return 0xE7E8;      // PowerButton
    default: return 0;
    }
}

bool iconAvailable(Icon icon)
{
    if (icon == Icon::None) {
        return false;
    }
    return Fonts::instance().hasIconFont() ? fluentGlyph(icon) != 0 : pathFor(icon) != nullptr;
}

void drawIcon(Canvas &c, Icon icon, const Gdiplus::RectF &dest, Argb color)
{
    Fonts &fonts = Fonts::instance();
    if (fonts.hasIconFont()) {
        const wchar_t glyph = fluentGlyph(icon);
        if (glyph != 0) {
            const FontId id = dest.Width <= 12 ? FontId::IconSmall : FontId::Icon;
            fonts.draw(c, std::wstring(1, glyph), id, dest, color, false, true, true);
        }
        return;
    }
    fillIcon(c.g, icon, dest, color);
}

void fillIcon(Gdiplus::Graphics &g, Icon icon, const Gdiplus::RectF &dest, Argb color)
{
    Gdiplus::GraphicsPath *path = pathFor(icon);
    if (path == nullptr) {
        return;
    }
    const Gdiplus::GraphicsState state = g.Save();
    g.TranslateTransform(dest.X, dest.Y);
    g.ScaleTransform(dest.Width / 24.0f, dest.Height / 24.0f);
    Gdiplus::SolidBrush brush(toColor(color));
    g.FillPath(&brush, path);
    g.Restore(state);
}

} // namespace todo
