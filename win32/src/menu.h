// ============================================================================
//  menu.h
//
//  Windows 11 风格的右键菜单，取代系统的 TrackPopupMenu（后者没有磨砂、
//  没有图标，深色模式下仍是白色）。
//
//  结构与主窗口相同：一块 Acrylic 底板（Backdrop）+ 叠在上面的分层内容窗口，
//  没有磨砂时内容窗口自己画不透明底色。和 TrackPopupMenu 一样以模态方式运行：
//  在自己的消息循环里等待选择，返回所选项的 id，取消时返回 0。
//
//  操作：鼠标悬停高亮、单击选择；↑ / ↓ 移动、Enter 选择、Esc 取消；
//  点击菜单外部或菜单失去激活时取消。
// ============================================================================

#pragma once

#include "icons.h"
#include "theme.h"

namespace todo {

struct MenuItem
{
    int id = 0;               ///< 选中后返回的值；分隔线为 0
    std::wstring text;
    Icon icon = Icon::None;
    bool separator = false;
};

/// 在屏幕坐标 at（物理像素）处弹出菜单，返回所选 id，取消返回 0
int showPopupMenu(HINSTANCE instance, POINT at, const std::vector<MenuItem> &items, const Palette &palette,
                  float scale);

} // namespace todo
