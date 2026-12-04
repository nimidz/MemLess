#include "config.h"
#include "memory.h"
#include "resource.h"
#include <commctrl.h>
#include <shlobj.h>
#include <stdio.h>

static BOOL g_isPortable = FALSE;
static WCHAR g_portableDir[MAX_PATH] = {0};

void SetPortableMode(LPCWSTR portableDir)
{
    if (portableDir && portableDir[0])
    {
        g_isPortable = TRUE;
        wcsncpy(g_portableDir, portableDir, MAX_PATH - 1);
        g_portableDir[MAX_PATH - 1] = L'\0';
    }
}

BOOL IsPortableMode(void)
{
    return g_isPortable;
}

static void GetIniPath(WCHAR *outPath, DWORD cch)
{
    WCHAR exePath[MAX_PATH] = {0};
    WCHAR appData[MAX_PATH] = {0};
    WCHAR *slash;

    if (g_isPortable && g_portableDir[0])
    {
        _snwprintf(outPath, cch, L"%s\\MemLess.ini", g_portableDir);
        outPath[cch - 1] = L'\0';
        return;
    }

    GetModuleFileNameW(NULL, exePath, MAX_PATH);
    if ((wcsstr(exePath, L"\\Program Files\\") || wcsstr(exePath, L"\\Program Files (x86)\\")) &&
        SUCCEEDED(SHGetFolderPathW(NULL, CSIDL_APPDATA, NULL, 0, appData)))
    {
        WCHAR dir[MAX_PATH];
        _snwprintf(dir, MAX_PATH, L"%s\\MemLess", appData);
        dir[MAX_PATH - 1] = L'\0';
        CreateDirectoryW(dir, NULL);
        _snwprintf(outPath, cch, L"%s\\MemLess.ini", dir);
        outPath[cch - 1] = L'\0';
        return;
    }

    slash = wcsrchr(exePath, L'\\');
    if (slash)
    {
        *(slash + 1) = L'\0';
        _snwprintf(outPath, cch, L"%sMemLess.ini", exePath);
        outPath[cch - 1] = L'\0';
    }
    else
    {
        wcsncpy(outPath, L"MemLess.ini", cch - 1);
        outPath[cch - 1] = L'\0';
    }
}

void ResetAppConfigDefaults(AppConfig *cfg)
{
    if (!cfg)
        return;
    cfg->flushFlags = MEM_FLUSH_WORKING_SET | MEM_FLUSH_SYSTEM_CACHE | MEM_FLUSH_MODIFIED_LIST |
                      MEM_FLUSH_STANDBY_LIST | MEM_FLUSH_LOW_STANDBY;
    cfg->autoCleanEnabled = FALSE;
    cfg->autoCleanPercentEnabled = FALSE;
    cfg->autoCleanPercent = 90;
    cfg->autoCleanIntervalEnabled = FALSE;
    cfg->autoCleanIntervalMin = 30;

    cfg->startWithWindows = FALSE;
    cfg->startMinimized = TRUE;
    cfg->alwaysOnTop = FALSE;
    cfg->showBalloon = TRUE;
    cfg->confirmBeforeClean = FALSE;
    cfg->pauseOnFullscreen = TRUE;
    cfg->checkUpdates = TRUE;

    cfg->hotkeyEnabled = FALSE;
    cfg->hotkeyCode = MAKEWORD('F', HOTKEYF_CONTROL | HOTKEYF_ALT);

    cfg->trayWarnPercent = 65;
    cfg->trayCritPercent = 85;
    cfg->trayNormalColor = RGB(28, 132, 68);
    cfg->trayWarnColor = RGB(202, 128, 12);
    cfg->trayCritColor = RGB(192, 42, 42);
    wcsncpy(cfg->trayFontName, L"Segoe UI", LF_FACESIZE - 1);
    cfg->trayFontName[LF_FACESIZE - 1] = L'\0';
    cfg->trayFontSize = 9;
    cfg->trayFontBold = TRUE;
    cfg->trayIconStyle = 0;
    cfg->trayLeftClick = TRAY_ACT_OPEN;
    cfg->trayMiddleClick = TRAY_ACT_FLUSH;
    cfg->autoRefreshProcesses = TRUE;
    cfg->overviewExpanded = TRUE;
    cfg->whitelist[0] = L'\0';
    wcsncpy(cfg->language, L"English", 47);
    cfg->language[47] = L'\0';
}

