#include <windows.h>
#include <tlhelp32.h>
#include <commctrl.h>
#include <shlobj.h>
#include <stdio.h>
#include "installer.h"
#include "cab_extract.h"
#include "../src/i18n.h"

#define MEMLESS_VERSION_STRW L"1.0.0"

#define WIZ_W 496
#define WIZ_H 356
#define HDR_H 58
#define HDR_ACCENT_W 104

#ifndef IMAGE_FILE_MACHINE_ARM64
#define IMAGE_FILE_MACHINE_ARM64 0xAA64
#endif

static HINSTANCE g_hInst = NULL;
static HFONT g_hFontNormal = NULL;
static HFONT g_hFontBold = NULL;
static HICON g_hWizIcon = NULL;
static HBRUSH g_hWhiteBrush = NULL;
static HBRUSH g_hFaceBrush = NULL;
static int g_curPage = 1;

static WCHAR g_installedDir[MAX_PATH] = {0};
static WCHAR g_installedExe[MAX_PATH] = {0};
static WCHAR g_installedUninst[MAX_PATH] = {0};

static HWND g_hTitle = NULL, g_hSubtitle = NULL, g_hBrand = NULL;
static HWND g_hBtnNext = NULL, g_hBtnCancel = NULL;

/* Page 1 */
static HWND g_hP1Desc = NULL, g_hP1LblLang = NULL, g_hP1ComboLang = NULL;
static HWND g_hP1LblDir = NULL, g_hP1EditDir = NULL, g_hP1BtnBrowse = NULL, g_hP1LblSpace = NULL;

/* Page 2 (Finish) */
static HWND g_hP2Thank = NULL, g_hP2ChkOpen = NULL, g_hP2ChkAutoStart = NULL;
static HWND g_hP2ChkDesktop = NULL, g_hP2ChkStartMenu = NULL;

/* Page 3 (Installing Progress) */
static HWND g_hP3Status = NULL, g_hP3Progress = NULL;

static LPCWSTR SelectPayloadExeName(BOOL *is64Bit)
{
    typedef BOOL(WINAPI * PFN_IsWow64Process2)(HANDLE, USHORT *, USHORT *);
    PFN_IsWow64Process2 pfnWow2 =
        (PFN_IsWow64Process2)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "IsWow64Process2");
    SYSTEM_INFO si;

    if (pfnWow2)
    {
        USHORT procMach = 0, natMach = 0;
        if (pfnWow2(GetCurrentProcess(), &procMach, &natMach))
        {
            if (natMach == IMAGE_FILE_MACHINE_ARM64)
            {
                if (is64Bit)
                    *is64Bit = TRUE;
#ifdef HAS_ARM64
                return L"MemLess-arm64.exe";
#else
                return L"MemLess-x64.exe";
#endif
            }
            if (natMach == 0x8664)
            {
                if (is64Bit)
                    *is64Bit = TRUE;
                return L"MemLess-x64.exe";
            }
            if (is64Bit)
                *is64Bit = FALSE;
            return L"MemLess-x86.exe";
        }
    }

    ZeroMemory(&si, sizeof(si));
    GetNativeSystemInfo(&si);
    if (si.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_AMD64 ||
        si.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_ARM64)
    {
        if (is64Bit)
            *is64Bit = TRUE;
        return L"MemLess-x64.exe";
    }
    if (is64Bit)
        *is64Bit = FALSE;
    return L"MemLess-x86.exe";
}

static void GetDefaultInstallDir(WCHAR *buf, DWORD cch)
{
    WCHAR progFiles[MAX_PATH] = {0};
    BOOL is64 = FALSE;
    SelectPayloadExeName(&is64);
    if (is64 && GetEnvironmentVariableW(L"ProgramW6432", progFiles, MAX_PATH) > 0)
        _snwprintf_s(buf, cch, _TRUNCATE, L"%s\\MemLess", progFiles);
    else if (SUCCEEDED(SHGetFolderPathW(NULL, CSIDL_PROGRAM_FILES, NULL, 0, progFiles)))
        _snwprintf_s(buf, cch, _TRUNCATE, L"%s\\MemLess", progFiles);
    else
        lstrcpynW(buf, L"C:\\Program Files\\MemLess", cch);
}

static void GetTargetIniPath(LPCWSTR installDir, WCHAR *outIni, DWORD cch)
{
    WCHAR appData[MAX_PATH] = {0};
    if ((wcsstr(installDir, L"\\Program Files\\") || wcsstr(installDir, L"\\Program Files (x86)\\") ||
         wcsstr(installDir, L"\\Program Files")) &&
        SUCCEEDED(SHGetFolderPathW(NULL, CSIDL_APPDATA, NULL, 0, appData)))
    {
        WCHAR cfgDir[MAX_PATH];
        _snwprintf_s(cfgDir, MAX_PATH, _TRUNCATE, L"%s\\MemLess", appData);
        CreateDirectoryW(cfgDir, NULL);
        _snwprintf_s(outIni, cch, _TRUNCATE, L"%s\\MemLess.ini", cfgDir);
    }
    else
    {
        _snwprintf_s(outIni, cch, _TRUNCATE, L"%s\\MemLess.ini", installDir);
    }
}

