// ============================================================================
//  anim.h
//
//  指数缓动动画，对应 SiliconUI 的 SiExpAnimation。
//
//  每一帧：距离 d = 目标 - 当前；|d| <= bias 时直接到位，
//  否则前进 sign(d) * (|d| * factor + bias)。最多 4 个分量（位置、尺寸、ARGB 颜色）。
//
//  与 Qt 版每个动画各带一个 QTimer 不同，这里的动画只是数据，
//  由窗口的唯一帧计时器统一推进；没有活动的动画时计时器停止，空闲 CPU 为 0。
// ============================================================================

#pragma once

#include <cmath>

#include "common.h"

namespace todo {

namespace step {
constexpr double WIDGET_FACTOR = 1.0 / 4.0;         ///< 控件移动/尺寸/透明度/颜色
constexpr double WIDGET_BIAS = 1.0;
constexpr double OPACITY_BIAS = 0.01;
constexpr double BUTTON_OVERLAY_FACTOR = 1.0 / 8.0; ///< 按钮悬停/闪光叠层
constexpr double BUTTON_OVERLAY_BIAS = 0.2;
constexpr double SWITCH_FACTOR = 1.0 / 5.0;         ///< 开关拉杆
} // namespace step

struct ExpAnim
{
    double cur[4] = {0, 0, 0, 0};
    double tgt[4] = {0, 0, 0, 0};
    int n = 1;
    double factor = step::WIDGET_FACTOR;
    double bias = step::WIDGET_BIAS;

    ExpAnim() = default;
    ExpAnim(int components, double f, double b)
        : n(components)
        , factor(f)
        , bias(b)
    {
    }

    void setNowArray(const double *v)
    {
        for (int i = 0; i < n; ++i) {
            cur[i] = tgt[i] = v[i];
        }
    }
    void setNow(double v0, double v1 = 0)
    {
        const double v[4] = {v0, v1, 0, 0};
        setNowArray(v);
    }
    void setTargetArray(const double *v)
    {
        for (int i = 0; i < n; ++i) {
            tgt[i] = v[i];
        }
    }
    void setTarget(double v0, double v1 = 0)
    {
        const double v[4] = {v0, v1, 0, 0};
        setTargetArray(v);
    }
    bool active() const
    {
        for (int i = 0; i < n; ++i) {
            if (cur[i] != tgt[i]) {
                return true;
            }
        }
        return false;
    }

    void step()
    {
        for (int i = 0; i < n; ++i) {
            const double d = tgt[i] - cur[i];
            const double a = std::fabs(d);
            if (a <= bias) {
                cur[i] = tgt[i];
            } else {
                cur[i] += (d > 0 ? 1.0 : -1.0) * (a * factor + bias);
            }
        }
    }

    // ---- 颜色（分量顺序 A, R, G, B，取值 0~255，与 Qt 版 decodeColor 一致）----
    static void decode(Argb c, double *v)
    {
        v[0] = (c >> 24) & 0xFF;
        v[1] = (c >> 16) & 0xFF;
        v[2] = (c >> 8) & 0xFF;
        v[3] = c & 0xFF;
    }
    void setColorNow(Argb c)
    {
        double v[4];
        decode(c, v);
        setNowArray(v);
    }
    void setColorTarget(Argb c)
    {
        double v[4];
        decode(c, v);
        setTargetArray(v);
    }
    Argb color() const
    {
        auto ch = [](double x) { return static_cast<Argb>(std::max(0.0, std::min(255.0, x))); };
        return (ch(cur[0]) << 24) | (ch(cur[1]) << 16) | (ch(cur[2]) << 8) | ch(cur[3]);
    }
};

inline ExpAnim colorAnim(double factor = step::WIDGET_FACTOR, double bias = step::WIDGET_BIAS)
{
    return ExpAnim(4, factor, bias);
}

} // namespace todo
