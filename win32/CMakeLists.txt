cmake_minimum_required(VERSION 3.16)

# My-TODOs 的 Win32 原生版：只依赖系统自带的 user32 / gdi32 / GDI+ / shell32 / shcore，
# 不需要 Qt。也可以不用 CMake，直接运行同目录下的 build.bat。

# 必须在 project() 之前设置：MSVC 工具链会在 project() 中把未指定的构建类型默认为 Debug
if(NOT DEFINED CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type")
endif()

project(MyTODOsNative LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 静态链接 CRT，产物是单个 exe，不依赖 VC 运行库
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

add_executable(MyTODOs WIN32
    src/main.cpp
    src/app.cpp
    src/tooltip.cpp
    src/gfx.cpp
    src/icons.cpp
    src/storage.cpp
    src/theme.cpp
    src/system.cpp
    src/backdrop.cpp
    src/menu.cpp
    src/confirm.cpp
)

target_compile_definitions(MyTODOs PRIVATE UNICODE _UNICODE)
if(MSVC)
    target_compile_options(MyTODOs PRIVATE /utf-8 /W4)
endif()
target_link_libraries(MyTODOs PRIVATE user32 gdi32 gdiplus dwrite shell32 shcore dwmapi advapi32)

# 只在目标文件不存在时复制：输出目录里的 ini 是用户的真实数据
add_custom_command(TARGET MyTODOs POST_BUILD
    COMMAND ${CMAKE_COMMAND}
            -DSRC=${CMAKE_CURRENT_SOURCE_DIR}/../resources/options.ini
            -DDST=$<TARGET_FILE_DIR:MyTODOs>/options.ini
            -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/copy_if_missing.cmake
    COMMAND ${CMAKE_COMMAND}
            -DSRC=${CMAKE_CURRENT_SOURCE_DIR}/../resources/todos.ini
            -DDST=$<TARGET_FILE_DIR:MyTODOs>/todos.ini
            -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/copy_if_missing.cmake
)
