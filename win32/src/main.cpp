// ============================================================================
//  main.cpp
//
//  程序入口。与 Qt 版一样把工作目录切到可执行文件所在目录，
//  因此 options.ini / todos.ini 始终与程序同目录，两个版本可以直接互换使用。
// ============================================================================

#include "app.h"

namespace {

void enterExecutableDirectory()
{
    wchar_t path[MAX_PATH] = {};
    const DWORD n = GetModuleFileNameW(nullptr, path, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) {
        return;
    }
    for (DWORD i = n; i > 0; --i) {
        if (path[i - 1] == L'\\' || path[i - 1] == L'/') {
            path[i - 1] = L'\0';
            break;
        }
    }
    SetCurrentDirectoryW(path);
}

} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int)
{
    // 按显示器缩放比例精确渲染（Per-Monitor V2）
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    enterExecutableDirectory();

    ULONG_PTR token = 0;
    Gdiplus::GdiplusStartupInput input;
    Gdiplus::GdiplusStartup(&token, &input, nullptr);

    int rc = 1;
    {
        todo::App app;
        if (app.init(instance)) {
            rc = app.run();
        }
    }

    Gdiplus::GdiplusShutdown(token);
    return rc;
}
