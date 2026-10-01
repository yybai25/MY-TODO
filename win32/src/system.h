// ============================================================================
//  system.h
//
//  与系统外观相关的探测：
//
//    * Acrylic 磨砂：需要 Windows 11 22H2（内部版本 22621）起的 DWM 系统背景，
//      且"设置 > 个性化 > 颜色 > 透明效果"处于开启状态；
//    * 强调色：读取系统强调色调色板，按深浅主题取 Win 11 控件使用的那一档；
//    * Fluent 图标是否可用由 Fonts::hasIconFont() 判断（系统里有没有 Segoe Fluent Icons）。
//
//  环境变量 MYTODOS_NO_ACRYLIC / MYTODOS_NO_FLUENT 设为 1 时强制关闭对应特性，
//  便于在 Windows 11 上检查 Windows 10 的回退效果。
// ============================================================================

#pragma once

#include "common.h"

namespace todo {

/// Windows 内部版本号（RtlGetVersion，不受兼容性清单影响）
DWORD windowsBuild();

/// 是否启用磨砂背景
bool acrylicEnabled();

/// 环境变量为 "1" 时返回 true
bool envFlag(const wchar_t *name);

/// 系统强调色（不透明 ARGB）：浅色主题取 Dark1，深色主题取 Light2，与 Win 11 控件一致
Argb systemAccent(bool dark);

} // namespace todo
