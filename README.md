# My-TODOs（Win32 原生版）

[ChinaIceF/My-TODOs](https://github.com/ChinaIceF/My-TODOs) 的 Windows 原生实现。
原项目是基于作者自己的 [PyQt-SiliconUI](https://github.com/ChinaIceF/PyQt-SiliconUI)
编写的桌面待办小工具；本仓库先把它移植为 C++ / Qt，又用 Win32 + GDI/GDI+ 从头重写，
界面改为 Windows 11 的 Fluent 风格（Acrylic 磨砂、Segoe Fluent Icons、系统强调色），
内存占用只有 Qt 版的约 1/5。

---

## 1. 构建

只需要 Visual Studio（或 Visual Studio 生成工具）中的 MSVC，**不需要 Qt**：

```powershell
win32\build.bat
```

脚本会通过 `vswhere` 查找并初始化 MSVC 环境；也可以在 "x64 Native Tools Command Prompt" 中运行。
也可以使用 CMake：

```powershell
cmake -S win32 -B build -G Ninja
cmake --build build
```

产物是单个 `MyTODOs.exe`（约 275 KB，静态链接 CRT，不依赖任何 DLL）。
构建时只在输出目录**没有** `options.ini` / `todos.ini` 时才复制默认文件，
重新编译不会覆盖已有的待办与设置。

---

## 2. 运行与操作

程序读取同目录下的 `options.ini`、`todos.ini` 与 `done.ini`（程序目录必须可写，不要放在 `Program Files` 下）。
任何改动——增删待办、切换设置、拖动窗口——都会**立即**原子写盘，不依赖正常退出。
`options.ini` 与 `todos.ini` 的格式与 Python 原版、Qt 版完全相同，可以直接互换使用；
`done.ini` 是本版新增的已完成记录。

* **拖动** 窗口空白处移动窗口，带指数缓动；开启"锁定位置"后松手会弹回原位。
  头部面板始终完整留在屏幕的工作区内，拖不出屏幕，也不会压住任务栏
* **自动展开方向**：头部下方放不下展开的面板、而上方空间更大时，面板改为向上展开（头部位置不动）
* **"N个待办事项"** 折叠 / 展开待办列表
* **添加按钮** 打开"添加新待办"面板，输入后点 ✓ 确认（支持中文输入法）
* **菜单按钮** 打开"设置"面板：深色模式、锁定位置
* 在列表中**勾选**条目后，**把鼠标移出面板**即完成，条目移入"已完成"；标题行右侧的"全部完成"确认后一次性完成全部
* **右键待办**→"修改"：在"修改待办"面板中改写内容，确认后原位替换；取消或收起面板则不改动
* **时钟按钮** 打开"已完成"面板：按完成时间倒序列出，点条目右侧的 ↶ 恢复为待办、删除按钮删除这条记录（需确认），标题行右侧的"全部清除"清空全部记录（需确认）；条目多时用滚轮滚动。
  记录默认保留 365 天，可在 `options.ini` 中修改 `COMPLETED_KEEP_DAYS`（小于等于 0 表示永久保留）
* **退出**：在头部面板上**右键** →"退出程序"；也可以用托盘图标右键菜单
* 窗口不在任务栏显示：**托盘图标**左键显示 / 隐藏窗口

### 外观

* **Windows 11（22H2 及以上）**：面板与右键菜单使用 Acrylic 磨砂背景，图标使用系统自带的
  Segoe Fluent Icons，强调色跟随系统设置；关闭"设置 > 个性化 > 颜色 > 透明效果"后自动改为不透明背景
* **其他系统**：不透明背景，图标退回内置的 SVG 图形，布局与交互完全相同
* 调试用环境变量：`MYTODOS_NO_ACRYLIC=1` 关闭磨砂，`MYTODOS_NO_FLUENT=1` 改用 SVG 图标

---

## 3. 与 Qt 版的对比（本机实测，同一份数据，各运行 3 次取平均）

| | Qt 版 | Win32 原生版 |
| --- | --- | --- |
| 任务管理器"内存"（专用工作集） | 8.85 MB | **1.84 MB** |
| 提交的专用字节 | 10.28 MB | **3.74 MB** |
| 空闲 CPU | 0 | 0 |
| 分发体积 | exe + Qt DLL 约 20 MB | **单个 exe 约 275 KB** |

---

## 4. 目录结构

```
.
├── LICENSE                  GPL-3.0（继承自原项目）
├── resources/
│   ├── options.ini          默认设置
│   ├── todos.ini            默认待办（空）
│   └── icons/*.svg          从原版 icons.dat 解出的图标（可读副本，程序不直接使用）
└── win32/
    ├── build.bat            MSVC 一键构建
    ├── CMakeLists.txt       CMake 构建
    ├── cmake/
    │   └── copy_if_missing.cmake
    └── src/
        ├── main.cpp         入口：DPI 感知、切换工作目录、GDI+ 初始化
        ├── app.*            主窗口：布局（含展开方向）、绘制、交互、托盘、输入框
        ├── backdrop.*       Acrylic 磨砂底板窗口
        ├── menu.*           Win 11 风格右键菜单
        ├── confirm.*        Win 11 风格确认弹窗
        ├── system.*         系统版本、透明效果开关、强调色
        ├── gfx.*            预乘 alpha 位图、解析式阴影、圆角矩形、DirectWrite 文字
        ├── tooltip.*        跟随光标的提示窗
        ├── icons.*          8 个图标的 SVG path 数据与 path 解析器（含椭圆弧转贝塞尔）
        ├── anim.h           指数缓动动画（对应 SiliconUI 的 SiExpAnimation）
        ├── storage.*        ini 与已完成记录的读写：临时文件 + MoveFileEx 原子替换
        └── theme.*          Fluent 深浅两套配色
```

---

## 5. 实现要点

* **分层窗口**：整个窗口是一个 `WS_EX_LAYERED` 窗口，所有内容画进一块预乘 alpha 位图后
  用 `UpdateLayeredWindow` 提交，没有子控件。布局使用逻辑像素（与原版源码中的数字一一对应），
  按显示器缩放比例（Per-Monitor V2）渲染。
* **阴影**：不做逐帧离屏模糊，而是按矩形解析计算——模糊核对矩形的响应可分离为 f(x)·g(y)，
  多个矩形线性叠加——直接写入像素，不需要额外缓冲。衰减参数由 Qt 版截图实测标定。
* **文字**：用 DirectWrite 排版（自然度量、Unicode 断行规则）并以对称自然模式光栅化为
  256 级灰度覆盖率蒙版，再按颜色合成到位图上，边缘平滑程度与原版一致。
  GDI+ 自带的文字字距偏松、笔画偏细；GDI 的灰度抗锯齿灰阶少、笔画贴像素网格，
  小字号下边缘发毛，因此都没有采用。DirectWrite 只依赖 DWrite.dll，实测仅增加约 0.04 MB。
* **不用 Direct2D**：实测 Direct2D 即便指定软件渲染也会加载 D3D11 + WARP，多占约 2 MB。
* **磨砂**：每块面板下方各有一个只负责磨砂的弹出窗口（DWM 系统背景 `DWMSBT_TRANSIENTWINDOW`
  + Win 11 圆角），内容仍画在分层窗口里，卡片底色半透明。DWM 只给"激活"的窗口画磨砂，
  底板从不激活，因此强制保持非客户区的激活外观。磨砂由 DWM 绘制，几乎不增加本进程内存。
* **右键菜单**：自绘，结构与主窗口相同（磨砂底板 + 分层内容窗口），以模态消息循环运行，
  支持悬停、↑ / ↓ / Enter / Esc 与点击外部关闭。
* **输入框**：为了原生的中文输入法与编辑体验，"添加新待办"的输入框是一个叠放在面板上方的
  原生 `EDIT` 弹出窗口，边框与底色由主窗口绘制。
* **帧循环**：所有动画由唯一的计时器统一推进，没有动画时计时器停止；提示窗只在光标移动或
  动画未收敛时刷新，因此空闲时 CPU 为 0。
* **位置坐标**：`options.ini` 中的位置沿用 Qt 的逻辑坐标（每块屏幕原点保持物理坐标，屏内偏移
  除以该屏缩放系数），与 Qt 版互通；启动时若位置不在任何屏幕内，会拉回主屏右上角。

---

## 6. 致谢与许可

* 原项目：[ChinaIceF/My-TODOs](https://github.com/ChinaIceF/My-TODOs)，作者 **霏泠Ice**
* 界面框架：[ChinaIceF/PyQt-SiliconUI](https://github.com/ChinaIceF/PyQt-SiliconUI)
* 图标：[FlatIcon](https://flaticon.com)

本项目沿用原项目的 **GNU General Public License v3.0**（见 `LICENSE`），转载时需注明原项目链接。