static void RunHiddenCmdW(LPCWSTR cmdLine)
{
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    WCHAR mutableCmd[MAX_PATH + 256];
    lstrcpynW(mutableCmd, cmdLine, MAX_PATH + 256);

    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    ZeroMemory(&pi, sizeof(pi));

    if (CreateProcessW(NULL, mutableCmd, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi))
    {
        WaitForSingleObject(pi.hProcess, 5000);
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
    }
}

static BOOL CreateShortcutW(LPCWSTR targetExe, LPCWSTR args, LPCWSTR shortcutPath, LPCWSTR desc)
{
    IShellLinkW *psl = NULL;
    IPersistFile *ppf = NULL;
    HRESULT hr = CoInitialize(NULL);
    BOOL ok = FALSE;

    if (SUCCEEDED(CoCreateInstance(&CLSID_ShellLink, NULL, CLSCTX_INPROC_SERVER, &IID_IShellLinkW, (void **)&psl)))
    {
        WCHAR workDir[MAX_PATH] = {0};
        WCHAR *slash;
        lstrcpynW(workDir, targetExe, MAX_PATH);
        slash = wcsrchr(workDir, L'\\');
        if (slash)
            *slash = L'\0';

        psl->lpVtbl->SetPath(psl, targetExe);
        if (args && args[0])
            psl->lpVtbl->SetArguments(psl, args);
        psl->lpVtbl->SetWorkingDirectory(psl, workDir);
        psl->lpVtbl->SetDescription(psl, desc);
        psl->lpVtbl->SetIconLocation(psl, targetExe, 0);

        if (SUCCEEDED(psl->lpVtbl->QueryInterface(psl, &IID_IPersistFile, (void **)&ppf)))
        {
            if (SUCCEEDED(ppf->lpVtbl->Save(ppf, shortcutPath, TRUE)))
                ok = TRUE;
            ppf->lpVtbl->Release(ppf);
        }
        psl->lpVtbl->Release(psl);
    }

    if (SUCCEEDED(hr))
        CoUninitialize();
    return ok;
}

static BOOL ExtractResourceToFile(UINT resId, LPCWSTR outPath)
{
    HRSRC hRes = FindResourceW(g_hInst, MAKEINTRESOURCEW(resId), RT_RCDATA);
    HGLOBAL hMem;
    const void *pData;
    DWORD sz, written = 0;
    HANDLE hFile;

    if (!hRes)
        return FALSE;
    hMem = LoadResource(g_hInst, hRes);
    if (!hMem)
        return FALSE;
    pData = LockResource(hMem);
    sz = SizeofResource(g_hInst, hRes);
    if (!pData || sz == 0)
        return FALSE;

    hFile = CreateFileW(outPath, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE)
        return FALSE;
    WriteFile(hFile, pData, sz, &written, NULL);
    CloseHandle(hFile);
    return (written == sz);
}

static void StopRunningInstances(void)
{
    HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    PROCESSENTRY32W pe;
    DWORD selfPid = GetCurrentProcessId();
    BOOL stoppedAny = FALSE;

    if (hSnap == INVALID_HANDLE_VALUE)
        return;

    ZeroMemory(&pe, sizeof(pe));
    pe.dwSize = sizeof(pe);
    if (Process32FirstW(hSnap, &pe))
    {
        do
        {
            if (pe.th32ProcessID != selfPid && _wcsicmp(pe.szExeFile, L"MemLess.exe") == 0)
            {
                HANDLE hProc = OpenProcess(PROCESS_TERMINATE | SYNCHRONIZE, FALSE, pe.th32ProcessID);
                if (hProc)
                {
                    if (TerminateProcess(hProc, 0))
                    {
                        WaitForSingleObject(hProc, 3000);
                        stoppedAny = TRUE;
                    }
                    CloseHandle(hProc);
                }
            }
        } while (Process32NextW(hSnap, &pe));
    }
    CloseHandle(hSnap);

    if (stoppedAny)
        Sleep(150);
}

