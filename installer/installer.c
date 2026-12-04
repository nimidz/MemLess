#include <windows.h>
#include <tlhelp32.h>
#include <commctrl.h>
#include <shlobj.h>
#include <stdio.h>
#include "installer.h"
#include "../src/i18n.h"

#define MEMLESS_VERSION_STRW L"1.0.0"

#define WIZ_W 496
#define WIZ_H 356
#define HDR_H 58
#define HDR_ACCENT_W 104

static HINSTANCE g_hInst = NULL;
static HFONT g_hFontNormal = NULL;
static HFONT g_hFontBold = NULL;
static HICON g_hWizIcon = NULL;
static HBRUSH g_hWhiteBrush = NULL;
static HBRUSH g_hFaceBrush = NULL;
static int g_curSlide = 1;

static HWND g_hTitle = NULL, g_hSubtitle = NULL, g_hBrand = NULL;
static HWND g_hBtnBack = NULL, g_hBtnNext = NULL, g_hBtnCancel = NULL;

/* Slide 1 */
static HWND g_hS1Desc = NULL, g_hS1LblLang = NULL, g_hS1ComboLang = NULL;

/* Slide 2 */
static HWND g_hS2HintTop = NULL, g_hS2EditLic = NULL, g_hS2HintBot = NULL, g_hS2ChkAccept = NULL;

/* Slide 3 */
static HWND g_hS3HintTop = NULL, g_hS3LblDir = NULL, g_hS3EditDir = NULL, g_hS3BtnBrowse = NULL;
static HWND g_hS3LblSelect = NULL, g_hS3ListOpts = NULL, g_hS3LblSpace = NULL;

#ifndef IMAGE_FILE_MACHINE_ARM64
#define IMAGE_FILE_MACHINE_ARM64 0xAA64
#endif

static UINT SelectPayloadResourceId(BOOL *is64Bit)
{
    typedef BOOL (WINAPI *PFN_IsWow64Process2)(HANDLE, USHORT *, USHORT *);
    PFN_IsWow64Process2 pfnWow2 = (PFN_IsWow64Process2)GetProcAddress(
        GetModuleHandleW(L"kernel32.dll"), "IsWow64Process2");
    SYSTEM_INFO si;

    if (pfnWow2)
    {
        USHORT procMach = 0, natMach = 0;
        if (pfnWow2(GetCurrentProcess(), &procMach, &natMach))
        {
            if (natMach == IMAGE_FILE_MACHINE_ARM64)
            {
                if (is64Bit) *is64Bit = TRUE;
#ifdef HAS_ARM64
                return IDR_PAYLOAD_ARM64;
#else
                return IDR_PAYLOAD_X64;
#endif
            }
            if (natMach == 0x8664 /* IMAGE_FILE_MACHINE_AMD64 */)
            {
                if (is64Bit) *is64Bit = TRUE;
                return IDR_PAYLOAD_X64;
            }
            if (is64Bit) *is64Bit = FALSE;
            return IDR_PAYLOAD_X86;
        }
    }

    ZeroMemory(&si, sizeof(si));
    GetNativeSystemInfo(&si);
    if (si.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_AMD64 ||
        si.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_ARM64)
    {
        if (is64Bit) *is64Bit = TRUE;
        return IDR_PAYLOAD_X64;
    }
    if (is64Bit) *is64Bit = FALSE;
    return IDR_PAYLOAD_X86;
}

static void GetDefaultInstallDir(WCHAR *buf, DWORD cch)
{
    WCHAR progFiles[MAX_PATH] = {0};
    BOOL is64 = FALSE;
    SelectPayloadResourceId(&is64);
    if (is64 && GetEnvironmentVariableW(L"ProgramW6432", progFiles, MAX_PATH) > 0)
        _snwprintf_s(buf, cch, _TRUNCATE, L"%s\\MemLess", progFiles);
    else if (SUCCEEDED(SHGetFolderPathW(NULL, CSIDL_PROGRAM_FILES, NULL, 0, progFiles)))
        _snwprintf_s(buf, cch, _TRUNCATE, L"%s\\MemLess", progFiles);
    else
        lstrcpynW(buf, L"C:\\Program Files\\MemLess", cch);
}

