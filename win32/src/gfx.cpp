#include "gfx.h"

#include <climits>
#include <cmath>
#include <cstring>
#include <cwchar>

namespace todo {

// ---------------------------------------------------------------------------
//  Surface
// ---------------------------------------------------------------------------
void Surface::allocate(int w, int h)
{
    release();
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h; // 自上而下
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    dc_ = CreateCompatibleDC(nullptr);
    void *bits = nullptr;
    bmp_ = CreateDIBSection(dc_, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    bits_ = static_cast<uint32_t *>(bits);
    old_ = SelectObject(dc_, bmp_);
    w_ = w;
    capH_ = h;
}

void Surface::ensure(int w, int h)
{
    w = std::max(1, w);
    h = std::max(1, h);
    if (dc_ == nullptr || w != w_ || h > capH_) {
        // 高度按 64 像素向上取整，动画中逐帧变高时不必每帧重新分配
        allocate(w, (h + 63) / 64 * 64);
    }
    h_ = h;
}

void Surface::shrinkTo(int w, int h)
{
    if (dc_ != nullptr && (w != w_ || h != capH_)) {
        allocate(std::max(1, w), std::max(1, h));
        h_ = std::max(1, h);
    }
}

void Surface::release()
{
    if (dc_ != nullptr) {
        SelectObject(dc_, old_);
        DeleteObject(bmp_);
        DeleteDC(dc_);
    }
    dc_ = nullptr;
    bmp_ = nullptr;
    bits_ = nullptr;
    w_ = h_ = capH_ = 0;
}

void Surface::clear()
{
    if (bits_ != nullptr) {
        std::memset(bits_, 0, static_cast<size_t>(w_) * h_ * 4);
    }
}

// ---------------------------------------------------------------------------
//  阴影
// ---------------------------------------------------------------------------
namespace {

/// 拉普拉斯分布（双边指数核）的累积分布：Qt 的 expblur 对阶跃边缘的响应
inline float laplaceCdf(float u, float tau)
{
    return u < 0 ? 0.5f * std::exp(u / tau) : 1.0f - 0.5f * std::exp(-u / tau);
}

void profile(std::vector<float> &out, int n, float a, float b, float tau)
{
    out.resize(n);
    for (int i = 0; i < n; ++i) {
        const float c = i + 0.5f;
        out[i] = laplaceCdf(c - a, tau) - laplaceCdf(c - b, tau);
    }
}

} // namespace

void paintShadows(Surface &surface, const std::vector<ShadowRect> &rects, float tau, float strength)
{
    const int w = surface.width();
    const int h = surface.height();
    uint32_t *bits = surface.bits();
    if (bits == nullptr || rects.empty()) {
        return;
    }

    std::vector<std::vector<float>> fx(rects.size());
    std::vector<std::vector<float>> gy(rects.size());
    for (size_t i = 0; i < rects.size(); ++i) {
        const ShadowRect &r = rects[i];
        profile(fx[i], w, r.x, r.x + r.w, tau);
        profile(gy[i], h, r.y, r.y + r.h, tau);
    }

    for (int y = 0; y < h; ++y) {
        uint32_t *row = bits + static_cast<size_t>(y) * w;
        for (size_t i = 0; i < rects.size(); ++i) {
            const float g = gy[i][y] * strength;
            if (g < 1.0f / 512.0f) {
                continue;
            }
            const float *f = fx[i].data();
            for (int x = 0; x < w; ++x) {
                const float add = f[x] * g;
                if (add < 1.0f / 512.0f) {
                    continue;
                }
                // 预乘的纯黑：只有 alpha 通道，多个矩形的阴影线性叠加
                const uint32_t a0 = row[x] >> 24;
                const uint32_t a = std::min<uint32_t>(255, a0 + static_cast<uint32_t>(add * 255.0f + 0.5f));
                row[x] = a << 24;
            }
        }
    }
}

// ---------------------------------------------------------------------------
//  圆角矩形
// ---------------------------------------------------------------------------
void roundRectPath(Gdiplus::GraphicsPath &path, const Gdiplus::RectF &r, float radius)
{
    radius = std::max(0.0f, std::min(radius, std::min(r.Width, r.Height) / 2));
    if (radius <= 0.0f) {
        path.AddRectangle(r);
        return;
    }
    const float d = radius * 2;
    path.AddArc(r.X, r.Y, d, d, 180, 90);
    path.AddArc(r.X + r.Width - d, r.Y, d, d, 270, 90);
    path.AddArc(r.X + r.Width - d, r.Y + r.Height - d, d, d, 0, 90);
    path.AddArc(r.X, r.Y + r.Height - d, d, d, 90, 90);
    path.CloseFigure();
}

void fillRoundRect(Gdiplus::Graphics &g, const Gdiplus::RectF &r, float radius, Argb color)
{
    if (r.Width <= 0 || r.Height <= 0 || (color >> 24) == 0) {
        return;
    }
    Gdiplus::GraphicsPath path;
    roundRectPath(path, r, radius);
    Gdiplus::SolidBrush brush(toColor(color));
    g.FillPath(&brush, &path);
}

void strokeRoundRect(Gdiplus::Graphics &g, const Gdiplus::RectF &rect, float radius, Argb color, bool withBottom)
{
    if (rect.Width <= 1 || rect.Height <= 1) {
        return;
    }
    // CSS 边框画在矩形内侧：把路径内缩半个像素
    const Gdiplus::RectF r(rect.X + 0.5f, rect.Y + 0.5f, rect.Width - 1, rect.Height - 1);
    radius = std::max(0.0f, std::min(radius - 0.5f, std::min(r.Width, r.Height) / 2));
    Gdiplus::Pen pen(toColor(color), 1.0f);
    Gdiplus::GraphicsPath path;
    if (withBottom) {
        roundRectPath(path, r, radius);
    } else {
        const float d = radius * 2;
        path.AddLine(r.X, r.Y + r.Height - radius, r.X, r.Y + radius);
        if (d > 0) {
            path.AddArc(r.X, r.Y, d, d, 180, 90);
            path.AddArc(r.X + r.Width - d, r.Y, d, d, 270, 90);
        }
        path.AddLine(r.X + r.Width, r.Y + radius, r.X + r.Width, r.Y + r.Height - radius);
    }
    g.DrawPath(&pen, &path);
}

// ---------------------------------------------------------------------------
//  字体与文字
// ---------------------------------------------------------------------------
namespace {

struct FontSpec
{
    float size; ///< 逻辑像素
    int weight;
};
const FontSpec kSpecs[3] = {{14, FW_NORMAL}, {14, FW_BOLD}, {20, FW_BOLD}};

HFONT makeFont(int pixelHeight, int weight)
{
    return CreateFontW(-pixelHeight, 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_TT_PRECIS,
                       CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, L"Microsoft YaHei");
}

bool isCjk(wchar_t c)
{
    return (c >= 0x2E80 && c <= 0x9FFF) || (c >= 0xAC00 && c <= 0xD7AF) || (c >= 0xF900 && c <= 0xFAFF)
           || (c >= 0xFE30 && c <= 0xFE4F) || (c >= 0xFF00 && c <= 0xFFEF);
}

/// 不能出现在行首的标点
bool noBreakBefore(wchar_t c)
{
    return std::wcschr(L"，。、；：？！）》」』】〉”’,.;:?!)]}%", c) != nullptr && c != L'\0';
}

/// 不能出现在行尾的标点
bool noBreakAfter(wchar_t c)
{
    return std::wcschr(L"（《「『【〈“‘([{", c) != nullptr && c != L'\0';
}

/// 能否在 a 与 b 之间换行
bool canBreak(wchar_t a, wchar_t b)
{
    if (noBreakBefore(b) || noBreakAfter(a)) {
        return false;
    }
    return a == L' ' || a == L'\t' || isCjk(a) || isCjk(b);
}

} // namespace

Fonts &Fonts::instance()
{
    static Fonts fonts;
    return fonts;
}

void Fonts::init()
{
    measureDc_ = CreateCompatibleDC(nullptr);

    // 2048 像素的字体近似于设计单位，用于取得不受像素网格影响的度量：
    //   * 行高按 Qt 的规则：在逻辑字号下，ascent、descent 各自取整后相加；
    //   * 字宽（advance）按比例缩放到实际字号，与 Qt 高 DPI 下的排版一致。
    for (int i = 0; i < 3; ++i) {
        designFonts_[i] = makeFont(kDesignSize, kSpecs[i].weight);
        HGDIOBJ old = SelectObject(measureDc_, designFonts_[i]);
        TEXTMETRICW tm{};
        GetTextMetricsW(measureDc_, &tm);
        SelectObject(measureDc_, old);
        const float size = kSpecs[i].size;
        lineHeights_[i] = std::round(size * tm.tmAscent / 2048.0f) + std::round(size * tm.tmDescent / 2048.0f);
    }
    setScale(1.0f);
}

void Fonts::release()
{
    for (HFONT &f : designFonts_) {
        if (f != nullptr) {
            DeleteObject(f);
            f = nullptr;
        }
    }
    for (HFONT &f : fonts_) {
        if (f != nullptr) {
            DeleteObject(f);
            f = nullptr;
        }
    }
    if (scratchDc_ != nullptr) {
        SelectObject(scratchDc_, scratchOld_);
        DeleteObject(scratchBmp_);
        DeleteDC(scratchDc_);
        scratchDc_ = nullptr;
    }
    if (measureDc_ != nullptr) {
        DeleteDC(measureDc_);
        measureDc_ = nullptr;
    }
}

void Fonts::setScale(float scale)
{
    scale_ = scale;
    for (int i = 0; i < 3; ++i) {
        if (fonts_[i] != nullptr) {
            DeleteObject(fonts_[i]);
        }
        fonts_[i] = makeFont(static_cast<int>(std::lround(kSpecs[i].size * scale)), kSpecs[i].weight);
        HGDIOBJ old = SelectObject(measureDc_, fonts_[i]);
        TEXTMETRICW tm{};
        GetTextMetricsW(measureDc_, &tm);
        SelectObject(measureDc_, old);
        ascentPx_[i] = tm.tmAscent;
    }
}

float Fonts::lineHeight(FontId id) const
{
    return lineHeights_[static_cast<int>(id)];
}

std::vector<float> Fonts::advances(const wchar_t *text, int length, FontId id) const
{
    std::vector<float> cum(static_cast<size_t>(std::max(0, length)));
    if (length <= 0) {
        return cum;
    }
    std::vector<int> dx(cum.size());
    HGDIOBJ old = SelectObject(measureDc_, designFonts_[static_cast<int>(id)]);
    // lpnFit 传空指针：否则 nMaxExtent(0) 会生效，只填充能放下的字符
    SIZE size{};
    GetTextExtentExPointW(measureDc_, text, length, 0, nullptr, dx.data(), &size);
    SelectObject(measureDc_, old);
    const float k = kSpecs[static_cast<int>(id)].size * scale_ / kDesignSize;
    for (size_t i = 0; i < cum.size(); ++i) {
        cum[i] = dx[i] * k;
    }
    return cum;
}

float Fonts::textWidth(const std::wstring &text, FontId id) const
{
    if (text.empty()) {
        return 0;
    }
    return advances(text.c_str(), static_cast<int>(text.size()), id).back() / scale_;
}

std::vector<std::wstring> Fonts::wrap(const std::wstring &text, FontId id, float width) const
{
    std::vector<std::wstring> lines;
    const float maxPx = std::max(1.0f, width * scale_);

    size_t start = 0;
    while (true) {
        const size_t nl = text.find(L'\n', start);
        const std::wstring para = text.substr(start, nl == std::wstring::npos ? std::wstring::npos : nl - start);
        if (para.empty()) {
            lines.emplace_back();
        }
        const std::vector<float> cum = advances(para.c_str(), static_cast<int>(para.size()), id);
        size_t pos = 0;
        while (pos < para.size()) {
            const int remaining = static_cast<int>(para.size() - pos);
            const float base = pos > 0 ? cum[pos - 1] : 0.0f;
            int fit = 0;
            while (fit < remaining && cum[pos + fit] - base <= maxPx) {
                ++fit;
            }
            if (fit >= remaining) {
                lines.push_back(para.substr(pos));
                break;
            }
            fit = std::max(1, fit);
            // 从能放下的最后一个字符往前找断点；找不到就强行在 fit 处断开
            int brk = fit;
            for (int b = fit; b > 0; --b) {
                if (canBreak(para[pos + b - 1], para[pos + b])) {
                    brk = b;
                    break;
                }
            }
            std::wstring line = para.substr(pos, brk);
            while (!line.empty() && line.back() == L' ') {
                line.pop_back();
            }
            lines.push_back(line);
            pos += brk;
            while (pos < para.size() && para[pos] == L' ') {
                ++pos;
            }
        }
        if (nl == std::wstring::npos) {
            break;
        }
        start = nl + 1;
    }
    if (lines.empty()) {
        lines.emplace_back();
    }
    return lines;
}

void Fonts::ensureScratch(int w, int h)
{
    if (scratchDc_ != nullptr && w <= scratchW_ && h <= scratchH_) {
        return;
    }
    w = std::max(w, scratchW_);
    h = std::max(h, scratchH_);
    if (scratchDc_ != nullptr) {
        SelectObject(scratchDc_, scratchOld_);
        DeleteObject(scratchBmp_);
        DeleteDC(scratchDc_);
    }
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    scratchDc_ = CreateCompatibleDC(nullptr);
    void *bits = nullptr;
    scratchBmp_ = CreateDIBSection(scratchDc_, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    scratchBits_ = static_cast<uint32_t *>(bits);
    scratchOld_ = SelectObject(scratchDc_, scratchBmp_);
    SetBkMode(scratchDc_, TRANSPARENT);
    SetTextColor(scratchDc_, RGB(255, 255, 255));
    SetTextAlign(scratchDc_, TA_LEFT | TA_BASELINE | TA_NOUPDATECP);
    scratchW_ = w;
    scratchH_ = h;
}

void Fonts::draw(Canvas &canvas, const std::wstring &text, FontId id, const Gdiplus::RectF &rect, Argb color,
                 bool wrapText, bool centerH, bool centerV)
{
    const uint32_t ca = color >> 24;
    if (text.empty() || ca == 0) {
        return;
    }
    const int fi = static_cast<int>(id);
    const float s = scale_;
    const std::vector<std::wstring> lines = wrapText ? wrap(text, id, rect.Width) : std::vector<std::wstring>{text};
    const float lineH = lineHeights_[fi];

    float top = rect.Y;
    if (centerV) {
        top = rect.Y + (rect.Height - lineH * lines.size()) / 2;
    }

    // ---- 各行的起点（物理像素）----
    std::vector<int> lineX(lines.size());
    int boxX0 = INT_MAX;
    int boxX1 = INT_MIN;
    for (size_t i = 0; i < lines.size(); ++i) {
        const float w = textWidth(lines[i], id);
        const float x = centerH ? rect.X + (rect.Width - w) / 2 : rect.X;
        lineX[i] = static_cast<int>(std::lround(x * s));
        boxX0 = std::min(boxX0, lineX[i] - 2); // 斜体/悬挑的字形可能略微越出
        boxX1 = std::max(boxX1, lineX[i] + static_cast<int>(std::ceil(w * s)) + 3);
    }
    const int boxY0 = static_cast<int>(std::lround(top * s));
    const int boxY1 = boxY0 + static_cast<int>(std::ceil(lineH * lines.size() * s)) + 2;

    // ---- 与裁剪区、位图边界求交 ----
    const Gdiplus::RectF &c = canvas.clip;
    const int x0 = std::max({boxX0, static_cast<int>(std::floor(c.X * s)), 0});
    const int y0 = std::max({boxY0, static_cast<int>(std::floor(c.Y * s)), 0});
    const int x1 = std::min({boxX1, static_cast<int>(std::ceil((c.X + c.Width) * s)), canvas.surface.width()});
    const int y1 = std::min({boxY1, static_cast<int>(std::ceil((c.Y + c.Height) * s)), canvas.surface.height()});
    if (x0 >= x1 || y0 >= y1) {
        return;
    }

    // ---- 用 GDI 把白色文字画在黑底上，得到灰度覆盖率 ----
    const int bw = boxX1 - boxX0;
    const int bh = boxY1 - boxY0;
    ensureScratch(bw, bh);
    for (int y = 0; y < bh; ++y) {
        std::memset(scratchBits_ + static_cast<size_t>(y) * scratchW_, 0, static_cast<size_t>(bw) * 4);
    }
    HGDIOBJ old = SelectObject(scratchDc_, fonts_[fi]);
    std::vector<int> dx;
    for (size_t i = 0; i < lines.size(); ++i) {
        const std::wstring &line = lines[i];
        if (line.empty()) {
            continue;
        }
        // 字形按网格对齐后的形状绘制，但字符位置取设计字宽的累计值再取整，字距与 Qt 一致
        const std::vector<float> cum = advances(line.c_str(), static_cast<int>(line.size()), id);
        dx.resize(cum.size());
        int prev = 0;
        for (size_t k = 0; k < cum.size(); ++k) {
            const int next = static_cast<int>(std::lround(cum[k]));
            dx[k] = next - prev;
            prev = next;
        }
        const int baseline = static_cast<int>(std::lround(i * lineH * s)) + ascentPx_[fi];
        ExtTextOutW(scratchDc_, lineX[i] - boxX0, baseline, 0, nullptr, line.c_str(), static_cast<UINT>(line.size()),
                    dx.data());
    }
    SelectObject(scratchDc_, old);
    GdiFlush();

    // ---- 按覆盖率把文字颜色合成到预乘位图上 ----
    canvas.g.Flush(Gdiplus::FlushIntentionSync);
    const uint32_t cr = (color >> 16) & 0xFF;
    const uint32_t cg = (color >> 8) & 0xFF;
    const uint32_t cb = color & 0xFF;
    uint32_t *dst = canvas.surface.bits();
    const int dw = canvas.surface.width();
    for (int y = y0; y < y1; ++y) {
        const uint32_t *srcRow = scratchBits_ + static_cast<size_t>(y - boxY0) * scratchW_;
        uint32_t *dstRow = dst + static_cast<size_t>(y) * dw;
        for (int x = x0; x < x1; ++x) {
            const uint32_t cov = srcRow[x - boxX0] & 0xFF;
            if (cov == 0) {
                continue;
            }
            const uint32_t a = (ca * cov + 127) / 255;
            const uint32_t inv = 255 - a;
            const uint32_t d = dstRow[x];
            const uint32_t oa = a + (((d >> 24) & 0xFF) * inv + 127) / 255;
            const uint32_t orr = (cr * a + 127) / 255 + (((d >> 16) & 0xFF) * inv + 127) / 255;
            const uint32_t og = (cg * a + 127) / 255 + (((d >> 8) & 0xFF) * inv + 127) / 255;
            const uint32_t ob = (cb * a + 127) / 255 + ((d & 0xFF) * inv + 127) / 255;
            dstRow[x] = (std::min(oa, 255u) << 24) | (std::min(orr, 255u) << 16) | (std::min(og, 255u) << 8)
                        | std::min(ob, 255u);
        }
    }
}

} // namespace todo