static void ApplyInstallerLanguage(HWND hwnd)
{
    SetWindowTextW(g_hP1Desc, I18N_Get(STR_INST_W1_DESC));
    SetWindowTextW(g_hP1LblLang, I18N_Get(STR_LBL_LANGUAGE));
    SetWindowTextW(g_hP1LblDir, I18N_Get(STR_INST_DEST_DIR));
    SetWindowTextW(g_hP1BtnBrowse, I18N_Get(STR_INST_BROWSE));
    SetWindowTextW(g_hP1LblSpace, I18N_Get(STR_INST_SPACE_REQ));

    SetWindowTextW(g_hP2Thank, I18N_Get(STR_INST_FIN_THANK));
    SetWindowTextW(g_hP2ChkOpen, I18N_Get(STR_INST_OPT_OPEN));
    SetWindowTextW(g_hP2ChkAutoStart, I18N_Get(STR_INST_OPT_AUTOSTART));
    SetWindowTextW(g_hP2ChkDesktop, I18N_Get(STR_INST_OPT_DESKTOP));
    SetWindowTextW(g_hP2ChkStartMenu, I18N_Get(STR_INST_OPT_STARTMENU));

    SetWindowTextW(g_hBtnCancel, I18N_Get(STR_INST_CANCEL));
    if (g_curPage == 1)
    {
        SetWindowTextW(g_hTitle, I18N_Get(STR_INST_W1_TITLE));
        SetWindowTextW(g_hSubtitle, I18N_Get(STR_INST_W1_SUB));
        SetWindowTextW(g_hBtnNext, I18N_Get(STR_INST_INSTALL));
    }
    else if (g_curPage == 3)
    {
        SetWindowTextW(g_hTitle, I18N_Get(STR_INST_PROG_TITLE));
        SetWindowTextW(g_hSubtitle, I18N_Get(STR_INST_PROG_SUB));
        SetWindowTextW(g_hBtnNext, I18N_Get(STR_INST_INSTALL));
    }
    else
    {
        SetWindowTextW(g_hTitle, I18N_Get(STR_INST_FIN_TITLE));
        SetWindowTextW(g_hSubtitle, I18N_Get(STR_INST_FIN_SUB));
        SetWindowTextW(g_hBtnNext, I18N_Get(STR_INST_FINISH));
    }

    InvalidateRect(hwnd, NULL, TRUE);
}

static void ShowPage(HWND hwnd, int page)
{
    g_curPage = page;

    ShowWindow(g_hP1Desc, page == 1 ? SW_SHOW : SW_HIDE);
    ShowWindow(g_hP1LblLang, page == 1 ? SW_SHOW : SW_HIDE);
    ShowWindow(g_hP1ComboLang, page == 1 ? SW_SHOW : SW_HIDE);
    ShowWindow(g_hP1LblDir, page == 1 ? SW_SHOW : SW_HIDE);
    ShowWindow(g_hP1EditDir, page == 1 ? SW_SHOW : SW_HIDE);
    ShowWindow(g_hP1BtnBrowse, page == 1 ? SW_SHOW : SW_HIDE);
    ShowWindow(g_hP1LblSpace, page == 1 ? SW_SHOW : SW_HIDE);

    ShowWindow(g_hP2Thank, page == 2 ? SW_SHOW : SW_HIDE);
    ShowWindow(g_hP2ChkOpen, page == 2 ? SW_SHOW : SW_HIDE);
    ShowWindow(g_hP2ChkAutoStart, page == 2 ? SW_SHOW : SW_HIDE);
    ShowWindow(g_hP2ChkDesktop, page == 2 ? SW_SHOW : SW_HIDE);
    ShowWindow(g_hP2ChkStartMenu, page == 2 ? SW_SHOW : SW_HIDE);

    ShowWindow(g_hP3Status, page == 3 ? SW_SHOW : SW_HIDE);
    ShowWindow(g_hP3Progress, page == 3 ? SW_SHOW : SW_HIDE);

    ShowWindow(g_hBtnCancel, page == 1 ? SW_SHOW : SW_HIDE);
    EnableWindow(g_hBtnNext, page != 3);
    EnableWindow(g_hBtnCancel, page == 1);

    ApplyInstallerLanguage(hwnd);
    RedrawWindow(hwnd, NULL, NULL, RDW_ERASE | RDW_INVALIDATE | RDW_UPDATENOW | RDW_ALLCHILDREN);
}

static void SleepPump(DWORD totalMs)
{
    DWORD start = GetTickCount();
    MSG msg;
    while (GetTickCount() - start < totalMs)
    {
        while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        Sleep(25);
    }
}

static void SetInstallProgress(int pct, I18nKey statusKey)
{
    SetWindowTextW(g_hP3Status, I18N_Get(statusKey));
    SendMessageW(g_hP3Progress, PBM_SETPOS, (WPARAM)pct, 0);
}

static void RegisterUninstaller(LPCWSTR installDir, LPCWSTR exePath, LPCWSTR uninstPath)
{
    HKEY hKey;
    if (RegCreateKeyExW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\MemLess", 0,
                        NULL, 0, KEY_WRITE, NULL, &hKey, NULL) == ERROR_SUCCESS)
    {
        WCHAR uninstCmd[MAX_PATH + 32];
        DWORD dwOne = 1;
        _snwprintf_s(uninstCmd, MAX_PATH + 32, _TRUNCATE, L"\"%s\" --uninstall", uninstPath);
        RegSetValueExW(hKey, L"DisplayName", 0, REG_SZ, (const BYTE *)L"MemLess", 16);
        RegSetValueExW(hKey, L"DisplayVersion", 0, REG_SZ, (const BYTE *)MEMLESS_VERSION_STRW,
                       (DWORD)((lstrlenW(MEMLESS_VERSION_STRW) + 1) * sizeof(WCHAR)));
        RegSetValueExW(hKey, L"Publisher", 0, REG_SZ, (const BYTE *)L"MemLess Project", 32);
        RegSetValueExW(hKey, L"DisplayIcon", 0, REG_SZ, (const BYTE *)exePath,
                       (DWORD)((lstrlenW(exePath) + 1) * sizeof(WCHAR)));
        RegSetValueExW(hKey, L"InstallLocation", 0, REG_SZ, (const BYTE *)installDir,
                       (DWORD)((lstrlenW(installDir) + 1) * sizeof(WCHAR)));
        RegSetValueExW(hKey, L"UninstallString", 0, REG_SZ, (const BYTE *)uninstCmd,
                       (DWORD)((lstrlenW(uninstCmd) + 1) * sizeof(WCHAR)));
        RegSetValueExW(hKey, L"NoModify", 0, REG_DWORD, (const BYTE *)&dwOne, sizeof(dwOne));
        RegSetValueExW(hKey, L"NoRepair", 0, REG_DWORD, (const BYTE *)&dwOne, sizeof(dwOne));
        RegCloseKey(hKey);
    }
}

