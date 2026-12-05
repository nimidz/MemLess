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

if not exist build mkdir build
if not exist build\x64 mkdir build\x64
if not exist build\x86 mkdir build\x86
if not exist build\arm64 mkdir build\arm64

set "SRC_FILES=src\main.c src\privilege.c src\memory.c src\config.c src\tray.c src\ui.c src\settings.c src\i18n.c src\theme.c src\updater.c"
set "LIBS=user32.lib gdi32.lib comctl32.lib shell32.lib advapi32.lib psapi.lib ole32.lib comdlg32.lib winhttp.lib"
set "ARM64_FLAG="

echo [1/6] Building MemLess x64...
call "%VS_PATH%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
if errorlevel 1 exit /b 1
rc.exe /nologo /fo build\x64\resource.res res\resource.rc
if errorlevel 1 exit /b 1
cl.exe /nologo /utf-8 /W3 /O2 /MT /DUNICODE /D_UNICODE /D_WIN32_WINNT=0x0601 /DWINVER=0x0601 /D_CRT_SECURE_NO_WARNINGS /I"src" /I"res" /Fobuild\x64\ /c %SRC_FILES%
if errorlevel 1 exit /b 1
link.exe /nologo /SUBSYSTEM:WINDOWS /OUT:build\MemLess-x64.exe ^
    build\x64\main.obj build\x64\privilege.obj build\x64\memory.obj build\x64\config.obj build\x64\tray.obj build\x64\ui.obj build\x64\settings.obj build\x64\i18n.obj build\x64\theme.obj build\x64\updater.obj build\x64\resource.res ^
    %LIBS%
if errorlevel 1 exit /b 1

if exist "%VS_PATH%\VC\Auxiliary\Build\vcvarsamd64_arm64.bat" (
    echo [2/6] Building MemLess ARM64...
    set "VSCMD_VER="
    set "VSCMD_ARG_TGT_ARCH="
    call "%VS_PATH%\VC\Auxiliary\Build\vcvarsamd64_arm64.bat" >nul 2>&1
    if not errorlevel 1 (
        rc.exe /nologo /fo build\arm64\resource.res res\resource.rc
        if errorlevel 1 exit /b 1
        cl.exe /nologo /utf-8 /W3 /O2 /MT /DUNICODE /D_UNICODE /D_WIN32_WINNT=0x0A00 /DWINVER=0x0A00 /D_CRT_SECURE_NO_WARNINGS /I"src" /I"res" /Fobuild\arm64\ /c %SRC_FILES%
        if errorlevel 1 exit /b 1
        link.exe /nologo /SUBSYSTEM:WINDOWS /OUT:build\MemLess-arm64.exe ^
            build\arm64\main.obj build\arm64\privilege.obj build\arm64\memory.obj build\arm64\config.obj build\arm64\tray.obj build\arm64\ui.obj build\arm64\settings.obj build\arm64\i18n.obj build\arm64\theme.obj build\arm64\updater.obj build\arm64\resource.res ^
            %LIBS%
        if errorlevel 1 exit /b 1
        set "ARM64_FLAG=/DHAS_ARM64"
    )
) else (
    echo [2/6] Skipping ARM64 - vcvarsamd64_arm64.bat not installed locally.
)

echo [3/6] Building MemLess x86 (32-bit)...
set "VSCMD_VER="
set "VSCMD_ARG_TGT_ARCH="
call "%VS_PATH%\VC\Auxiliary\Build\vcvars32.bat" >nul 2>&1
if errorlevel 1 exit /b 1
rc.exe /nologo /fo build\x86\resource.res res\resource.rc
if errorlevel 1 exit /b 1
cl.exe /nologo /utf-8 /W3 /O2 /MT /DUNICODE /D_UNICODE /D_WIN32_WINNT=0x0601 /DWINVER=0x0601 /D_CRT_SECURE_NO_WARNINGS /I"src" /I"res" /Fobuild\x86\ /c %SRC_FILES%
if errorlevel 1 exit /b 1
link.exe /nologo /SUBSYSTEM:WINDOWS /LARGEADDRESSAWARE /OUT:build\MemLess-x86.exe ^
    build\x86\main.obj build\x86\privilege.obj build\x86\memory.obj build\x86\config.obj build\x86\tray.obj build\x86\ui.obj build\x86\settings.obj build\x86\i18n.obj build\x86\theme.obj build\x86\updater.obj build\x86\resource.res ^
    %LIBS%
if errorlevel 1 exit /b 1

echo [4/6] Compressing payloads with LZX Cabinet...
(
echo .OPTION EXPLICIT
echo .Set CabinetNameTemplate=payloads.cab
echo .Set DiskDirectoryTemplate=build
echo .Set CompressionType=LZX
echo .Set CompressionMemory=21
echo .Set Cabinet=on
echo .Set Compress=on
echo .Set FolderSizeThreshold=5000000
echo "build\MemLess-x86.exe" "MemLess-x86.exe"
echo "build\MemLess-x64.exe" "MemLess-x64.exe"
if exist build\MemLess-arm64.exe echo "build\MemLess-arm64.exe" "MemLess-arm64.exe"
echo "LICENSE" "LICENSE.txt"
) > build\payloads.ddf
makecab.exe /F build\payloads.ddf >nul
if errorlevel 1 exit /b 1
del /f /q setup.inf setup.rpt >nul 2>&1

echo [5/6] Building Universal Setup and Portable Launchers...
rc.exe /nologo %ARM64_FLAG% /fo build\x86\installer.res installer\installer.rc
if errorlevel 1 exit /b 1
cl.exe /nologo /utf-8 /W3 /O2 /MT /DUNICODE /D_UNICODE /D_WIN32_WINNT=0x0601 /DWINVER=0x0601 /D_CRT_SECURE_NO_WARNINGS %ARM64_FLAG% /I"installer" /I"src" /Fobuild\x86\ /c installer\installer.c
if errorlevel 1 exit /b 1
link.exe /nologo /SUBSYSTEM:WINDOWS /OUT:build\MemLess-Setup.exe ^
    build\x86\installer.obj build\x86\i18n.obj build\x86\installer.res ^
    user32.lib gdi32.lib comctl32.lib shell32.lib advapi32.lib ole32.lib uuid.lib cabinet.lib
if errorlevel 1 exit /b 1

rc.exe /nologo %ARM64_FLAG% /fo build\x86\portable.res installer\portable.rc
if errorlevel 1 exit /b 1
cl.exe /nologo /utf-8 /W3 /O2 /MT /DUNICODE /D_UNICODE /D_WIN32_WINNT=0x0601 /DWINVER=0x0601 /D_CRT_SECURE_NO_WARNINGS %ARM64_FLAG% /I"installer" /I"src" /Fobuild\x86\ /c installer\portable.c
if errorlevel 1 exit /b 1
link.exe /nologo /SUBSYSTEM:WINDOWS /OUT:build\MemLess-Portable.exe ^
    build\x86\portable.obj build\x86\portable.res ^
    user32.lib shell32.lib cabinet.lib
if errorlevel 1 exit /b 1

echo [6/6] Preparing GitHub Release binaries...
copy /y build\MemLess-Setup.exe build\MemLess.v1.0.0-Setup.exe >nul
if errorlevel 1 exit /b 1
copy /y build\MemLess-Portable.exe build\MemLess.v1.0.0-Portable.exe >nul
if errorlevel 1 exit /b 1

for %%A in (build\payloads.cab build\MemLess.v1.0.0-Setup.exe build\MemLess.v1.0.0-Portable.exe) do echo   %%A (%%~zA bytes)
endlocal
