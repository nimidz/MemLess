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

echo [1/5] Compiling app resources...
rc.exe /nologo /fo build\resource.res res\resource.rc
if errorlevel 1 exit /b 1

echo [2/5] Compiling MemLess C sources (Target: Windows 7 SP1+, 31 languages)...
cl.exe /nologo /utf-8 /W3 /O2 /MT /DUNICODE /D_UNICODE /D_WIN32_WINNT=0x0601 /DWINVER=0x0601 /D_CRT_SECURE_NO_WARNINGS /I"src" /I"res" /Fobuild\ /c src\main.c src\privilege.c src\memory.c src\config.c src\tray.c src\ui.c src\settings.c src\benchmark.c src\i18n.c src\updater.c
if errorlevel 1 exit /b 1

echo [3/5] Linking MemLess.exe...
link.exe /nologo /SUBSYSTEM:WINDOWS /OUT:build\MemLess.exe ^
    build\main.obj build\privilege.obj build\memory.obj build\config.obj build\tray.obj build\ui.obj build\settings.obj build\benchmark.obj build\i18n.obj build\updater.obj build\resource.res ^
    user32.lib gdi32.lib comctl32.lib shell32.lib advapi32.lib psapi.lib ole32.lib comdlg32.lib winhttp.lib
if errorlevel 1 exit /b 1

echo [4/5] Compiling 3-slide Installer (MemLess-Setup.exe)...
rc.exe /nologo /fo build\installer.res installer\installer.rc
if errorlevel 1 exit /b 1
cl.exe /nologo /utf-8 /W3 /O2 /MT /DUNICODE /D_UNICODE /D_WIN32_WINNT=0x0601 /DWINVER=0x0601 /D_CRT_SECURE_NO_WARNINGS /I"installer" /I"src" /Fobuild\ /c installer\installer.c
if errorlevel 1 exit /b 1
link.exe /nologo /SUBSYSTEM:WINDOWS /OUT:build\MemLess-Setup.exe ^
    build\installer.obj build\i18n.obj build\installer.res ^
    user32.lib gdi32.lib comctl32.lib shell32.lib advapi32.lib ole32.lib uuid.lib
if errorlevel 1 exit /b 1

echo [5/5] Preparing GitHub Release binaries...
copy /y build\MemLess.exe build\MemLess.v1.0.0-Portable.exe >nul
if errorlevel 1 exit /b 1
copy /y build\MemLess-Setup.exe build\MemLess.v1.0.0-Setup.exe >nul
if errorlevel 1 exit /b 1

echo.
echo [SUCCESS] Built:
for %%A in (build\MemLess.exe build\MemLess-Setup.exe build\MemLess.v1.0.0-Portable.exe build\MemLess.v1.0.0-Setup.exe) do echo   %%A (%%~zA bytes)
endlocal