static BOOL PerformInstallFiles(HWND hwnd)
{
    WCHAR licPath[MAX_PATH] = {0};
    WCHAR selfExe[MAX_PATH] = {0};
    WCHAR iniPath[MAX_PATH] = {0};
    int langIdx;

    GetWindowTextW(g_hP1EditDir, g_installedDir, MAX_PATH);
    if (lstrlenW(g_installedDir) == 0)
        GetDefaultInstallDir(g_installedDir, MAX_PATH);

    langIdx = (int)SendMessageW(g_hP1ComboLang, CB_GETCURSEL, 0, 0);

    ShowPage(hwnd, 3);
    SetInstallProgress(15, STR_INST_STAT_STOPPING);
    StopRunningInstances();
    SleepPump(550);

    SetInstallProgress(45, STR_INST_STAT_EXTRACT);
    SHCreateDirectoryExW(hwnd, g_installedDir, NULL);
    _snwprintf_s(g_installedExe, MAX_PATH, _TRUNCATE, L"%s\\MemLess.exe", g_installedDir);
    _snwprintf_s(licPath, MAX_PATH, _TRUNCATE, L"%s\\LICENSE.txt", g_installedDir);
    _snwprintf_s(g_installedUninst, MAX_PATH, _TRUNCATE, L"%s\\Uninstall.exe", g_installedDir);

    if (!ExtractFromCabResource(g_hInst, IDR_PAYLOAD_CAB, SelectPayloadExeName(NULL), g_installedExe, licPath))
    {
        ShowPage(hwnd, 1);
        MessageBoxW(hwnd, L"Failed to extract MemLess.exe. Please run Setup as Administrator.", L"MemLess Setup",
                    MB_OK | MB_ICONERROR);
        return FALSE;
    }

    if (GetModuleFileNameW(NULL, selfExe, MAX_PATH))
        CopyFileW(selfExe, g_installedUninst, FALSE);
    SleepPump(550);

    SetInstallProgress(78, STR_INST_STAT_REG);
    RegisterUninstaller(g_installedDir, g_installedExe, g_installedUninst);

    GetTargetIniPath(g_installedDir, iniPath, MAX_PATH);
    WritePrivateProfileStringW(L"General", L"Language", I18N_GetLanguageName(langIdx), iniPath);
    WritePrivateProfileStringW(NULL, NULL, NULL, iniPath);
    SleepPump(500);

    SetInstallProgress(100, STR_INST_STAT_DONE);
    SleepPump(550);

    return TRUE;
}

static void PerformFinishActions(HWND hwnd)
{
    BOOL bOpen = (SendMessageW(g_hP2ChkOpen, BM_GETCHECK, 0, 0) == BST_CHECKED);
    BOOL bAutoStart = (SendMessageW(g_hP2ChkAutoStart, BM_GETCHECK, 0, 0) == BST_CHECKED);
    BOOL bDesktop = (SendMessageW(g_hP2ChkDesktop, BM_GETCHECK, 0, 0) == BST_CHECKED);
    BOOL bStartMenu = (SendMessageW(g_hP2ChkStartMenu, BM_GETCHECK, 0, 0) == BST_CHECKED);
    WCHAR iniPath[MAX_PATH] = {0};

    GetTargetIniPath(g_installedDir, iniPath, MAX_PATH);
    WritePrivateProfileStringW(L"General", L"StartWithWindows", bAutoStart ? L"1" : L"0", iniPath);
    WritePrivateProfileStringW(NULL, NULL, NULL, iniPath);

    RunHiddenCmdW(L"schtasks.exe /Delete /TN \"MemLessAdmin\" /F");
    {
        HKEY hRun;
        if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_WRITE,
                          &hRun) == ERROR_SUCCESS)
        {
            RegDeleteValueW(hRun, L"MemLess");
            RegCloseKey(hRun);
        }
    }
    if (bAutoStart)
    {
        WCHAR cmd[MAX_PATH + 160];
        _snwprintf_s(
            cmd, MAX_PATH + 160, _TRUNCATE,
            L"schtasks.exe /Create /TN \"MemLess\" /TR \"\\\"%s\\\"\" /SC ONLOGON /RL HIGHEST /F",
            g_installedExe);
        RunHiddenCmdW(cmd);
    }
    else
    {
        RunHiddenCmdW(L"schtasks.exe /Delete /TN \"MemLess\" /F");
    }

    if (bDesktop)
    {
        WCHAR desk[MAX_PATH] = {0}, lnk[MAX_PATH] = {0};
        if (SUCCEEDED(SHGetFolderPathW(NULL, CSIDL_DESKTOPDIRECTORY, NULL, 0, desk)))
        {
            _snwprintf_s(lnk, MAX_PATH, _TRUNCATE, L"%s\\MemLess.lnk", desk);
            CreateShortcutW(g_installedExe, NULL, lnk, L"MemLess Memory Optimizer");
        }
    }

    if (bStartMenu)
    {
        WCHAR sm[MAX_PATH] = {0}, smDir[MAX_PATH] = {0}, lnk[MAX_PATH] = {0};
        if (SUCCEEDED(SHGetFolderPathW(NULL, CSIDL_PROGRAMS, NULL, 0, sm)))
        {
            _snwprintf_s(smDir, MAX_PATH, _TRUNCATE, L"%s\\MemLess", sm);
            SHCreateDirectoryExW(hwnd, smDir, NULL);
            _snwprintf_s(lnk, MAX_PATH, _TRUNCATE, L"%s\\MemLess.lnk", smDir);
            CreateShortcutW(g_installedExe, NULL, lnk, L"MemLess Memory Optimizer");
            _snwprintf_s(lnk, MAX_PATH, _TRUNCATE, L"%s\\Uninstall MemLess.lnk", smDir);
            CreateShortcutW(g_installedUninst, L"--uninstall", lnk, L"Uninstall MemLess");
        }
    }

    if (bOpen)
        ShellExecuteW(NULL, L"open", g_installedExe, NULL, g_installedDir, SW_SHOWNORMAL);
}

