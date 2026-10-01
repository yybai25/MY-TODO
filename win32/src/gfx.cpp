#include "gfx.h"

#include "system.h"

#include <climits>
#include <cmath>
#include <cstring>
#include <cstddef>

#include <dwrite_1.h>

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

void clearRoundRect(Gdiplus::Graphics &g, const Gdiplus::RectF &r, float radius)
{
    Gdiplus::GraphicsPath path;
    roundRectPath(path, r, radius);
    const Gdiplus::CompositingMode mode = g.GetCompositingMode();
    const Gdiplus::SmoothingMode smooth = g.GetSmoothingMode();
    g.SetCompositingMode(Gdiplus::CompositingModeSourceCopy);
    g.SetSmoothingMode(Gdiplus::SmoothingModeNone); // 抗锯齿边缘稍后由卡片描边覆盖
    Gdiplus::SolidBrush brush(Gdiplus::Color(0, 0, 0, 0));
    g.FillPath(&brush, &path);
    g.SetSmoothingMode(smooth);
    g.SetCompositingMode(mode);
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
    DWRITE_FONT_WEIGHT weight;
    bool icon;
};
const FontSpec kSpecs[kFontCount] = {
    {14, DWRITE_FONT_WEIGHT_NORMAL, false},
    {14, DWRITE_FONT_WEIGHT_SEMI_BOLD, false},
    {20, DWRITE_FONT_WEIGHT_SEMI_BOLD, false},
    {12, DWRITE_FONT_WEIGHT_NORMAL, false},
    {16, DWRITE_FONT_WEIGHT_NORMAL, true},
    {12, DWRITE_FONT_WEIGHT_NORMAL, true},
};

const wchar_t *kIconFamily = L"Segoe Fluent Icons";

bool hasFamily(IDWriteFontCollection *collection, const wchar_t *name)
{
    UINT32 index = 0;
    BOOL exists = FALSE;
    return collection != nullptr && SUCCEEDED(collection->FindFamilyName(name, &index, &exists)) && exists;
}

template <typename T>
void safeRelease(T *&p)
{
    if (p != nullptr) {
        p->Release();
        p = nullptr;
    }
}

/// 把 DirectWrite 排版结果中的字形直接画到位图渲染目标上（白字，作为覆盖率蒙版）
class MaskRenderer final : public IDWriteTextRenderer
{
public:
    MaskRenderer(IDWriteBitmapRenderTarget *target, IDWriteRenderingParams *params)
        : target_(target)
        , params_(params)
    {
    }