void LoadAppConfig(AppConfig *cfg)
{
    WCHAR ini[MAX_PATH];
    AppConfig def;

    if (!cfg)
        return;

    ResetAppConfigDefaults(&def);
    GetIniPath(ini, MAX_PATH);

    cfg->flushFlags = (DWORD)GetPrivateProfileIntW(L"Flush", L"Flags", (INT)def.flushFlags, ini);
    cfg->autoCleanEnabled = GetPrivateProfileIntW(L"AutoClean", L"Enabled", def.autoCleanEnabled, ini) != 0;
    cfg->autoCleanPercentEnabled =
        GetPrivateProfileIntW(L"AutoClean", L"UsePercent", def.autoCleanPercentEnabled, ini) != 0;
    cfg->autoCleanPercent =
        (DWORD)GetPrivateProfileIntW(L"AutoClean", L"ThresholdPercent", (INT)def.autoCleanPercent, ini);
    cfg->autoCleanIntervalEnabled =
        GetPrivateProfileIntW(L"AutoClean", L"UseInterval", def.autoCleanIntervalEnabled, ini) != 0;
    cfg->autoCleanIntervalMin =
        (DWORD)GetPrivateProfileIntW(L"AutoClean", L"IntervalMinutes", (INT)def.autoCleanIntervalMin, ini);

    if (cfg->autoCleanPercent < 30)
        cfg->autoCleanPercent = 30;
    if (cfg->autoCleanPercent > 99)
        cfg->autoCleanPercent = 99;
    if (cfg->autoCleanIntervalMin < 1)
        cfg->autoCleanIntervalMin = 1;

    cfg->startWithWindows = g_isPortable ? FALSE : (GetPrivateProfileIntW(L"General", L"StartWithWindows", def.startWithWindows, ini) != 0);
    cfg->startMinimized = GetPrivateProfileIntW(L"General", L"StartMinimized", def.startMinimized, ini) != 0;
    cfg->alwaysOnTop = GetPrivateProfileIntW(L"General", L"AlwaysOnTop", def.alwaysOnTop, ini) != 0;
    cfg->showBalloon = GetPrivateProfileIntW(L"General", L"ShowBalloon", def.showBalloon, ini) != 0;
    cfg->confirmBeforeClean = GetPrivateProfileIntW(L"General", L"ConfirmClean", def.confirmBeforeClean, ini) != 0;
    cfg->pauseOnFullscreen = GetPrivateProfileIntW(L"General", L"PauseOnFullscreen", def.pauseOnFullscreen, ini) != 0;
    cfg->checkUpdates = GetPrivateProfileIntW(L"General", L"CheckUpdates", def.checkUpdates, ini) != 0;

    cfg->hotkeyEnabled = GetPrivateProfileIntW(L"General", L"HotkeyEnabled", def.hotkeyEnabled, ini) != 0;
    cfg->hotkeyCode = (DWORD)GetPrivateProfileIntW(L"General", L"HotkeyCode", (INT)def.hotkeyCode, ini);

    cfg->trayWarnPercent = (DWORD)GetPrivateProfileIntW(L"Tray", L"WarnPercent", (INT)def.trayWarnPercent, ini);
    cfg->trayCritPercent = (DWORD)GetPrivateProfileIntW(L"Tray", L"CritPercent", (INT)def.trayCritPercent, ini);
    cfg->trayNormalColor = (COLORREF)GetPrivateProfileIntW(L"Tray", L"NormalColor", (INT)def.trayNormalColor, ini);
    cfg->trayWarnColor = (COLORREF)GetPrivateProfileIntW(L"Tray", L"WarnColor", (INT)def.trayWarnColor, ini);
    cfg->trayCritColor = (COLORREF)GetPrivateProfileIntW(L"Tray", L"CritColor", (INT)def.trayCritColor, ini);
    GetPrivateProfileStringW(L"Tray", L"FontName", def.trayFontName, cfg->trayFontName, LF_FACESIZE, ini);
    cfg->trayFontSize = (int)GetPrivateProfileIntW(L"Tray", L"FontSize", def.trayFontSize, ini);
    if (cfg->trayFontSize < 6) cfg->trayFontSize = 6;
    if (cfg->trayFontSize > 16) cfg->trayFontSize = 16;
    cfg->trayFontBold = GetPrivateProfileIntW(L"Tray", L"FontBold", def.trayFontBold, ini) != 0;
    cfg->trayIconStyle = (int)GetPrivateProfileIntW(L"Tray", L"IconStyle", def.trayIconStyle, ini);
    cfg->trayLeftClick = (int)GetPrivateProfileIntW(L"Tray", L"LeftClick", def.trayLeftClick, ini);
    cfg->trayMiddleClick = (int)GetPrivateProfileIntW(L"Tray", L"MiddleClick", def.trayMiddleClick, ini);
    cfg->autoRefreshProcesses =
        GetPrivateProfileIntW(L"General", L"AutoRefreshProcesses", def.autoRefreshProcesses, ini) != 0;
    cfg->overviewExpanded = GetPrivateProfileIntW(L"General", L"OverviewExpanded", def.overviewExpanded, ini) != 0;

    GetPrivateProfileStringW(L"Flush", L"Whitelist", L"", cfg->whitelist, 512, ini);
    GetPrivateProfileStringW(L"General", L"Language", def.language, cfg->language, 48, ini);
}