static void PerformUninstall(void)
{
    WCHAR selfExe[MAX_PATH] = {0}, dir[MAX_PATH] = {0}, *slash;
    WCHAR path[MAX_PATH] = {0}, iniPath[MAX_PATH] = {0}, langName[48] = {0};
    WCHAR desk[MAX_PATH] = {0}, sm[MAX_PATH] = {0}, appData[MAX_PATH] = {0};
    HKEY hRun;

    if (GetModuleFileNameW(NULL, selfExe, MAX_PATH))
    {
        lstrcpynW(dir, selfExe, MAX_PATH);
        slash = wcsrchr(dir, L'\\');
        if (slash) *slash = L'\0';
        GetTargetIniPath(dir, iniPath, MAX_PATH);
        GetPrivateProfileStringW(L"General", L"Language", L"English", langName, 48, iniPath);
        I18N_SetLanguage(I18N_FindLanguage(langName));
    }

    if (MessageBoxW(NULL, I18N_Get(STR_UNINST_CONFIRM), I18N_Get(STR_UNINST_TITLE),
                    MB_OKCANCEL | MB_ICONQUESTION) != IDOK)
        return;

    StopRunningInstances();
    RunHiddenCmdW(L"schtasks.exe /Delete /TN \"MemLess\" /F");
    RunHiddenCmdW(L"schtasks.exe /Delete /TN \"MemLessAdmin\" /F");

    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_WRITE, &hRun) ==
        ERROR_SUCCESS)
    {
        RegDeleteValueW(hRun, L"MemLess");
        RegCloseKey(hRun);
    }

    RegDeleteKeyW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\MemLess");
    RegDeleteKeyW(HKEY_CURRENT_USER, L"Software\\MemLess");

    if (SUCCEEDED(SHGetFolderPathW(NULL, CSIDL_DESKTOPDIRECTORY, NULL, 0, desk)))
    {
        _snwprintf_s(path, MAX_PATH, _TRUNCATE, L"%s\\MemLess.lnk", desk);
        DeleteFileW(path);
    }
    if (SUCCEEDED(SHGetFolderPathW(NULL, CSIDL_PROGRAMS, NULL, 0, sm)))
    {
        _snwprintf_s(path, MAX_PATH, _TRUNCATE, L"%s\\MemLess\\MemLess.lnk", sm);
        DeleteFileW(path);
        _snwprintf_s(path, MAX_PATH, _TRUNCATE, L"%s\\MemLess\\Uninstall MemLess.lnk", sm);
        DeleteFileW(path);
        _snwprintf_s(path, MAX_PATH, _TRUNCATE, L"%s\\MemLess", sm);
        RemoveDirectoryW(path);
    }
    if (SUCCEEDED(SHGetFolderPathW(NULL, CSIDL_APPDATA, NULL, 0, appData)))
    {
        _snwprintf_s(path, MAX_PATH, _TRUNCATE, L"%s\\MemLess\\MemLess.ini", appData);
        DeleteFileW(path);
        _snwprintf_s(path, MAX_PATH, _TRUNCATE, L"%s\\MemLess", appData);
        RemoveDirectoryW(path);
    }

    if (GetModuleFileNameW(NULL, selfExe, MAX_PATH))
    {
        lstrcpynW(dir, selfExe, MAX_PATH);
        slash = wcsrchr(dir, L'\\');
        if (slash)
            *slash = L'\0';

        _snwprintf_s(path, MAX_PATH, _TRUNCATE, L"%s\\MemLess.exe", dir);
        DeleteFileW(path);
        _snwprintf_s(path, MAX_PATH, _TRUNCATE, L"%s\\LICENSE.txt", dir);
        DeleteFileW(path);
        _snwprintf_s(path, MAX_PATH, _TRUNCATE, L"%s\\MemLess.ini", dir);
        DeleteFileW(path);

        {
            WCHAR cleanupCmd[MAX_PATH * 2 + 128];
            _snwprintf_s(cleanupCmd, MAX_PATH * 2 + 128, _TRUNCATE,
                         L"cmd.exe /c ping 127.0.0.1 -n 2 >nul & del /f /q \"%s\" & rmdir \"%s\"", selfExe, dir);
            STARTUPINFOW si;
            PROCESS_INFORMATION pi;
            ZeroMemory(&si, sizeof(si));
            si.cb = sizeof(si);
            si.dwFlags = STARTF_USESHOWWINDOW;
            si.wShowWindow = SW_HIDE;
            ZeroMemory(&pi, sizeof(pi));
            if (CreateProcessW(NULL, cleanupCmd, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi))
            {
                CloseHandle(pi.hProcess);
                CloseHandle(pi.hThread);
            }
        }
    }

    MessageBoxW(NULL, I18N_Get(STR_UNINST_DONE), I18N_Get(STR_UNINST_TITLE), MB_OK | MB_ICONINFORMATION);
}

