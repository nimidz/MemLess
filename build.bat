@echo off
setlocal enabledelayedexpansion

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
    echo [ERROR] vswhere.exe not found.
    exit /b 1
)

for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do (
    set "VS_PATH=%%i"
)

if "%VS_PATH%"=="" (
    echo [ERROR] Visual Studio Build Tools not found.
    exit /b 1
)

call "%VS_PATH%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
if errorlevel 1 (
    echo [ERROR] Failed to initialize MSVC environment.
    exit /b 1
)

if not exist build mkdir build

echo [1/3] Compiling resources...
rc.exe /nologo /fo build\resource.res res\resource.rc
if errorlevel 1 exit /b 1

echo [2/3] Compiling C sources (Target: Windows 7 SP1+)...
cl.exe /nologo /W3 /O2 /MT /DUNICODE /D_UNICODE /D_WIN32_WINNT=0x0601 /DWINVER=0x0601 /D_CRT_SECURE_NO_WARNINGS /I"src" /I"res" /Fobuild\ /c src\main.c src\privilege.c src\memory.c src\config.c src\tray.c src\ui.c src\settings.c src\benchmark.c
if errorlevel 1 exit /b 1

echo [3/3] Linking MemLess.exe...
link.exe /nologo /SUBSYSTEM:WINDOWS /OUT:build\MemLess.exe ^
    build\main.obj build\privilege.obj build\memory.obj build\config.obj build\tray.obj build\ui.obj build\settings.obj build\benchmark.obj build\resource.res ^
    user32.lib gdi32.lib comctl32.lib shell32.lib advapi32.lib psapi.lib ole32.lib comdlg32.lib
if errorlevel 1 exit /b 1

echo.
echo [SUCCESS] Built build\MemLess.exe
for %%A in (build\MemLess.exe) do echo Size: %%~zA bytes
endlocal

