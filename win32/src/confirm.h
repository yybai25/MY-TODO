// ============================================================================
//  confirm.h
//
//  Windows 11 ContentDialog 风格的确认弹窗：标题、说明文字、强调色的主按钮与
//  "取消"按钮。结构与右键菜单相同（磨砂底板 + 分层内容窗口），模态运行。
//
//  操作：Enter 确认，Esc / 点击弹窗外部 / 弹窗失去激活 视为取消。
// ============================================================================

#pragma once

#include "theme.h"

namespace todo {

struct ConfirmText
{
    std::wstring title;
    std::wstring message;
    std::wstring confirm; ///< 主按钮文字
};

/// 弹出确认框，水平居中于 centerX、垂直居中于 centerY（物理像素），确认返回 true
bool showConfirm(HINSTANCE instance, POINT center, const ConfirmText &text, const Palette &palette, float scale);

} // namespace todo