    // IUnknown：栈上对象，不做引用计数
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **object) override
    {
        if (riid == __uuidof(IUnknown) || riid == __uuidof(IDWritePixelSnapping)
            || riid == __uuidof(IDWriteTextRenderer)) {
            *object = this;
            return S_OK;
        }
        *object = nullptr;
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return 1; }
    ULONG STDMETHODCALLTYPE Release() override { return 1; }

    // IDWritePixelSnapping
    HRESULT STDMETHODCALLTYPE IsPixelSnappingDisabled(void *, BOOL *disabled) override
    {
        *disabled = FALSE;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetCurrentTransform(void *, DWRITE_MATRIX *transform) override
    {
        return target_->GetCurrentTransform(transform);
    }
    HRESULT STDMETHODCALLTYPE GetPixelsPerDip(void *, FLOAT *pixelsPerDip) override
    {
        *pixelsPerDip = target_->GetPixelsPerDip();
        return S_OK;
    }

    // IDWriteTextRenderer
    HRESULT STDMETHODCALLTYPE DrawGlyphRun(void *, FLOAT x, FLOAT y, DWRITE_MEASURING_MODE mode,
                                           const DWRITE_GLYPH_RUN *run, const DWRITE_GLYPH_RUN_DESCRIPTION *,
                                           IUnknown *) override
    {
        return target_->DrawGlyphRun(x, y, mode, run, params_, RGB(255, 255, 255), nullptr);
    }
    HRESULT STDMETHODCALLTYPE DrawUnderline(void *, FLOAT, FLOAT, const DWRITE_UNDERLINE *, IUnknown *) override
    {
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE DrawStrikethrough(void *, FLOAT, FLOAT, const DWRITE_STRIKETHROUGH *,
                                                IUnknown *) override
    {
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE DrawInlineObject(void *, FLOAT, FLOAT, IDWriteInlineObject *, BOOL, BOOL,
                                               IUnknown *) override
    {
        return S_OK;
    }

private:
    IDWriteBitmapRenderTarget *target_;
    IDWriteRenderingParams *params_;
};

} // namespace

Fonts &Fonts::instance()
{
    static Fonts fonts;
    return fonts;
}

bool Fonts::init()
{
    if (FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
                                   reinterpret_cast<IUnknown **>(&factory_)))) {
        return false;
    }
    factory_->GetGdiInterop(&interop_);

    // 灰度抗锯齿（分层窗口带 alpha，不能用 ClearType）+ 对称自然渲染：
    // 字形按亚像素位置排布，水平方向不贴像素网格，笔画边缘平滑
    IDWriteRenderingParams *defaults = nullptr;
    factory_->CreateRenderingParams(&defaults);
    factory_->CreateCustomRenderingParams(defaults != nullptr ? defaults->GetGamma() : 1.8f,
                                          defaults != nullptr ? defaults->GetEnhancedContrast() : 0.5f, 0.0f,
                                          DWRITE_PIXEL_GEOMETRY_FLAT, DWRITE_RENDERING_MODE_NATURAL_SYMMETRIC,
                                          &params_);
    safeRelease(defaults);

    // Win 11 的界面字体：西文 Segoe UI Variable，中文由系统字体回退到微软雅黑 UI。
    // 行高按中文字体的度量计算，保证中西文混排时行距一致
    IDWriteFontCollection *system = nullptr;
    factory_->GetSystemFontCollection(&system);
    const wchar_t *textFamily = hasFamily(system, L"Segoe UI Variable Text") ? L"Segoe UI Variable Text" : L"Segoe UI";
    const wchar_t *metricFamily = hasFamily(system, L"Microsoft YaHei UI") ? L"Microsoft YaHei UI" : L"Microsoft YaHei";
    hasIconFont_ = hasFamily(system, kIconFamily) && !envFlag(L"MYTODOS_NO_FLUENT");

    for (int i = 0; i < kFontCount; ++i) {
        const FontSpec &spec = kSpecs[i];
        if (spec.icon && !hasIconFont_) {
            continue; // 没有图标字体时不会用到，图标改用 SVG 绘制
        }
        const wchar_t *family = spec.icon ? kIconFamily : textFamily;
        factory_->CreateTextFormat(family, nullptr, spec.weight, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
                                   spec.size, L"zh-cn", &formats_[i]);
        if (formats_[i] == nullptr) {
            safeRelease(system);
            return false;
        }

        // 行高按 Qt 的规则：在逻辑字号下，ascent、descent 各自取整后相加
        const wchar_t *metrics = spec.icon ? kIconFamily : metricFamily;
        UINT32 index = 0;
        BOOL exists = FALSE;
        if (system != nullptr && SUCCEEDED(system->FindFamilyName(metrics, &index, &exists)) && exists) {
            IDWriteFontFamily *fam = nullptr;
            IDWriteFont *font = nullptr;
            system->GetFontFamily(index, &fam);
            if (fam != nullptr) {
                fam->GetFirstMatchingFont(spec.weight, DWRITE_FONT_STRETCH_NORMAL, DWRITE_FONT_STYLE_NORMAL, &font);
            }
            if (font != nullptr) {
                DWRITE_FONT_METRICS m{};
                font->GetMetrics(&m);
                baselines_[i] = std::round(spec.size * m.ascent / m.designUnitsPerEm);
                lineHeights_[i] = baselines_[i] + std::round(spec.size * m.descent / m.designUnitsPerEm);
            }
            safeRelease(font);
            safeRelease(fam);
        }

        formats_[i]->SetLineSpacing(DWRITE_LINE_SPACING_METHOD_UNIFORM, lineHeights_[i], baselines_[i]);
        formats_[i]->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
    }
    safeRelease(system);
    return true;
}

