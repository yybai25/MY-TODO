@echo off
rem ===========================================================================
rem  build.bat - build My-TODOs (native Win32 version) with MSVC
rem
rem  Usage: run win32\build.bat from any command prompt. The script locates
rem         Visual Studio / Build Tools via vswhere and initialises MSVC,
rem         or it can be run from an "x64 Native Tools Command Prompt".
rem
rem  Output: win32\bin\MyTODOs.exe (static CRT, no runtime DLLs needed),
rem          plus options.ini / todos.ini copied ONLY when they do not exist
rem          (the files in bin\ are the user's real data).
rem ===========================================================================
setlocal
set "ROOT=%~dp0"

where cl >nul 2>&1
if not errorlevel 1 goto :build

set "VCVARS="
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if exist "%VSWHERE%" (
    for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VCVARS=%%i\VC\Auxiliary\Build\vcvars64.bat"
)
if not defined VCVARS if exist "D:\MyApps\VS BuildTools\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=D:\MyApps\VS BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if not defined VCVARS (
    echo MSVC not found. Install Visual Studio Build Tools or use the x64 Native Tools Command Prompt.
    exit /b 1
)
call "%VCVARS%" >nul

:build
if not exist "%ROOT%bin" mkdir "%ROOT%bin"
if not exist "%ROOT%obj" mkdir "%ROOT%obj"

cl /nologo /std:c++17 /O2 /MT /EHsc /utf-8 /W4 /DUNICODE /D_UNICODE ^
   /Fo"%ROOT%obj\\" /Fe"%ROOT%bin\MyTODOs.exe" ^
   "%ROOT%src\main.cpp" "%ROOT%src\app.cpp" "%ROOT%src\tooltip.cpp" "%ROOT%src\gfx.cpp" ^
   "%ROOT%src\icons.cpp" "%ROOT%src\storage.cpp" "%ROOT%src\theme.cpp" ^
   "%ROOT%src\system.cpp" "%ROOT%src\backdrop.cpp" "%ROOT%src\menu.cpp" "%ROOT%src\confirm.cpp" ^
   /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib gdiplus.lib dwrite.lib shell32.lib shcore.lib dwmapi.lib advapi32.lib
if errorlevel 1 exit /b 1

if not exist "%ROOT%bin\options.ini" copy "%ROOT%..\resources\options.ini" "%ROOT%bin\options.ini" >nul
if not exist "%ROOT%bin\todos.ini" copy "%ROOT%..\resources\todos.ini" "%ROOT%bin\todos.ini" >nul

echo Build OK: %ROOT%bin\MyTODOs.exe
endlocal
