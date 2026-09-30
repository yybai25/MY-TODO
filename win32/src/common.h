// ============================================================================
//  common.h
//
//  公共头文件：Win32 + GDI+。
//
//  GDI+ 的头文件依赖 min / max 宏，而 NOMINMAX 会把它们去掉，
//  因此在包含 gdiplus.h 之前把 std::min / std::max 引入 Gdiplus 命名空间。
// ============================================================================

#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <windows.h>
#include <objidl.h>

#include <algorithm>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace Gdiplus {
using std::max;
using std::min;
} // namespace Gdiplus
#include <gdiplus.h>

namespace todo {

/// 0xAARRGGBB
using Argb = uint32_t;

inline Gdiplus::Color toColor(Argb c)
{
    return Gdiplus::Color(static_cast<BYTE>(c >> 24), static_cast<BYTE>(c >> 16),
                          static_cast<BYTE>(c >> 8), static_cast<BYTE>(c));
}

} // namespace todo