static void WriteIntIni(LPCWSTR section, LPCWSTR key, DWORD val, LPCWSTR ini)
{
    WCHAR buf[32];
    _snwprintf(buf, 32, L"%lu", val);
    buf[31] = L'\0';
    WritePrivateProfileStringW(section, key, buf, ini);
}

void SaveAppConfig(const AppConfig *cfg)
{
    WCHAR ini[MAX_PATH];
    if (!cfg)
        return;

    GetIniPath(ini, MAX_PATH);

    WriteIntIni(L"Flush", L"Flags", cfg->flushFlags, ini);
    WritePrivateProfileStringW(L"Flush", L"Whitelist", cfg->whitelist, ini);

    WriteIntIni(L"AutoClean", L"Enabled", cfg->autoCleanEnabled ? 1 : 0, ini);
    WriteIntIni(L"AutoClean", L"UsePercent", cfg->autoCleanPercentEnabled ? 1 : 0, ini);
    WriteIntIni(L"AutoClean", L"ThresholdPercent", cfg->autoCleanPercent, ini);
    WriteIntIni(L"AutoClean", L"UseInterval", cfg->autoCleanIntervalEnabled ? 1 : 0, ini);
    WriteIntIni(L"AutoClean", L"IntervalMinutes", cfg->autoCleanIntervalMin, ini);

    WriteIntIni(L"General", L"StartWithWindows", cfg->startWithWindows ? 1 : 0, ini);
    WriteIntIni(L"General", L"StartMinimized", cfg->startMinimized ? 1 : 0, ini);
    WriteIntIni(L"General", L"AlwaysOnTop", cfg->alwaysOnTop ? 1 : 0, ini);
    WriteIntIni(L"General", L"ShowBalloon", cfg->showBalloon ? 1 : 0, ini);
    WriteIntIni(L"General", L"ConfirmClean", cfg->confirmBeforeClean ? 1 : 0, ini);
    WriteIntIni(L"General", L"PauseOnFullscreen", cfg->pauseOnFullscreen ? 1 : 0, ini);
    WriteIntIni(L"General", L"CheckUpdates", cfg->checkUpdates ? 1 : 0, ini);
    WriteIntIni(L"General", L"HotkeyEnabled", cfg->hotkeyEnabled ? 1 : 0, ini);
    WriteIntIni(L"General", L"HotkeyCode", cfg->hotkeyCode, ini);
    WriteIntIni(L"General", L"AutoRefreshProcesses", cfg->autoRefreshProcesses ? 1 : 0, ini);
    WriteIntIni(L"General", L"OverviewExpanded", cfg->overviewExpanded ? 1 : 0, ini);
    WritePrivateProfileStringW(L"General", L"Language", cfg->language, ini);

    WriteIntIni(L"Tray", L"WarnPercent", cfg->trayWarnPercent, ini);
    WriteIntIni(L"Tray", L"CritPercent", cfg->trayCritPercent, ini);
    WriteIntIni(L"Tray", L"NormalColor", (DWORD)cfg->trayNormalColor, ini);
    WriteIntIni(L"Tray", L"WarnColor", (DWORD)cfg->trayWarnColor, ini);
    WriteIntIni(L"Tray", L"CritColor", (DWORD)cfg->trayCritColor, ini);
    WritePrivateProfileStringW(L"Tray", L"FontName", cfg->trayFontName, ini);
    WriteIntIni(L"Tray", L"FontSize", (DWORD)cfg->trayFontSize, ini);
    WriteIntIni(L"Tray", L"FontBold", cfg->trayFontBold ? 1 : 0, ini);
    WriteIntIni(L"Tray", L"IconStyle", (DWORD)cfg->trayIconStyle, ini);
    WriteIntIni(L"Tray", L"LeftClick", (DWORD)cfg->trayLeftClick, ini);
    WriteIntIni(L"Tray", L"MiddleClick", (DWORD)cfg->trayMiddleClick, ini);
    WritePrivateProfileStringW(NULL, NULL, NULL, ini);
}