void Fonts::release()
{
    safeRelease(target_);
    for (auto &f : formats_) {
        safeRelease(f);
    }
    safeRelease(params_);
    safeRelease(interop_);
    safeRelease(factory_);
    targetBits_ = nullptr;
    targetW_ = targetH_ = 0;
}

void Fonts::setScale(float scale)
{
    scale_ = scale;
}

float Fonts::lineHeight(FontId id) const
{
    return lineHeights_[static_cast<int>(id)];
}

IDWriteTextLayout *Fonts::layout(const std::wstring &text, FontId id, float maxWidth, bool wrap, bool centerH) const
{
    IDWriteTextLayout *result = nullptr;
    if (factory_ == nullptr || formats_[static_cast<int>(id)] == nullptr) {
        return nullptr;
    }
    factory_->CreateTextLayout(text.c_str(), static_cast<UINT32>(text.size()), formats_[static_cast<int>(id)],
                               maxWidth > 0 ? maxWidth : 1e6f, 1e6f, &result);
    if (result != nullptr) {
        result->SetWordWrapping(wrap ? DWRITE_WORD_WRAPPING_WRAP : DWRITE_WORD_WRAPPING_NO_WRAP);
        if (centerH) {
            result->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
        }
    }
    return result;
}

float Fonts::textWidth(const std::wstring &text, FontId id) const
{
    if (text.empty()) {
        return 0;
    }
    IDWriteTextLayout *l = layout(text, id, 0, false, false);
    if (l == nullptr) {
        return 0;
    }
    DWRITE_TEXT_METRICS m{};
    l->GetMetrics(&m);
    l->Release();
    return m.widthIncludingTrailingWhitespace;
}

int Fonts::wrappedLines(const std::wstring &text, FontId id, float width) const
{
    if (text.empty()) {
        return 1;
    }
    IDWriteTextLayout *l = layout(text, id, width, true, false);
    if (l == nullptr) {
        return 1;
    }
    DWRITE_TEXT_METRICS m{};
    l->GetMetrics(&m);
    l->Release();
    return std::max(1, static_cast<int>(m.lineCount));
}

bool Fonts::ensureTarget(int w, int h)
{
    if (target_ != nullptr && w <= targetW_ && h <= targetH_) {
        return true;
    }
    w = std::max(w, targetW_);
    h = std::max(h, targetH_);
    safeRelease(target_);
    if (interop_ == nullptr || FAILED(interop_->CreateBitmapRenderTarget(nullptr, w, h, &target_))) {
        return false;
    }
    IDWriteBitmapRenderTarget1 *target1 = nullptr;
    if (SUCCEEDED(target_->QueryInterface(__uuidof(IDWriteBitmapRenderTarget1),
                                          reinterpret_cast<void **>(&target1)))) {
        target1->SetTextAntialiasMode(DWRITE_TEXT_ANTIALIAS_MODE_GRAYSCALE);
        target1->Release();
    }
    // 取得位图像素：渲染目标内部是一块 32 位 DIB
    HBITMAP bmp = static_cast<HBITMAP>(GetCurrentObject(target_->GetMemoryDC(), OBJ_BITMAP));
    DIBSECTION ds{};
    GetObjectW(bmp, sizeof(ds), &ds);
    targetBits_ = static_cast<uint8_t *>(ds.dsBm.bmBits);
    // DirectWrite 创建的是自上而下的 DIB（GetObject 报告的 biHeight 却是正数，不能据此判断方向）
    targetStride_ = ds.dsBm.bmWidthBytes;
    targetW_ = w;
    targetH_ = h;
    return targetBits_ != nullptr;
}