static LRESULT CALLBACK SetupWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_CREATE: {
        NONCLIENTMETRICSW ncm;
        WCHAR defDir[MAX_PATH] = {0};
        int i;

        ZeroMemory(&ncm, sizeof(ncm));
        ncm.cbSize = sizeof(ncm);
        SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0);
        ncm.lfMessageFont.lfHeight = -12;
        g_hFontNormal = CreateFontIndirectW(&ncm.lfMessageFont);
        ncm.lfMessageFont.lfWeight = FW_BOLD;
        g_hFontBold = CreateFontIndirectW(&ncm.lfMessageFont);

        g_hWhiteBrush = CreateSolidBrush(RGB(255, 255, 255));
        g_hFaceBrush = GetSysColorBrush(COLOR_BTNFACE);
        g_hWizIcon = (HICON)LoadImageW(g_hInst, MAKEINTRESOURCEW(IDI_SETUP_ICON), IMAGE_ICON, 40, 40, LR_DEFAULTCOLOR);

        g_hTitle = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_NOPREFIX, HDR_ACCENT_W + 14, 10,
                                 WIZ_W - HDR_ACCENT_W - 26, 20, hwnd, (HMENU)IDC_WIZ_TITLE, g_hInst, NULL);
        SendMessageW(g_hTitle, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);

        g_hSubtitle = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_NOPREFIX, HDR_ACCENT_W + 26, 30,
                                    WIZ_W - HDR_ACCENT_W - 38, 18, hwnd, (HMENU)IDC_WIZ_SUBTITLE, g_hInst, NULL);
        SendMessageW(g_hSubtitle, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        /* Page 1: Language & Destination */
        g_hP1Desc = CreateWindowW(L"STATIC", L"", WS_CHILD | SS_NOPREFIX, 20, 76, WIZ_W - 40, 82, hwnd,
                                  (HMENU)IDC_P1_DESC, g_hInst, NULL);
        SendMessageW(g_hP1Desc, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        g_hP1LblLang = CreateWindowW(L"STATIC", L"", WS_CHILD | SS_NOPREFIX, 20, 174, 124, 18, hwnd,
                                     (HMENU)IDC_P1_LBL_LANG, g_hInst, NULL);
        SendMessageW(g_hP1LblLang, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        g_hP1ComboLang = CreateWindowW(L"COMBOBOX", NULL, WS_CHILD | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL, 150,
                                       171, 324, 220, hwnd, (HMENU)IDC_P1_COMBO_LANG, g_hInst, NULL);
        SendMessageW(g_hP1ComboLang, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);
        for (i = 0; i < I18N_LANG_COUNT; i++)
            SendMessageW(g_hP1ComboLang, CB_ADDSTRING, 0, (LPARAM)I18N_GetLanguageName(i));
        SendMessageW(g_hP1ComboLang, CB_SETCURSEL, 0, 0);

        g_hP1LblDir = CreateWindowW(L"STATIC", L"", WS_CHILD | SS_NOPREFIX, 20, 212, 124, 18, hwnd,
                                    (HMENU)IDC_P1_LBL_DIR, g_hInst, NULL);
        SendMessageW(g_hP1LblDir, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        GetDefaultInstallDir(defDir, MAX_PATH);
        g_hP1EditDir = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", defDir, WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL, 150,
                                       209, 240, 22, hwnd, (HMENU)IDC_P1_EDIT_DIR, g_hInst, NULL);
        SendMessageW(g_hP1EditDir, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        g_hP1BtnBrowse = CreateWindowW(L"BUTTON", L"", WS_CHILD | WS_TABSTOP, 396, 208, 78, 24, hwnd,
                                       (HMENU)IDC_P1_BTN_BROWSE, g_hInst, NULL);
        SendMessageW(g_hP1BtnBrowse, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        g_hP1LblSpace = CreateWindowW(L"STATIC", L"", WS_CHILD | SS_NOPREFIX, 20, 250, 220, 34, hwnd,
                                      (HMENU)IDC_P1_LBL_SPACE, g_hInst, NULL);
        SendMessageW(g_hP1LblSpace, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        /* Page 2: Finish */
        g_hP2Thank = CreateWindowW(L"STATIC", L"", WS_CHILD | SS_NOPREFIX, 20, 76, WIZ_W - 40, 74, hwnd,
                                   (HMENU)IDC_P2_THANK, g_hInst, NULL);
        SendMessageW(g_hP2Thank, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        g_hP2ChkOpen = CreateWindowW(L"BUTTON", L"", WS_CHILD | WS_TABSTOP | BS_AUTOCHECKBOX, 24, 162, WIZ_W - 48, 22,
                                     hwnd, (HMENU)IDC_P2_CHK_OPEN, g_hInst, NULL);
        SendMessageW(g_hP2ChkOpen, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);
        SendMessageW(g_hP2ChkOpen, BM_SETCHECK, BST_CHECKED, 0);

        g_hP2ChkAutoStart = CreateWindowW(L"BUTTON", L"", WS_CHILD | WS_TABSTOP | BS_AUTOCHECKBOX, 24, 190, WIZ_W - 48,
                                          22, hwnd, (HMENU)IDC_P2_CHK_AUTOSTART, g_hInst, NULL);
        SendMessageW(g_hP2ChkAutoStart, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);
        SendMessageW(g_hP2ChkAutoStart, BM_SETCHECK, BST_CHECKED, 0);

        g_hP2ChkDesktop = CreateWindowW(L"BUTTON", L"", WS_CHILD | WS_TABSTOP | BS_AUTOCHECKBOX, 24, 218, WIZ_W - 48,
                                        22, hwnd, (HMENU)IDC_P2_CHK_DESKTOP, g_hInst, NULL);
        SendMessageW(g_hP2ChkDesktop, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);
        SendMessageW(g_hP2ChkDesktop, BM_SETCHECK, BST_CHECKED, 0);

        g_hP2ChkStartMenu = CreateWindowW(L"BUTTON", L"", WS_CHILD | WS_TABSTOP | BS_AUTOCHECKBOX, 24, 246, WIZ_W - 48,
                                          22, hwnd, (HMENU)IDC_P2_CHK_STARTMENU, g_hInst, NULL);
        SendMessageW(g_hP2ChkStartMenu, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);
        SendMessageW(g_hP2ChkStartMenu, BM_SETCHECK, BST_CHECKED, 0);

        /* Page 3: Installing Progress */
        g_hP3Status = CreateWindowW(L"STATIC", L"", WS_CHILD | SS_NOPREFIX, 20, 132, WIZ_W - 40, 22, hwnd,
                                    (HMENU)IDC_P3_STATUS, g_hInst, NULL);
        SendMessageW(g_hP3Status, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        g_hP3Progress = CreateWindowW(PROGRESS_CLASSW, NULL, WS_CHILD | PBS_SMOOTH, 20, 160, WIZ_W - 40, 22, hwnd,
                                      (HMENU)IDC_P3_PROGRESS, g_hInst, NULL);
        SendMessageW(g_hP3Progress, PBM_SETRANGE, 0, MAKELPARAM(0, 100));

        /* Footer */
        g_hBrand = CreateWindowW(L"STATIC", L"MemLess v" MEMLESS_VERSION_STRW, WS_CHILD | WS_VISIBLE | SS_NOPREFIX, 14,
                                 300, 110, 16, hwnd, (HMENU)IDC_WIZ_BRAND, g_hInst, NULL);
        SendMessageW(g_hBrand, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        g_hBtnNext = CreateWindowW(L"BUTTON", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON, 324, 322, 76,
                                   24, hwnd, (HMENU)IDC_WIZ_BTN_NEXT, g_hInst, NULL);
        SendMessageW(g_hBtnNext, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        g_hBtnCancel = CreateWindowW(L"BUTTON", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP, 408, 322, 76, 24, hwnd,
                                     (HMENU)IDC_WIZ_BTN_CANCEL, g_hInst, NULL);
        SendMessageW(g_hBtnCancel, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        ShowPage(hwnd, 1);
        return 0;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rcAccent = {0, 0, HDR_ACCENT_W, HDR_H};
        RECT rcWhite = {HDR_ACCENT_W, 0, WIZ_W, HDR_H};
        RECT rcSepTop = {0, HDR_H, WIZ_W, HDR_H + 2};
        RECT rcSepBot = {126, 307, WIZ_W - 12, 309};
        HBRUSH hAccent = CreateSolidBrush(RGB(0, 118, 212));

        FillRect(hdc, &rcAccent, hAccent);
        FillRect(hdc, &rcWhite, g_hWhiteBrush);
        DeleteObject(hAccent);

        if (g_hWizIcon)
            DrawIconEx(hdc, (HDR_ACCENT_W - 40) / 2, (HDR_H - 40) / 2, g_hWizIcon, 40, 40, 0, NULL, DI_NORMAL);

        DrawEdge(hdc, &rcSepTop, EDGE_ETCHED, BF_TOP);
        DrawEdge(hdc, &rcSepBot, EDGE_ETCHED, BF_TOP);

        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_CTLCOLORSTATIC: {
        HDC hdc = (HDC)wParam;
        HWND hCtl = (HWND)lParam;
        if (hCtl == g_hTitle || hCtl == g_hSubtitle)
        {
            SetBkMode(hdc, OPAQUE);
            SetBkColor(hdc, RGB(255, 255, 255));
            SetTextColor(hdc, RGB(20, 20, 20));
            return (LRESULT)g_hWhiteBrush;
        }
        if (hCtl == g_hBrand)
        {
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, GetSysColor(COLOR_GRAYTEXT));
            return (LRESULT)g_hFaceBrush;
        }
        SetBkMode(hdc, TRANSPARENT);
        return (LRESULT)g_hFaceBrush;
    }

    case WM_COMMAND: {
        WORD id = LOWORD(wParam);
        WORD code = HIWORD(wParam);
        if (id == IDC_P1_COMBO_LANG && code == CBN_SELCHANGE)
        {
            int idx = (int)SendMessageW(g_hP1ComboLang, CB_GETCURSEL, 0, 0);
            if (idx >= 0)
            {
                I18N_SetLanguage(idx);
                ApplyInstallerLanguage(hwnd);
            }
        }
        else if (id == IDC_P1_BTN_BROWSE)
        {
            BROWSEINFOW bi;
            LPITEMIDLIST pidl;
            ZeroMemory(&bi, sizeof(bi));
            bi.hwndOwner = hwnd;
            bi.lpszTitle = L"Select installation folder:";
            bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
            pidl = SHBrowseForFolderW(&bi);
            if (pidl)
            {
                WCHAR path[MAX_PATH] = {0};
                if (SHGetPathFromIDListW(pidl, path))
                    SetWindowTextW(g_hP1EditDir, path);
                CoTaskMemFree(pidl);
            }
        }
        else if (id == IDC_WIZ_BTN_NEXT)
        {
            if (g_curPage == 1)
            {
                if (PerformInstallFiles(hwnd))
                    ShowPage(hwnd, 2);
            }
            else
            {
                PerformFinishActions(hwnd);
                PostQuitMessage(0);
            }
        }
        else if (id == IDC_WIZ_BTN_CANCEL)
        {
            PostQuitMessage(0);
        }
        return 0;
    }

    case WM_DESTROY:
        if (g_hFontNormal)
            DeleteObject(g_hFontNormal);
        if (g_hFontBold)
            DeleteObject(g_hFontBold);
        if (g_hWhiteBrush)
            DeleteObject(g_hWhiteBrush);
        if (g_hWizIcon)
            DestroyIcon(g_hWizIcon);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static BOOL IsUninstallInvocation(LPCWSTR lpCmd)
{
    WCHAR selfPath[MAX_PATH] = {0}, *slash, *fname;
    if (lpCmd && wcsstr(lpCmd, L"--uninstall"))
        return TRUE;
    if (GetModuleFileNameW(NULL, selfPath, MAX_PATH))
    {
        slash = wcsrchr(selfPath, L'\\');
        fname = slash ? (slash + 1) : selfPath;
        if (_wcsicmp(fname, L"Uninstall.exe") == 0)
            return TRUE;
    }
    return FALSE;
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE hPrev, LPWSTR lpCmd, int nShow)
{
    WNDCLASSEXW wc;
    INITCOMMONCONTROLSEX icc;
    RECT rc = {0, 0, WIZ_W, WIZ_H};
    int sx, sy, ww, wh;
    HWND hwnd;
    MSG msg;

    UNREFERENCED_PARAMETER(hPrev);

    g_hInst = hInst;
    if (IsUninstallInvocation(lpCmd))
    {
        PerformUninstall();
        return 0;
    }

    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_WIN95_CLASSES;
    InitCommonControlsEx(&icc);

    I18N_SetLanguage(0);

    ZeroMemory(&wc, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = SetupWndProc;
    wc.hInstance = hInst;
    wc.hIcon = LoadIconW(hInst, MAKEINTRESOURCEW(IDI_SETUP_ICON));
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = L"MemLessSetupWnd";
    RegisterClassExW(&wc);

    AdjustWindowRect(&rc, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, FALSE);
    ww = rc.right - rc.left;
    wh = rc.bottom - rc.top;
    sx = (GetSystemMetrics(SM_CXSCREEN) - ww) / 2;
    sy = (GetSystemMetrics(SM_CYSCREEN) - wh) / 2;

    hwnd = CreateWindowExW(0, L"MemLessSetupWnd", L"MemLess v" MEMLESS_VERSION_STRW L" Setup",
                           WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN, sx, sy, ww, wh,
                           NULL, NULL, hInst, NULL);
    ShowWindow(hwnd, nShow);
    UpdateWindow(hwnd);

    while (GetMessageW(&msg, NULL, 0, 0) > 0)
    {
        if (!IsDialogMessageW(hwnd, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    return (int)msg.wParam;
}