static BOOL RunHiddenCmd(LPWSTR cmdLine)
{
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    DWORD exitCode = 1;

    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    ZeroMemory(&pi, sizeof(pi));

    if (!CreateProcessW(NULL, cmdLine, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi))
    {
        return FALSE;
    }
    WaitForSingleObject(pi.hProcess, 5000);
    GetExitCodeProcess(pi.hProcess, &exitCode);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return (exitCode == 0);
}

BOOL SetStartWithWindows(BOOL enable)
{
    HKEY hKey = NULL;
    LONG rc;
    WCHAR rawPath[MAX_PATH];
    WCHAR cmd[MAX_PATH + 160];

    GetModuleFileNameW(NULL, rawPath, MAX_PATH);

    wcscpy(cmd, L"schtasks.exe /Delete /TN \"MemLessAdmin\" /F");
    RunHiddenCmd(cmd);

    if (!enable)
    {
        wcscpy(cmd, L"schtasks.exe /Delete /TN \"MemLess\" /F");
        RunHiddenCmd(cmd);
        if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_SET_VALUE,
                          &hKey) == ERROR_SUCCESS)
        {
            RegDeleteValueW(hKey, L"MemLess");
            RegCloseKey(hKey);
        }
        return TRUE;
    }

    _snwprintf(cmd, MAX_PATH + 160,
               L"schtasks.exe /Create /TN \"MemLess\" /TR \"\\\"%s\\\"\" /SC ONCE /SD 01/01/2000 /ST 00:00 /RL HIGHEST /F",
               rawPath);
    cmd[MAX_PATH + 159] = L'\0';
    if (!RunHiddenCmd(cmd))
        return FALSE;

    {
        WCHAR exeVal[MAX_PATH + 32];
        rc = RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_SET_VALUE,
                           &hKey);
        if (rc != ERROR_SUCCESS)
            return FALSE;

        _snwprintf(exeVal, MAX_PATH + 32, L"\"%s\" --run-task", rawPath);
        exeVal[MAX_PATH + 31] = L'\0';

        rc = RegSetValueExW(hKey, L"MemLess", 0, REG_SZ, (const BYTE *)exeVal,
                            (DWORD)((wcslen(exeVal) + 1) * sizeof(WCHAR)));
        RegCloseKey(hKey);
        return (rc == ERROR_SUCCESS);
    }
}

void ApplyGlobalHotkey(HWND hwnd, BOOL enable, DWORD hotkeyCode)
{
    UnregisterHotKey(hwnd, HOTKEY_FLUSH_ID);
    if (enable && LOBYTE(hotkeyCode) != 0)
    {
        UINT mods = 0;
        BYTE hkMod = HIBYTE(hotkeyCode);
        if (hkMod & HOTKEYF_SHIFT)
            mods |= MOD_SHIFT;
        if (hkMod & HOTKEYF_CONTROL)
            mods |= MOD_CONTROL;
        if (hkMod & HOTKEYF_ALT)
            mods |= MOD_ALT;
        if (hkMod & HOTKEYF_EXT)
            mods |= MOD_WIN;
        RegisterHotKey(hwnd, HOTKEY_FLUSH_ID, mods, LOBYTE(hotkeyCode));
    }
}
