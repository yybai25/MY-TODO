// ============================================================================
//  gfx.h
//
//  绘制基础设施：
//
//    * Surface：分层窗口（UpdateLayeredWindow）用的 32 位预乘 alpha DIB。
//      容量只增不减地复用，动画结束后再收缩到实际尺寸，避免每帧重新分配。
//    * 阴影：Qt 版用 QGraphicsDropShadowEffect，每次重绘都要把整个窗口画到离屏
//      图上再做模糊，额外占用两份窗口大小的缓冲。这里改为按矩形解析计算——
//      Qt 的指数模糊核对矩形的响应可以分离为 f(x)·g(y)，多个不相交矩形的
//      模糊结果线性相加，因此直接逐像素写入阴影 alpha，不需要任何额外缓冲。
//      衰减参数由 Qt 版截图实测标定。
//    * 文字：Qt 5 在 Windows 上默认用 GDI 光栅化字形。GDI+ 自己的文字排版字距偏松、
//      笔画偏细，与 Qt 版差异明显，因此文字改用 GDI 渲染成灰度覆盖率蒙版，
//      再按颜色与 alpha 合成到预乘位图上——字形、字距与 Qt 版一致。
//      图形（圆角矩形、图标、渐变）仍用 GDI+ 绘制。
// ============================================================================

#pragma once

#include "common.h"

namespace todo {

class Surface
{
public:
    ~Surface() { release(); }

    /// 保证至少有 w x h 像素；像素区宽度恰为 w（行跨度 = w * 4）
    void ensure(int w, int h);
    /// 收缩到恰好 w x h（空闲时调用，归还多余内存）
    void shrinkTo(int w, int h);
    void release();
    void clear();

    HDC dc() const { return dc_; }
    uint32_t *bits() const { return bits_; }
    int width() const { return w_; }
    int height() const { return h_; }

private:
    void allocate(int w, int h);

    HDC dc_ = nullptr;
    HBITMAP bmp_ = nullptr;
    HGDIOBJ old_ = nullptr;
    uint32_t *bits_ = nullptr;
    int w_ = 0, h_ = 0;
    int capH_ = 0;
};

/// 一次绘制所需的上下文：GDI+ 图形对象 + 目标位图 + 缩放 + 当前裁剪区（逻辑坐标）
struct Canvas
{
    Surface &surface;
    Gdiplus::Graphics &g;
    float scale;
    Gdiplus::RectF clip;

    /// 同时设置 GDI+ 与文字绘制的裁剪区
    void setClip(const Gdiplus::RectF &r)
    {
        clip = r;
        g.SetClip(r);
    }
};

/// 投影用的矩形（物理像素）
struct ShadowRect
{
    float x, y, w, h;
};

/// 把若干矩形的柔和投影写入 surface（应在绘制内容之前调用）。
/// tau 为衰减长度（物理像素），strength 为边缘处的 alpha 系数。
void paintShadows(Surface &surface, const std::vector<ShadowRect> &rects, float tau, float strength);

/// 圆角矩形路径
void roundRectPath(Gdiplus::GraphicsPath &path, const Gdiplus::RectF &r, float radius);

void fillRoundRect(Gdiplus::Graphics &g, const Gdiplus::RectF &r, float radius, Argb color);

/// 在矩形内侧描 1px 边框。withBottom 为 false 时不画底边
/// （对应 Qt 版卡片 "border-bottom: 0px" 的样式）
void strokeRoundRect(Gdiplus::Graphics &g, const Gdiplus::RectF &r, float radius, Argb color, bool withBottom = true);

// ---------------------------------------------------------------------------
//  字体与文字
// ---------------------------------------------------------------------------
enum class FontId { SNormal, SBold, MBold };

class Fonts
{
public:
    static Fonts &instance();

    void init();
    void release();

    /// 按缩放系数重建各字号的 GDI 字体（DPI 变化时调用）
    void setScale(float scale);
    float scale() const { return scale_; }

    /// 与 Qt QFontMetrics::height() 一致的单行高度（逻辑像素；ascent、descent 分别取整后相加）
    float lineHeight(FontId id) const;

    /// 单行文字宽度（逻辑像素）
    float textWidth(const std::wstring &text, FontId id) const;

    /// 按宽度自动换行：中日韩文字可在任意字间断开，西文在空格处断开，
    /// 行首不放置结束标点（，。、等）
    std::vector<std::wstring> wrap(const std::wstring &text, FontId id, float width) const;

    int wrappedLines(const std::wstring &text, FontId id, float width) const
    {
        return static_cast<int>(wrap(text, id, width).size());
    }

    /// 绘制文字（逻辑坐标）。默认左上对齐、不换行
    void draw(Canvas &canvas, const std::wstring &text, FontId id, const Gdiplus::RectF &rect, Argb color,
              bool wrap = false, bool centerH = false, bool centerV = false);

private:
    static constexpr int kDesignSize = 2048;

    Fonts() = default;
    void ensureScratch(int w, int h);

    /// 每个字符结束处的累计设计字宽（物理像素）
    std::vector<float> advances(const wchar_t *text, int length, FontId id) const;

    float scale_ = 1.0f;
    HFONT fonts_[3] = {nullptr, nullptr, nullptr};       ///< 实际字号，用于光栅化
    HFONT designFonts_[3] = {nullptr, nullptr, nullptr}; ///< 2048px，用于度量
    int ascentPx_[3] = {0, 0, 0};
    float lineHeights_[3] = {19, 19, 26};
    HDC measureDc_ = nullptr;

    // 光栅化文字用的临时灰度位图，按需增长
    HDC scratchDc_ = nullptr;
    HBITMAP scratchBmp_ = nullptr;
    HGDIOBJ scratchOld_ = nullptr;
    uint32_t *scratchBits_ = nullptr;
    int scratchW_ = 0, scratchH_ = 0;
};

} // namespace todo