static BOOL CreateShortcutW(LPCWSTR targetExe, LPCWSTR shortcutPath, LPCWSTR desc)
{
    IShellLinkW *psl = NULL;
    IPersistFile *ppf = NULL;
    HRESULT hr = CoInitialize(NULL);
    BOOL ok = FALSE;

    if (SUCCEEDED(CoCreateInstance(&CLSID_ShellLink, NULL, CLSCTX_INPROC_SERVER,
                                   &IID_IShellLinkW, (void **)&psl)))
    {
        WCHAR workDir[MAX_PATH] = {0};
        WCHAR *slash;
        lstrcpynW(workDir, targetExe, MAX_PATH);
        slash = wcsrchr(workDir, L'\\');
        if (slash) *slash = L'\0';

        psl->lpVtbl->SetPath(psl, targetExe);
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

    if (SUCCEEDED(hr)) CoUninitialize();
    return ok;
}

static BOOL ExtractResourceToFile(UINT resId, LPCWSTR outPath)
{
    HRSRC hRes = FindResourceW(g_hInst, MAKEINTRESOURCEW(resId), RT_RCDATA);
    HGLOBAL hMem;
    const void *pData;
    DWORD sz, written = 0;
    HANDLE hFile;

    if (!hRes) return FALSE;
    hMem = LoadResource(g_hInst, hRes);
    if (!hMem) return FALSE;
    pData = LockResource(hMem);
    sz = SizeofResource(g_hInst, hRes);
    if (!pData || sz == 0) return FALSE;

    hFile = CreateFileW(outPath, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE) return FALSE;
    WriteFile(hFile, pData, sz, &written, NULL);
    CloseHandle(hFile);
    return (written == sz);
}

static void LoadLicenseIntoEdit(HWND hEdit)
{
    HRSRC hRes = FindResourceW(g_hInst, MAKEINTRESOURCEW(IDR_PAYLOAD_LIC), RT_RCDATA);
    HGLOBAL hMem;
    const char *pUtf8;
    DWORD sz;
    int wlen;
    WCHAR *wbuf;
    WCHAR *crlfBuf;
    DWORD i, j = 0;

    if (!hRes) return;
    hMem = LoadResource(g_hInst, hRes);
    if (!hMem) return;
    pUtf8 = (const char *)LockResource(hMem);
    sz = SizeofResource(g_hInst, hRes);
    if (!pUtf8 || sz == 0) return;

    wlen = MultiByteToWideChar(CP_UTF8, 0, pUtf8, (int)sz, NULL, 0);
    wbuf = (WCHAR *)HeapAlloc(GetProcessHeap(), 0, (wlen + 1) * sizeof(WCHAR));
    if (!wbuf) return;
    MultiByteToWideChar(CP_UTF8, 0, pUtf8, (int)sz, wbuf, wlen);
    wbuf[wlen] = L'\0';

    crlfBuf = (WCHAR *)HeapAlloc(GetProcessHeap(), 0, (wlen * 2 + 1) * sizeof(WCHAR));
    if (crlfBuf)
    {
        for (i = 0; i < (DWORD)wlen; i++)
        {
            if (wbuf[i] == L'\n' && (i == 0 || wbuf[i - 1] != L'\r'))
                crlfBuf[j++] = L'\r';
            crlfBuf[j++] = wbuf[i];
        }
        crlfBuf[j] = L'\0';
        SetWindowTextW(hEdit, crlfBuf);
        HeapFree(GetProcessHeap(), 0, crlfBuf);
    }
    HeapFree(GetProcessHeap(), 0, wbuf);
}

static void PopulateOptionsList(void)
{
    static const BOOL defaults[5] = { TRUE, FALSE, TRUE, TRUE, TRUE };
    WCHAR labels[5][128];
    int i;
    BOOL saved[5];
    BOOL hasExisting = (ListView_GetItemCount(g_hS3ListOpts) == 5);

    for (i = 0; i < 5; i++)
        saved[i] = hasExisting ? ListView_GetCheckState(g_hS3ListOpts, i) : defaults[i];

    _snwprintf_s(labels[0], 128, _TRUNCATE, L"%s", I18N_Get(STR_CHK_STARTUP));
    _snwprintf_s(labels[1], 128, _TRUNCATE, L"%s", I18N_Get(STR_CHK_STARTUP_ADMIN));
    _snwprintf_s(labels[2], 128, _TRUNCATE, L"%s", I18N_Get(STR_INST_OPT_DESKTOP));
    _snwprintf_s(labels[3], 128, _TRUNCATE, L"%s", I18N_Get(STR_INST_OPT_STARTMENU));
    _snwprintf_s(labels[4], 128, _TRUNCATE, L"%s", I18N_Get(STR_INST_OPT_LAUNCH));

    ListView_DeleteAllItems(g_hS3ListOpts);
    for (i = 0; i < 5; i++)
    {
        LVITEMW lvi;
        ZeroMemory(&lvi, sizeof(lvi));
        lvi.mask = LVIF_TEXT;
        lvi.iItem = i;
        lvi.pszText = labels[i];
        ListView_InsertItem(g_hS3ListOpts, &lvi);
        ListView_SetCheckState(g_hS3ListOpts, i, saved[i]);
    }
}

static void ApplyInstallerLanguage(HWND hwnd)
{
    WCHAR backTxt[64];
    _snwprintf_s(backTxt, 64, _TRUNCATE, L"< %s", I18N_Get(STR_BTN_BACK));
    SetWindowTextW(g_hBtnBack, backTxt);

    if (g_curSlide == 3)
        SetWindowTextW(g_hBtnNext, I18N_Get(STR_INST_INSTALL));
    else
        SetWindowTextW(g_hBtnNext, I18N_Get(STR_INST_NEXT));

    SetWindowTextW(g_hBtnCancel, I18N_Get(STR_INST_CANCEL));
    SetWindowTextW(g_hS1LblLang, I18N_Get(STR_LBL_LANGUAGE));
    SetWindowTextW(g_hS2ChkAccept, I18N_Get(STR_INST_ACCEPT));
    SetWindowTextW(g_hS3LblDir, I18N_Get(STR_INST_DEST_DIR));
    SetWindowTextW(g_hS3BtnBrowse, I18N_Get(STR_INST_BROWSE));
    SetWindowTextW(g_hS3LblSelect, I18N_Get(STR_INST_OPT_SELECT));
    SetWindowTextW(g_hS3LblSpace, I18N_Get(STR_INST_SPACE_REQ));
    PopulateOptionsList();

    if (g_curSlide == 1)
    {
        SetWindowTextW(g_hTitle, I18N_Get(STR_INST_W1_TITLE));
        SetWindowTextW(g_hSubtitle, I18N_Get(STR_INST_W1_SUB));
    }
    else if (g_curSlide == 2)
    {
        SetWindowTextW(g_hTitle, I18N_Get(STR_INST_W2_TITLE));
        SetWindowTextW(g_hSubtitle, I18N_Get(STR_INST_W2_SUB));
    }
    else
    {
        SetWindowTextW(g_hTitle, I18N_Get(STR_INST_W3_TITLE));
        SetWindowTextW(g_hSubtitle, I18N_Get(STR_INST_W3_SUB));
    }

    InvalidateRect(hwnd, NULL, TRUE);
}

static void ShowSlide(HWND hwnd, int slide)
{
    g_curSlide = slide;

    ShowWindow(g_hS1Desc,      slide == 1 ? SW_SHOW : SW_HIDE);
    ShowWindow(g_hS1LblLang,   slide == 1 ? SW_SHOW : SW_HIDE);
    ShowWindow(g_hS1ComboLang, slide == 1 ? SW_SHOW : SW_HIDE);

    ShowWindow(g_hS2HintTop,   slide == 2 ? SW_SHOW : SW_HIDE);
    ShowWindow(g_hS2EditLic,   slide == 2 ? SW_SHOW : SW_HIDE);
    ShowWindow(g_hS2HintBot,   slide == 2 ? SW_SHOW : SW_HIDE);
    ShowWindow(g_hS2ChkAccept, slide == 2 ? SW_SHOW : SW_HIDE);

    ShowWindow(g_hS3HintTop,   slide == 3 ? SW_SHOW : SW_HIDE);
    ShowWindow(g_hS3LblDir,    slide == 3 ? SW_SHOW : SW_HIDE);
    ShowWindow(g_hS3EditDir,   slide == 3 ? SW_SHOW : SW_HIDE);
    ShowWindow(g_hS3BtnBrowse, slide == 3 ? SW_SHOW : SW_HIDE);
    ShowWindow(g_hS3LblSelect, slide == 3 ? SW_SHOW : SW_HIDE);
    ShowWindow(g_hS3ListOpts,  slide == 3 ? SW_SHOW : SW_HIDE);
    ShowWindow(g_hS3LblSpace,  slide == 3 ? SW_SHOW : SW_HIDE);

    EnableWindow(g_hBtnBack, slide > 1);
    if (slide == 2)
        EnableWindow(g_hBtnNext, SendMessageW(g_hS2ChkAccept, BM_GETCHECK, 0, 0) == BST_CHECKED);
    else
        EnableWindow(g_hBtnNext, TRUE);

    ApplyInstallerLanguage(hwnd);
    RedrawWindow(hwnd, NULL, NULL, RDW_ERASE | RDW_INVALIDATE | RDW_UPDATENOW | RDW_ALLCHILDREN);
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

static void PerformInstall(HWND hwnd)
{
    WCHAR dir[MAX_PATH] = {0};
    WCHAR exePath[MAX_PATH] = {0};
    WCHAR licPath[MAX_PATH] = {0};
    BOOL bStartup, bStartupUac, bDesktop, bStartMenu, bLaunch;
    int langIdx;

    GetWindowTextW(g_hS3EditDir, dir, MAX_PATH);
    if (lstrlenW(dir) == 0) GetDefaultInstallDir(dir, MAX_PATH);

    StopRunningInstances();

    SHCreateDirectoryExW(hwnd, dir, NULL);
    _snwprintf_s(exePath, MAX_PATH, _TRUNCATE, L"%s\\MemLess.exe", dir);
    _snwprintf_s(licPath, MAX_PATH, _TRUNCATE, L"%s\\LICENSE.txt", dir);

    if (!ExtractResourceToFile(SelectPayloadResourceId(NULL), exePath))
    {
        MessageBoxW(hwnd, L"Failed to extract MemLess.exe. Please run Setup as Administrator.",
                    L"MemLess Setup", MB_OK | MB_ICONERROR);
        return;
    }
    ExtractResourceToFile(IDR_PAYLOAD_LIC, licPath);

    langIdx = (int)SendMessageW(g_hS1ComboLang, CB_GETCURSEL, 0, 0);
    if (langIdx >= 0 && langIdx < I18N_LANG_COUNT)
    {
        HKEY hKey;
        if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\MemLess", 0, NULL, 0,
                            KEY_WRITE, NULL, &hKey, NULL) == ERROR_SUCCESS)
        {
            DWORD dwLang = (DWORD)langIdx;
            RegSetValueExW(hKey, L"Language", 0, REG_DWORD, (const BYTE *)&dwLang, sizeof(dwLang));
            RegCloseKey(hKey);
        }
    }

    bStartup    = ListView_GetCheckState(g_hS3ListOpts, 0);
    bStartupUac = ListView_GetCheckState(g_hS3ListOpts, 1);
    bDesktop    = ListView_GetCheckState(g_hS3ListOpts, 2);
    bStartMenu  = ListView_GetCheckState(g_hS3ListOpts, 3);
    bLaunch     = ListView_GetCheckState(g_hS3ListOpts, 4);

    if (bStartup)
    {
        HKEY hRun;
        if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run",
                          0, KEY_WRITE, &hRun) == ERROR_SUCCESS)
        {
            WCHAR cmd[MAX_PATH + 32];
            _snwprintf_s(cmd, MAX_PATH + 32, _TRUNCATE, L"\"%s\" --minimized", exePath);
            RegSetValueExW(hRun, L"MemLess", 0, REG_SZ, (const BYTE *)cmd,
                           (DWORD)((lstrlenW(cmd) + 1) * sizeof(WCHAR)));
            RegCloseKey(hRun);
        }
    }

    if (bStartupUac)
    {
        WCHAR params[MAX_PATH + 128];
        _snwprintf_s(params, MAX_PATH + 128, _TRUNCATE,
                     L"/Create /TN \"MemLessAdmin\" /TR \"\\\"%s\\\" --minimized\" /SC ONLOGON /RL HIGHEST /F",
                     exePath);
        ShellExecuteW(hwnd, L"open", L"schtasks.exe", params, NULL, SW_HIDE);
    }

    if (bDesktop)
    {
        WCHAR desk[MAX_PATH] = {0}, lnk[MAX_PATH] = {0};
        if (SUCCEEDED(SHGetFolderPathW(NULL, CSIDL_DESKTOPDIRECTORY, NULL, 0, desk)))
        {
            _snwprintf_s(lnk, MAX_PATH, _TRUNCATE, L"%s\\MemLess.lnk", desk);
            CreateShortcutW(exePath, lnk, L"MemLess Memory Optimizer");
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
            CreateShortcutW(exePath, lnk, L"MemLess Memory Optimizer");
        }
    }

    if (bLaunch)
        ShellExecuteW(NULL, L"open", exePath, NULL, dir, SW_SHOWNORMAL);

    MessageBoxW(hwnd, I18N_Get(STR_INST_DONE), L"MemLess Setup", MB_OK | MB_ICONINFORMATION);
    PostQuitMessage(0);
}