void Fonts::draw(Canvas &canvas, const std::wstring &text, FontId id, const Gdiplus::RectF &rect, Argb color,
                 bool wrapText, bool centerH, bool centerV)
{
    const uint32_t ca = color >> 24;
    if (text.empty() || ca == 0) {
        return;
    }
    const float s = scale_;
    const bool fixedWidth = wrapText || centerH;
    IDWriteTextLayout *l = layout(text, id, fixedWidth ? rect.Width : 0, wrapText, centerH);
    if (l == nullptr) {
        return;
    }
    DWRITE_TEXT_METRICS m{};
    l->GetMetrics(&m);

    const float lineH = lineHeights_[static_cast<int>(id)];
    const float top = centerV ? rect.Y + (rect.Height - lineH * m.lineCount) / 2 : rect.Y;
    const float boxWidth = fixedWidth ? rect.Width : m.widthIncludingTrailingWhitespace;

    // ---- 文字区域（物理像素），四周多留 2px 给抗锯齿与悬挑的字形 ----
    const int boxX0 = static_cast<int>(std::floor(rect.X * s)) - 2;
    const int boxY0 = static_cast<int>(std::floor(top * s)) - 2;
    const int boxX1 = static_cast<int>(std::ceil((rect.X + boxWidth) * s)) + 3;
    const int boxY1 = static_cast<int>(std::ceil((top + lineH * m.lineCount) * s)) + 3;

    // ---- 与裁剪区、位图边界求交 ----
    const Gdiplus::RectF &c = canvas.clip;
    const int x0 = std::max({boxX0, static_cast<int>(std::floor(c.X * s)), 0});
    const int y0 = std::max({boxY0, static_cast<int>(std::floor(c.Y * s)), 0});
    const int x1 = std::min({boxX1, static_cast<int>(std::ceil((c.X + c.Width) * s)), canvas.surface.width()});
    const int y1 = std::min({boxY1, static_cast<int>(std::ceil((c.Y + c.Height) * s)), canvas.surface.height()});
    if (x0 >= x1 || y0 >= y1 || !ensureTarget(boxX1 - boxX0, boxY1 - boxY0)) {
        l->Release();
        return;
    }

    // ---- 白字画在黑底上，得到灰度覆盖率 ----
    const int bw = boxX1 - boxX0;
    const int bh = boxY1 - boxY0;
    for (int y = 0; y < bh; ++y) {
        std::memset(targetBits_ + static_cast<ptrdiff_t>(y) * targetStride_, 0, static_cast<size_t>(bw) * 4);
    }
    target_->SetPixelsPerDip(s);
    MaskRenderer renderer(target_, params_);
    // 排版原点（逻辑坐标）相对于蒙版左上角的偏移
    l->Draw(nullptr, &renderer, rect.X - boxX0 / s, top - boxY0 / s);
    l->Release();
    GdiFlush();

    // ---- 按覆盖率把文字颜色合成到预乘位图上 ----
    canvas.g.Flush(Gdiplus::FlushIntentionSync);
    const uint32_t cr = (color >> 16) & 0xFF;
    const uint32_t cg = (color >> 8) & 0xFF;
    const uint32_t cb = color & 0xFF;
    uint32_t *dst = canvas.surface.bits();
    const int dw = canvas.surface.width();
    for (int y = y0; y < y1; ++y) {
        const uint32_t *srcRow =
            reinterpret_cast<const uint32_t *>(targetBits_ + static_cast<ptrdiff_t>(y - boxY0) * targetStride_);
        uint32_t *dstRow = dst + static_cast<size_t>(y) * dw;
        for (int x = x0; x < x1; ++x) {
            const uint32_t cov = (srcRow[x - boxX0] >> 8) & 0xFF; // 绿色通道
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
