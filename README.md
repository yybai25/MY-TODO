# My-TODOs · Windows 桌面待办

My-TODOs 把待办列表收在桌面上的一条浮动面板里。点开就能记事，勾选后移开鼠标即可归档。完成的事项可以按时间回看，也可以一键恢复到列表。待办、历史和设置都保存在本机。

本项目是霏泠Ice 的 [My-TODOs](https://github.com/ChinaIceF/My-TODOs) 的 Windows 原生移植版，使用 C++17、Win32 和 DirectWrite 实现。程序使用系统托盘和原生中文输入法，支持深色模式、多显示器缩放和 Windows 11 磨砂背景。

## 下载

**[下载 MyTODOs.exe · Windows x64](https://github.com/yybai25/MY-TODO/releases/latest/download/MyTODOs.exe)** · [查看版本说明](https://github.com/yybai25/MY-TODO/releases/latest)

把下载的 `MyTODOs.exe` 放进一个可写的文件夹，双击即可使用。待办和设置保存在这个文件夹里。升级时，先从托盘退出程序，再用新版 EXE 替换旧文件，即可继续使用已有待办。

## 界面预览

以下界面使用演示待办和实色背景。勾选事项后，移开鼠标即可归档。在「已完成」中点击弯箭头，可以把它放回列表。

| 待办列表 · 浅色 | 已完成记录 · 深色 |
| --- | --- |
| ![浅色待办列表，其中一项已勾选、等待归档](docs/screenshots/todos-light.png) | ![深色已完成列表，显示完成时间、恢复与删除按钮](docs/screenshots/history-dark.png) |
| **外观与位置设置** | **新建待办** |
| ![设置中可切换深色模式和锁定窗口位置](docs/screenshots/settings-light.png) | ![新建待办的原生输入框，内有中文演示文字](docs/screenshots/editor-dark.png) |

## 构建与运行

在 Windows 上安装 Visual Studio 或 Visual Studio Build Tools，勾选「使用 C++ 的桌面开发」，包含 MSVC 和 Windows SDK。安装后在 PowerShell 中运行：

```powershell
git clone https://github.com/yybai25/MY-TODO.git
cd MY-TODO
.\win32\build.bat
.\win32\bin\MyTODOs.exe
```

构建脚本会查找 MSVC，并将可执行文件和默认配置放入 `win32\bin\`。程序静态链接 MSVC 运行库，可将这个目录复制到其他可写位置运行。再次构建时，脚本会保留目录里已有的待办和设置。

<details>
<summary>使用 CMake 和 Ninja 构建</summary>

在已初始化 MSVC 的 x64 开发者终端中，从仓库根目录运行以下命令。需要 CMake 3.16 或更高版本，以及 Ninja。

```powershell
cmake -S win32 -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
.\build\bin\MyTODOs.exe
```

</details>

## 日常操作

| 想做什么 | 如何操作 |
| --- | --- |
| 查看待办 | 点击头部的待办数量，展开或收起列表。 |
| 添加或修改 | 点击添加按钮输入内容，按 Enter 换行，点 ✓ 保存。右键已有待办，选择「修改」即可编辑原条目。 |
| 完成待办 | 勾选一项或多项，把鼠标移出面板后，勾选项会移入「已完成」。移出前可以取消勾选。列表标题右侧的「全部完成」可批量归档，执行前会要求确认。 |
| 查看或恢复历史 | 点击时钟按钮，按完成时间从新到旧查看。点击条目右侧的恢复按钮，将它放回待办列表。删除单条记录和「全部清除」都需要确认。 |
| 调整位置与外观 | 拖动头部空白处移动面板。在设置中可以锁定位置或切换深色模式。靠近屏幕底部时，列表可向上展开。 |
| 隐藏或退出 | 左键点击托盘图标可隐藏或显示面板。右键点击托盘图标或面板头部，选择「退出程序」。 |

Windows 11 22H2 及以上版本开启系统「透明效果」后，面板和右键菜单会使用 Acrylic 磨砂背景。关闭透明效果后使用实色背景。界面优先使用 Segoe Fluent Icons，缺少该字体时使用内置图标。

## 数据与备份

程序从 `MyTODOs.exe` 所在目录读写下列 UTF-8 文件。请选择当前用户有写入权限的目录，例如个人工具文件夹。

| 文件 | 内容 |
| --- | --- |
| `todos.ini` | 当前待办事项。新构建的默认列表为空。 |
| `done.ini` | 已完成事项及其完成时间。 |
| `options.ini` | 深色模式、位置锁定、窗口坐标和历史保留天数。 |

已完成记录默认保留 **365 天**。如需永久保留，退出程序，在 `options.ini` 中把 `COMPLETED_KEEP_DAYS` 设为 `0`，然后重新启动。备份或迁移时，退出程序并复制这三个文件即可。从 Python 或 Qt 版迁入时，可沿用原有的 `todos.ini` 和 `options.ini`。

## 源码导航

- [win32/src/app.cpp](win32/src/app.cpp) 实现主窗口、待办交互、输入框和系统托盘。
- [win32/src/gfx.cpp](win32/src/gfx.cpp) 负责图形与文字渲染，[backdrop.cpp](win32/src/backdrop.cpp) 负责 Acrylic 背景。
- [win32/src/storage.cpp](win32/src/storage.cpp) 负责配置、待办与完成记录的读写，每个文件通过临时文件替换保存。
- [resources/](resources/) 包含默认配置、空待办列表和上游图标的 SVG 副本。

<details>
<summary>渲染实现与内存占用</summary>

主窗口用 `UpdateLayeredWindow` 提交带透明通道的位图，文字由 DirectWrite 排版，磨砂背景由 DWM 绘制。动画共用一个计时器，动画结束后计时器停止。要检查外观回退效果，可在启动程序前设置环境变量 `MYTODOS_NO_ACRYLIC=1`（实色背景）或 `MYTODOS_NO_FLUENT=1`（内置图标）。

项目早期在同一台机器上用相同待办数据分别运行 Qt 版和 Win32 版，各取三次平均，得到以下内存读数。数值对应当时的构建和测试环境。

| 内存指标 | Qt 版 | Win32 版 |
| --- | ---: | ---: |
| 专用工作集 | 8.85 MB | 1.84 MB |
| 提交的专用字节 | 10.28 MB | 3.74 MB |

</details>

## 致谢与许可

原作由 **霏泠Ice** 使用 PyQt-SiliconUI 开发，本项目沿用原作的 GNU GPL v3.0 许可证。转载时请保留原作链接与署名。[原项目](https://github.com/ChinaIceF/My-TODOs) · [PyQt-SiliconUI](https://github.com/ChinaIceF/PyQt-SiliconUI) · [图标来源 Flaticon](https://www.flaticon.com/) · [许可证全文](LICENSE)