static LRESULT CALLBACK SetupWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_CREATE:
    {
        NONCLIENTMETRICSW ncm;
        WCHAR defDir[MAX_PATH] = {0};
        LVCOLUMNW lvc;
        int i;

        ZeroMemory(&ncm, sizeof(ncm));
        ncm.cbSize = sizeof(ncm);
        SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0);
        ncm.lfMessageFont.lfHeight = -12;
        g_hFontNormal = CreateFontIndirectW(&ncm.lfMessageFont);
        ncm.lfMessageFont.lfWeight = FW_BOLD;
        g_hFontBold = CreateFontIndirectW(&ncm.lfMessageFont);

        g_hWhiteBrush = CreateSolidBrush(RGB(255, 255, 255));
        g_hFaceBrush  = GetSysColorBrush(COLOR_BTNFACE);
        g_hWizIcon    = (HICON)LoadImageW(g_hInst, MAKEINTRESOURCEW(IDI_SETUP_ICON),
                                          IMAGE_ICON, 40, 40, LR_DEFAULTCOLOR);

        /* Header text on white right side */
        g_hTitle = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_NOPREFIX,
                                 HDR_ACCENT_W + 14, 10, WIZ_W - HDR_ACCENT_W - 26, 20,
                                 hwnd, (HMENU)IDC_WIZ_TITLE, g_hInst, NULL);
        SendMessageW(g_hTitle, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);

        g_hSubtitle = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_NOPREFIX,
                                    HDR_ACCENT_W + 26, 30, WIZ_W - HDR_ACCENT_W - 38, 18,
                                    hwnd, (HMENU)IDC_WIZ_SUBTITLE, g_hInst, NULL);
        SendMessageW(g_hSubtitle, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        /* Slide 1 */
        g_hS1Desc = CreateWindowW(L"STATIC",
            L"This wizard will guide you through the installation of MemLess v" MEMLESS_VERSION_STRW L".\r\n\r\n"
            L"MemLess is a lightweight, native Win32 memory optimizer and real-time monitor "
            L"with zero background bloat.\r\n\r\n"
            L"Please select your preferred installer & application language below, then click Next to continue.",
            WS_CHILD | SS_NOPREFIX, 20, 74, WIZ_W - 40, 114, hwnd, (HMENU)IDC_S1_DESC, g_hInst, NULL);
        SendMessageW(g_hS1Desc, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        g_hS1LblLang = CreateWindowW(L"STATIC", L"Language:", WS_CHILD | SS_NOPREFIX,
                                     20, 198, 120, 18, hwnd, (HMENU)IDC_S1_LBL_LANG, g_hInst, NULL);
        SendMessageW(g_hS1LblLang, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        g_hS1ComboLang = CreateWindowW(L"COMBOBOX", NULL,
                                       WS_CHILD | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
                                       148, 195, 326, 220, hwnd, (HMENU)IDC_S1_COMBO_LANG, g_hInst, NULL);
        SendMessageW(g_hS1ComboLang, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);
        for (i = 0; i < I18N_LANG_COUNT; i++)
            SendMessageW(g_hS1ComboLang, CB_ADDSTRING, 0, (LPARAM)I18N_GetLanguageName(i));
        SendMessageW(g_hS1ComboLang, CB_SETCURSEL, 0, 0);

        /* Slide 2 */
        g_hS2HintTop = CreateWindowW(L"STATIC", L"Press Page Down to see the rest of the agreement.",
                                     WS_CHILD | SS_NOPREFIX, 18, 70, WIZ_W - 36, 18,
                                     hwnd, (HMENU)IDC_S2_HINT_TOP, g_hInst, NULL);
        SendMessageW(g_hS2HintTop, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        g_hS2EditLic = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                                       WS_CHILD | WS_VSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL,
                                       18, 92, WIZ_W - 36, 144, hwnd, (HMENU)IDC_S2_EDIT_LIC, g_hInst, NULL);
        SendMessageW(g_hS2EditLic, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);
        LoadLicenseIntoEdit(g_hS2EditLic);

        g_hS2HintBot = CreateWindowW(L"STATIC",
            L"If you accept the terms of the agreement, check the box below. You must accept the agreement to install MemLess.",
            WS_CHILD | SS_NOPREFIX, 18, 242, WIZ_W - 36, 34, hwnd, (HMENU)IDC_S2_HINT_BOT, g_hInst, NULL);
        SendMessageW(g_hS2HintBot, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        g_hS2ChkAccept = CreateWindowW(L"BUTTON", L"I accept the terms of the License Agreement",
                                       WS_CHILD | WS_TABSTOP | BS_AUTOCHECKBOX,
                                       18, 278, WIZ_W - 36, 20, hwnd, (HMENU)IDC_S2_CHK_ACCEPT, g_hInst, NULL);
        SendMessageW(g_hS2ChkAccept, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        /* Slide 3 */
        g_hS3HintTop = CreateWindowW(L"STATIC",
            L"Check the components you want to install and uncheck the components you don't want to install. Click Install to start the installation.",
            WS_CHILD | SS_NOPREFIX, 18, 68, WIZ_W - 36, 32, hwnd, (HMENU)IDC_S3_HINT_TOP, g_hInst, NULL);
        SendMessageW(g_hS3HintTop, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        g_hS3LblDir = CreateWindowW(L"STATIC", L"Destination Folder:", WS_CHILD | SS_NOPREFIX,
                                    18, 108, 126, 18, hwnd, (HMENU)IDC_S3_LBL_DIR, g_hInst, NULL);
        SendMessageW(g_hS3LblDir, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        GetDefaultInstallDir(defDir, MAX_PATH);
        g_hS3EditDir = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", defDir,
                                       WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL,
                                       152, 105, 244, 22, hwnd, (HMENU)IDC_S3_EDIT_DIR, g_hInst, NULL);
        SendMessageW(g_hS3EditDir, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        g_hS3BtnBrowse = CreateWindowW(L"BUTTON", L"Browse...", WS_CHILD | WS_TABSTOP,
                                       402, 104, 76, 24, hwnd, (HMENU)IDC_S3_BTN_BROWSE, g_hInst, NULL);
        SendMessageW(g_hS3BtnBrowse, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        g_hS3LblSelect = CreateWindowW(L"STATIC", L"Select options to install:", WS_CHILD | SS_NOPREFIX,
                                       18, 138, 126, 36, hwnd, (HMENU)IDC_S3_LBL_SELECT, g_hInst, NULL);
        SendMessageW(g_hS3LblSelect, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        g_hS3ListOpts = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
                                        WS_CHILD | WS_TABSTOP | LVS_REPORT | LVS_NOCOLUMNHEADER | LVS_SINGLESEL,
                                        152, 138, 326, 150, hwnd, (HMENU)IDC_S3_LIST_OPTS, g_hInst, NULL);
        SendMessageW(g_hS3ListOpts, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);
        ListView_SetExtendedListViewStyle(g_hS3ListOpts, LVS_EX_CHECKBOXES | LVS_EX_FULLROWSELECT);
        ZeroMemory(&lvc, sizeof(lvc));
        lvc.mask = LVCF_WIDTH;
        lvc.cx = 300;
        ListView_InsertColumn(g_hS3ListOpts, 0, &lvc);
        PopulateOptionsList();

        g_hS3LblSpace = CreateWindowW(L"STATIC", L"Space required:\r\n~262 KB", WS_CHILD | SS_NOPREFIX,
                                      18, 256, 126, 34, hwnd, (HMENU)IDC_S3_LBL_SPACE, g_hInst, NULL);
        SendMessageW(g_hS3LblSpace, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        /* Footer brand & buttons */
        g_hBrand = CreateWindowW(L"STATIC", L"MemLess v" MEMLESS_VERSION_STRW, WS_CHILD | WS_VISIBLE | SS_NOPREFIX,
                                 14, 300, 110, 16, hwnd, (HMENU)IDC_WIZ_BRAND, g_hInst, NULL);
        SendMessageW(g_hBrand, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        g_hBtnBack = CreateWindowW(L"BUTTON", L"< Back", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                                   246, 322, 76, 24, hwnd, (HMENU)IDC_WIZ_BTN_BACK, g_hInst, NULL);
        SendMessageW(g_hBtnBack, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        g_hBtnNext = CreateWindowW(L"BUTTON", L"Next >", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
                                   324, 322, 76, 24, hwnd, (HMENU)IDC_WIZ_BTN_NEXT, g_hInst, NULL);
        SendMessageW(g_hBtnNext, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        g_hBtnCancel = CreateWindowW(L"BUTTON", L"Cancel", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                                     408, 322, 76, 24, hwnd, (HMENU)IDC_WIZ_BTN_CANCEL, g_hInst, NULL);
        SendMessageW(g_hBtnCancel, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);

        ShowSlide(hwnd, 1);
        return 0;
    }

    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rcAccent = { 0, 0, HDR_ACCENT_W, HDR_H };
        RECT rcWhite  = { HDR_ACCENT_W, 0, WIZ_W, HDR_H };
        RECT rcSepTop = { 0, HDR_H, WIZ_W, HDR_H + 2 };
        RECT rcSepBot = { 126, 307, WIZ_W - 12, 309 };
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

    case WM_CTLCOLORSTATIC:
    {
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

    case WM_COMMAND:
    {
        WORD id = LOWORD(wParam);
        WORD code = HIWORD(wParam);
        if (id == IDC_S1_COMBO_LANG && code == CBN_SELCHANGE)
        {
            int idx = (int)SendMessageW(g_hS1ComboLang, CB_GETCURSEL, 0, 0);
            if (idx >= 0)
            {
                I18N_SetLanguage(idx);
                ApplyInstallerLanguage(hwnd);
            }
        }
        else if (id == IDC_S2_CHK_ACCEPT && code == BN_CLICKED)
        {
            EnableWindow(g_hBtnNext, SendMessageW(g_hS2ChkAccept, BM_GETCHECK, 0, 0) == BST_CHECKED);
        }
        else if (id == IDC_S3_BTN_BROWSE)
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
                    SetWindowTextW(g_hS3EditDir, path);
                CoTaskMemFree(pidl);
            }
        }
        else if (id == IDC_WIZ_BTN_BACK)
        {
            if (g_curSlide > 1) ShowSlide(hwnd, g_curSlide - 1);
        }
        else if (id == IDC_WIZ_BTN_NEXT)
        {
            if (g_curSlide < 3) ShowSlide(hwnd, g_curSlide + 1);
            else PerformInstall(hwnd);
        }
        else if (id == IDC_WIZ_BTN_CANCEL)
        {
            PostQuitMessage(0);
        }
        return 0;
    }

    case WM_DESTROY:
        if (g_hFontNormal) DeleteObject(g_hFontNormal);
        if (g_hFontBold)   DeleteObject(g_hFontBold);
        if (g_hWhiteBrush) DeleteObject(g_hWhiteBrush);
        if (g_hWizIcon)    DestroyIcon(g_hWizIcon);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE hPrev, LPWSTR lpCmd, int nShow)
{
    WNDCLASSEXW wc;
    INITCOMMONCONTROLSEX icc;
    RECT rc = { 0, 0, WIZ_W, WIZ_H };
    int sx, sy, ww, wh;
    HWND hwnd;
    MSG msg;

    UNREFERENCED_PARAMETER(hPrev);
    UNREFERENCED_PARAMETER(lpCmd);

    g_hInst = hInst;
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_WIN95_CLASSES | ICC_LISTVIEW_CLASSES;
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

    hwnd = CreateWindowExW(0, L"MemLessSetupWnd",
                           L"MemLess v" MEMLESS_VERSION_STRW L" Setup",
                           WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN,
                           sx, sy, ww, wh, NULL, NULL, hInst, NULL);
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
