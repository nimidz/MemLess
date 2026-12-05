#include <windows.h>
#include <commctrl.h>
#include <stdio.h>

#include "resource.h"
#include "privilege.h"
#include "memory.h"
#include "config.h"
#include "tray.h"
#include "ui.h"
#include "i18n.h"
#include "settings.h"
#include "updater.h"

#define WM_APP_FLUSH_DONE (WM_APP + 13)

static AppConfig g_cfg;
static BOOL g_isElevated = FALSE;
static DWORD g_lastAutoCleanTick = 0;
static BOOL g_flushOnStart = FALSE;
static BOOL g_startHiddenFromTray = FALSE;
static UINT g_wmTaskbarCreated = 0;
static BOOL g_trayInitialized = FALSE;
static volatile LONG g_flushBusy = 0;
static HBRUSH g_hDarkMainBg = NULL;
static HBRUSH g_hDarkMainSurf = NULL;

typedef struct _FlushThreadParam
{
    HWND hwnd;
    DWORD flags;
    BOOL interactive;
    BOOL fromTray;
    WCHAR whitelist[512];
} FlushThreadParam;

static DWORD WINAPI FlushWorkerThread(LPVOID lpParam)
{
    FlushThreadParam *p = (FlushThreadParam *)lpParam;
    FlushResult *res = (FlushResult *)malloc(sizeof(FlushResult));

    if (!p)
    {
        if (res)
            free(res);
        InterlockedExchange(&g_flushBusy, 0);
        return 0;
    }

    if (res)
    {
        ZeroMemory(res, sizeof(*res));
        if (!g_isElevated && (p->interactive || p->fromTray))
        {
            MemSnapshot beforeSnap, afterSnap;
            GetMemorySnapshot(&beforeSnap);
            if (RunElevatedFlushWorker(p->hwnd, p->flags) && GetMemorySnapshot(&afterSnap))
            {
                res->beforeUsed = beforeSnap.physUsed;
                res->afterUsed = afterSnap.physUsed;
                res->freedBytes = (LONGLONG)beforeSnap.physUsed - (LONGLONG)afterSnap.physUsed;
                res->beforePercent = beforeSnap.loadPercent;
                res->afterPercent = afterSnap.loadPercent;
            }
        }
        else
        {
            FlushMemoryEx(p->flags, p->whitelist, res);
        }
    }

    if (!IsWindow(p->hwnd) || !PostMessageW(p->hwnd, WM_APP_FLUSH_DONE, 0, (LPARAM)res))
    {
        if (res)
            free(res);
        InterlockedExchange(&g_flushBusy, 0);
    }
    free(p);
    return 0;
}

static void ApplyAlwaysOnTop(HWND hwnd)
{
    SetWindowPos(hwnd, g_cfg.alwaysOnTop ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
}

static void PerformFlushFlags(HWND hwnd, DWORD flags, BOOL interactive, BOOL fromTray)
{
    FlushThreadParam *p;
    HANDLE hThread;
    HWND hBtn;

    if (flags == 0)
    {
        if (interactive)
        {
            MessageBoxW(hwnd, I18N_Get(STR_MSG_NO_REGIONS), L"MemLess", MB_ICONWARNING);
        }
        return;
    }

    if (interactive && g_cfg.confirmBeforeClean)
    {
        if (MessageBoxW(hwnd, I18N_Get(STR_MSG_CONFIRM_FLUSH), L"MemLess", MB_YESNO | MB_ICONQUESTION) != IDYES)
        {
            return;
        }
    }

    if (InterlockedCompareExchange(&g_flushBusy, 1, 0) != 0)
        return;

    p = (FlushThreadParam *)malloc(sizeof(FlushThreadParam));
    if (!p)
    {
        InterlockedExchange(&g_flushBusy, 0);
        return;
    }
    p->hwnd = hwnd;
    p->flags = flags;
    p->interactive = interactive;
    p->fromTray = fromTray;
    wcsncpy(p->whitelist, g_cfg.whitelist, 511);
    p->whitelist[511] = L'\0';

    hBtn = GetDlgItem(hwnd, IDC_BTN_FLUSH);
    if (hBtn)
        EnableWindow(hBtn, FALSE);

    hThread = CreateThread(NULL, 0, FlushWorkerThread, p, 0, NULL);
    if (hThread)
    {
        CloseHandle(hThread);
    }
    else
    {
        if (hBtn)
            EnableWindow(hBtn, TRUE);
        free(p);
        InterlockedExchange(&g_flushBusy, 0);
    }
}

static void ToggleMainWindow(HWND hwnd)
{
    if (IsWindowVisible(hwnd) && !IsIconic(hwnd))
    {
        ShowWindow(hwnd, SW_HIDE);
    }
    else
    {
        ShowWindow(hwnd, SW_RESTORE);
        SetForegroundWindow(hwnd);
    }
}

static void ResetAutoCleanTimer(HWND hwnd)
{
    KillTimer(hwnd, IDT_AUTOCLEAN_TIMER);
    if (g_cfg.autoCleanEnabled && g_cfg.autoCleanIntervalEnabled)
    {
        SetTimer(hwnd, IDT_AUTOCLEAN_TIMER, g_cfg.autoCleanIntervalMin * 60000U, NULL);
    }
}

static void ApplyUpdatedSettings(HWND hwnd)
{
    MemSnapshot snap;
    int newLang = I18N_FindLanguage(g_cfg.language);
    if (newLang != I18N_GetLanguage())
    {
        I18N_SetLanguage(newLang);
        UI_ApplyLanguage(hwnd);
        Settings_ApplyLanguage(hwnd);
    }
    ApplyAlwaysOnTop(hwnd);
    UI_ApplyTheme(hwnd, g_cfg.darkMode);
    ApplyGlobalHotkey(hwnd, g_cfg.hotkeyEnabled, g_cfg.hotkeyCode);
    ResetAutoCleanTimer(hwnd);
    if (GetMemorySnapshot(&snap))
    {
        UI_UpdateMemoryStats(&snap, &g_cfg);
        UpdateTrayIcon(hwnd, snap.loadPercent, snap.physUsed, snap.physTotal, &g_cfg);
    }
}

static void ExecuteTrayAction(HWND hwnd, int action)
{
    switch (action)
    {
    case TRAY_ACT_OPEN:
        ToggleMainWindow(hwnd);
        break;
    case TRAY_ACT_FLUSH:
        PerformFlushFlags(hwnd, g_cfg.flushFlags, FALSE, TRUE);
        break;
    case TRAY_ACT_AUTOCLEAN:
        g_cfg.autoCleanEnabled = !g_cfg.autoCleanEnabled;
        if (g_cfg.autoCleanEnabled && !g_cfg.autoCleanPercentEnabled && !g_cfg.autoCleanIntervalEnabled)
        {
            g_cfg.autoCleanPercentEnabled = TRUE;
        }
        SaveAppConfig(&g_cfg);
        Settings_SyncFromConfig(hwnd, &g_cfg);
        ApplyUpdatedSettings(hwnd);
        break;
    case TRAY_ACT_SETTINGS:
        ShowWindow(hwnd, SW_RESTORE);
        SetForegroundWindow(hwnd);
        UI_SetView(1);
        break;
    case TRAY_ACT_TRIM_WS:
        PerformFlushFlags(hwnd, MEM_FLUSH_WORKING_SET, FALSE, TRUE);
        break;
    case TRAY_ACT_PURGE_STANDBY:
        PerformFlushFlags(hwnd, MEM_FLUSH_STANDBY_LIST, FALSE, TRUE);
        break;
    case TRAY_ACT_MENU:
        ShowTrayContextMenu(hwnd, &g_cfg);
        break;
    case TRAY_ACT_NONE:
    default:
        break;
    }
}

static void ApplySquareWindowCorners(HWND hwnd)
{
    typedef HRESULT(WINAPI * PFN_DwmSetWindowAttribute)(HWND, DWORD, LPCVOID, DWORD);
    HMODULE hDwm = LoadLibraryW(L"dwmapi.dll");
    if (hDwm)
    {
        PFN_DwmSetWindowAttribute pfn = (PFN_DwmSetWindowAttribute)GetProcAddress(hDwm, "DwmSetWindowAttribute");
        if (pfn)
        {
            DWORD pref = 1; /* DWMWCP_DONOTROUND */
            pfn(hwnd, 33 /* DWMWA_WINDOW_CORNER_PREFERENCE */, &pref, sizeof(pref));
        }
        FreeLibrary(hDwm);
    }
}

static void ToggleFlushFlagFromTray(HWND hwnd, DWORD flag)
{
    if (g_cfg.flushFlags & flag)
    {
        g_cfg.flushFlags &= ~flag;
    }
    else
    {
        g_cfg.flushFlags |= flag;
    }
    SaveAppConfig(&g_cfg);
    Settings_SyncFromConfig(hwnd, &g_cfg);
}

static LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (g_wmTaskbarCreated != 0 && msg == g_wmTaskbarCreated)
    {
        MemSnapshot snap;
        if (GetMemorySnapshot(&snap))
        {
            g_trayInitialized = InitTrayIcon(hwnd, snap.loadPercent, &g_cfg);
            UpdateTrayIcon(hwnd, snap.loadPercent, snap.physUsed, snap.physTotal, &g_cfg);
        }
        else
        {
            g_trayInitialized = InitTrayIcon(hwnd, 0, &g_cfg);
        }
        return 0;
    }

    switch (msg)
    {
    case WM_CREATE: {
        MemSnapshot snap;
        g_wmTaskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");
        ApplySquareWindowCorners(hwnd);
        g_isElevated = IsProcessElevated();
        if (g_isElevated)
        {
            EnableMemoryPrivileges();
        }
        LoadAppConfig(&g_cfg);
        I18N_SetLanguage(I18N_FindLanguage(g_cfg.language));

        UI_CreateControls(hwnd, ((LPCREATESTRUCTW)lParam)->hInstance, &g_cfg, g_isElevated);
        UI_ApplyLanguage(hwnd);
        Settings_ApplyLanguage(hwnd);
        UI_ApplyTheme(hwnd, g_cfg.darkMode);
        ApplyAlwaysOnTop(hwnd);
        ApplyGlobalHotkey(hwnd, g_cfg.hotkeyEnabled, g_cfg.hotkeyCode);

        if (GetMemorySnapshot(&snap))
        {
            UI_UpdateMemoryStats(&snap, &g_cfg);
            g_trayInitialized = InitTrayIcon(hwnd, snap.loadPercent, &g_cfg);
            UpdateTrayIcon(hwnd, snap.loadPercent, snap.physUsed, snap.physTotal, &g_cfg);
        }
        else
        {
            g_trayInitialized = InitTrayIcon(hwnd, 0, &g_cfg);
        }

        SetTimer(hwnd, IDT_REFRESH_TIMER, 1000, NULL);
        ResetAutoCleanTimer(hwnd);

        if (g_flushOnStart)
        {
            PostMessageW(hwnd, WM_COMMAND, g_startHiddenFromTray ? IDM_TRAY_FLUSH : IDM_FILE_FLUSH, 0);
        }
        if (g_cfg.checkUpdates)
        {
            FILETIME ft;
            ULONGLONG nowSec;
            GetSystemTimeAsFileTime(&ft);
            nowSec = (((ULONGLONG)ft.dwHighDateTime << 32) | ft.dwLowDateTime) / 10000000ULL;
            if (g_cfg.lastUpdateCheckSec == 0 ||
                (nowSec > g_cfg.lastUpdateCheckSec && (nowSec - g_cfg.lastUpdateCheckSec) >= 86400ULL))
            {
                g_cfg.lastUpdateCheckSec = nowSec;
                SaveAppConfig(&g_cfg);
                Updater_StartBackgroundCheck(hwnd);
            }
        }
        return 0;
    }

    case WM_APP_FLUSH_DONE: {
        FlushResult *res = (FlushResult *)lParam;
        MemSnapshot snap;
        HWND hBtn = GetDlgItem(hwnd, IDC_BTN_FLUSH);
        if (hBtn)
            EnableWindow(hBtn, TRUE);

        if (GetMemorySnapshot(&snap))
        {
            UI_UpdateMemoryStats(&snap, &g_cfg);
            UpdateTrayIcon(hwnd, snap.loadPercent, snap.physUsed, snap.physTotal, &g_cfg);
        }

        if (res && g_cfg.showBalloon)
        {
            WCHAR msg[256], freedStr[32];
            if (res->freedBytes > 0)
            {
                FormatBytesW((ULONGLONG)res->freedBytes, freedStr, 32);
                _snwprintf(msg, 256, I18N_Get(STR_BALLOON_FREED), freedStr, res->beforePercent, res->afterPercent);
                msg[255] = L'\0';
            }
            else
            {
                wcsncpy(msg, I18N_Get(STR_BALLOON_DONE), 255);
                msg[255] = L'\0';
            }
            ShowTrayBalloon(hwnd, L"MemLess", msg);
        }
        if (res)
            free(res);
        InterlockedExchange(&g_flushBusy, 0);
        return 0;
    }

    case WM_APP_UPDATE_FOUND: {
        WCHAR *wtag = (WCHAR *)lParam;
        if (wtag)
        {
            WCHAR msg[256];
            _snwprintf(msg, 256, I18N_Get(STR_UPDATE_AVAILABLE), wtag);
            msg[255] = L'\0';
            if (MessageBoxW(hwnd, msg, I18N_Get(STR_UPDATE_TITLE), MB_YESNO | MB_ICONINFORMATION) == IDYES)
            {
                ShellExecuteW(hwnd, L"open", L"https://github.com/nimidz/memless/releases/latest", NULL, NULL,
                              SW_SHOWNORMAL);
            }
            free(wtag);
        }
        return 0;
    }

    case WM_APP_UPDATE_NONE:
        MessageBoxW(hwnd, I18N_Get(STR_UPDATE_LATEST), I18N_Get(STR_UPDATE_TITLE), MB_OK | MB_ICONINFORMATION);
        return 0;

    case WM_APP_UPDATE_ERR:
        MessageBoxW(hwnd, I18N_Get(STR_UPDATE_ERROR), I18N_Get(STR_UPDATE_TITLE), MB_OK | MB_ICONWARNING);
        return 0;

    case WM_ERASEBKGND:
        if (g_cfg.darkMode)
        {
            RECT rc;
            if (!g_hDarkMainBg) g_hDarkMainBg = CreateSolidBrush(RGB(32, 34, 37));
            GetClientRect(hwnd, &rc);
            FillRect((HDC)wParam, &rc, g_hDarkMainBg);
            return 1;
        }
        break;

    case WM_CTLCOLORLISTBOX:
        if (g_cfg.darkMode)
        {
            HDC hdc = (HDC)wParam;
            if (!g_hDarkMainSurf) g_hDarkMainSurf = CreateSolidBrush(RGB(40, 43, 48));
            SetBkColor(hdc, RGB(40, 43, 48));
            SetTextColor(hdc, RGB(224, 227, 231));
            return (LRESULT)g_hDarkMainSurf;
        }
        break;

    case WM_MEASUREITEM:
        if (UI_HandleMenuMeasureItem(hwnd, (LPMEASUREITEMSTRUCT)lParam))
            return TRUE;
        break;

    case WM_DRAWITEM:
        if (UI_HandleMenuDrawItem((LPDRAWITEMSTRUCT)lParam))
            return TRUE;
        break;

    case WM_SIZE:
        if (wParam == SIZE_MINIMIZED)
        {
            ShowWindow(hwnd, SW_HIDE);
            return 0;
        }
        return 0;

    case WM_TIMER:
        if (wParam == IDT_REFRESH_TIMER)
        {
            MemSnapshot snap;
            if (GetMemorySnapshot(&snap))
            {
                if (!g_trayInitialized)
                    g_trayInitialized = InitTrayIcon(hwnd, snap.loadPercent, &g_cfg);
                UI_UpdateMemoryStats(&snap, &g_cfg);
                UpdateTrayIcon(hwnd, snap.loadPercent, snap.physUsed, snap.physTotal, &g_cfg);

                if (g_cfg.autoCleanEnabled && g_cfg.autoCleanPercentEnabled &&
                    snap.loadPercent >= g_cfg.autoCleanPercent)
                {
                    if (!(g_cfg.pauseOnFullscreen && IsFullscreenAppActive()))
                    {
                        DWORD now = GetTickCount();
                        if (g_lastAutoCleanTick == 0 || (now - g_lastAutoCleanTick) >= 30000U)
                        {
                            g_lastAutoCleanTick = now;
                            PerformFlushFlags(hwnd, g_cfg.flushFlags, FALSE, FALSE);
                        }
                    }
                }
            }
            return 0;
        }
        else if (wParam == IDT_AUTOCLEAN_TIMER)
        {
            if (g_cfg.autoCleanEnabled && g_cfg.autoCleanIntervalEnabled)
            {
                if (!(g_cfg.pauseOnFullscreen && IsFullscreenAppActive()))
                {
                    PerformFlushFlags(hwnd, g_cfg.flushFlags, FALSE, FALSE);
                }
            }
            return 0;
        }
        break;

    case WM_HOTKEY:
        if (wParam == HOTKEY_FLUSH_ID)
        {
            PerformFlushFlags(hwnd, g_cfg.flushFlags, FALSE, FALSE);
            return 0;
        }
        break;

    case WM_APP_SETTINGS_CHANGED:
        ApplyUpdatedSettings(hwnd);
        return 0;

    case WM_APP_BACK_OVERVIEW:
        UI_SetView(0);
        return 0;

    case WM_NOTIFY: {
        LPNMHDR nm = (LPNMHDR)lParam;
        if (!nm)
            break;

        if (nm->idFrom == IDC_LIST_OVERVIEW && nm->code == NM_CUSTOMDRAW)
        {
            return UI_HandleOverviewCustomDraw((LPNMLVCUSTOMDRAW)lParam);
        }
        if (UI_IsOverviewHeader(nm->hwndFrom) && nm->code == NM_CUSTOMDRAW)
        {
            return UI_HandleHeaderCustomDraw(nm->hwndFrom, (LPNMCUSTOMDRAW)lParam);
        }
        if (nm->idFrom == IDC_BTN_FLUSH && nm->code == BCN_DROPDOWN)
        {
            UI_ShowFlushSplitMenu(hwnd);
            return 0;
        }
        if (Settings_HandleNotify(hwnd, nm, &g_cfg))
        {
            return 0;
        }
        break;
    }

    case WM_TRAYICON:
        switch (LOWORD(lParam))
        {
        case WM_LBUTTONUP:
            ExecuteTrayAction(hwnd, g_cfg.trayLeftClick);
            break;
        case WM_MBUTTONUP:
            ExecuteTrayAction(hwnd, g_cfg.trayMiddleClick);
            break;
        case WM_RBUTTONUP:
            ShowTrayContextMenu(hwnd, &g_cfg);
            break;
        }
        return 0;

    case WM_COMMAND:
        if (Settings_HandleCommand(hwnd, wParam, &g_cfg))
        {
            return 0;
        }

        switch (LOWORD(wParam))
        {
        case IDC_BTN_FLUSH:
        case IDM_FILE_FLUSH:
            PerformFlushFlags(hwnd, g_cfg.flushFlags, TRUE, FALSE);
            return 0;

        case IDC_BTN_TOGGLE_OVERVIEW:
            g_cfg.overviewExpanded = !g_cfg.overviewExpanded;
            SaveAppConfig(&g_cfg);
            UI_SetOverviewExpanded(g_cfg.overviewExpanded);
            return 0;

        case IDM_FLUSH_WORKING_SET:
            PerformFlushFlags(hwnd, MEM_FLUSH_WORKING_SET, TRUE, FALSE);
            return 0;
        case IDM_FLUSH_SYSTEM_CACHE:
            PerformFlushFlags(hwnd, MEM_FLUSH_SYSTEM_CACHE, TRUE, FALSE);
            return 0;
        case IDM_FLUSH_MODIFIED_FILE_CACHE:
            PerformFlushFlags(hwnd, MEM_FLUSH_MODIFIED_FILE_CACHE, TRUE, FALSE);
            return 0;
        case IDM_FLUSH_MODIFIED_LIST:
            PerformFlushFlags(hwnd, MEM_FLUSH_MODIFIED_LIST, TRUE, FALSE);
            return 0;
        case IDM_FLUSH_STANDBY_LIST:
            PerformFlushFlags(hwnd, MEM_FLUSH_STANDBY_LIST, TRUE, FALSE);
            return 0;
        case IDM_FLUSH_LOW_STANDBY:
            PerformFlushFlags(hwnd, MEM_FLUSH_LOW_STANDBY, TRUE, FALSE);
            return 0;
        case IDM_FLUSH_REGISTRY_CACHE:
            PerformFlushFlags(hwnd, MEM_FLUSH_REGISTRY_CACHE, TRUE, FALSE);
            return 0;
        case IDM_FLUSH_COMBINE_PAGES:
            PerformFlushFlags(hwnd, MEM_FLUSH_COMBINE_PAGES, TRUE, FALSE);
            return 0;

        case IDM_TRAY_FLUSH:
            PerformFlushFlags(hwnd, g_cfg.flushFlags, FALSE, TRUE);
            return 0;

        /* Tray submenu: Clean areas */
        case IDM_TRAY_AREA_WORKING_SET:
            ToggleFlushFlagFromTray(hwnd, MEM_FLUSH_WORKING_SET);
            return 0;
        case IDM_TRAY_AREA_SYSTEM_CACHE:
            ToggleFlushFlagFromTray(hwnd, MEM_FLUSH_SYSTEM_CACHE);
            return 0;
        case IDM_TRAY_AREA_MODIFIED_FILE_CACHE:
            ToggleFlushFlagFromTray(hwnd, MEM_FLUSH_MODIFIED_FILE_CACHE);
            return 0;
        case IDM_TRAY_AREA_MODIFIED_LIST:
            ToggleFlushFlagFromTray(hwnd, MEM_FLUSH_MODIFIED_LIST);
            return 0;
        case IDM_TRAY_AREA_STANDBY_LIST:
            ToggleFlushFlagFromTray(hwnd, MEM_FLUSH_STANDBY_LIST);
            return 0;
        case IDM_TRAY_AREA_LOW_STANDBY:
            ToggleFlushFlagFromTray(hwnd, MEM_FLUSH_LOW_STANDBY);
            return 0;
        case IDM_TRAY_AREA_REGISTRY_CACHE:
            ToggleFlushFlagFromTray(hwnd, MEM_FLUSH_REGISTRY_CACHE);
            return 0;
        case IDM_TRAY_AREA_COMBINE_PAGES:
            ToggleFlushFlagFromTray(hwnd, MEM_FLUSH_COMBINE_PAGES);
            return 0;

        /* Tray submenu: Clean when above */
        case IDM_TRAY_ABOVE_OFF:
        case IDM_TRAY_ABOVE_60:
        case IDM_TRAY_ABOVE_70:
        case IDM_TRAY_ABOVE_80:
        case IDM_TRAY_ABOVE_85:
        case IDM_TRAY_ABOVE_90:
        case IDM_TRAY_ABOVE_95: {
            static const DWORD kPcts[] = {0, 60, 70, 80, 85, 90, 95};
            int idx = LOWORD(wParam) - IDM_TRAY_ABOVE_OFF;
            if (idx == 0)
            {
                g_cfg.autoCleanPercentEnabled = FALSE;
            }
            else
            {
                g_cfg.autoCleanPercentEnabled = TRUE;
                g_cfg.autoCleanPercent = kPcts[idx];
            }
            g_cfg.autoCleanEnabled = (g_cfg.autoCleanPercentEnabled || g_cfg.autoCleanIntervalEnabled);
            SaveAppConfig(&g_cfg);
            Settings_SyncFromConfig(hwnd, &g_cfg);
            ApplyUpdatedSettings(hwnd);
            return 0;
        }

        /* Tray submenu: Clean every */
        case IDM_TRAY_EVERY_OFF:
        case IDM_TRAY_EVERY_5:
        case IDM_TRAY_EVERY_10:
        case IDM_TRAY_EVERY_15:
        case IDM_TRAY_EVERY_30:
        case IDM_TRAY_EVERY_60: {
            static const DWORD kMins[] = {0, 5, 10, 15, 30, 60};
            int idx = LOWORD(wParam) - IDM_TRAY_EVERY_OFF;
            if (idx == 0)
            {
                g_cfg.autoCleanIntervalEnabled = FALSE;
            }
            else
            {
                g_cfg.autoCleanIntervalEnabled = TRUE;
                g_cfg.autoCleanIntervalMin = kMins[idx];
            }
            g_cfg.autoCleanEnabled = (g_cfg.autoCleanPercentEnabled || g_cfg.autoCleanIntervalEnabled);
            SaveAppConfig(&g_cfg);
            Settings_SyncFromConfig(hwnd, &g_cfg);
            ApplyUpdatedSettings(hwnd);
            return 0;
        }

        case IDM_VIEW_OVERVIEW:
            UI_SetView(0);
            return 0;

        case IDM_VIEW_SETTINGS:
        case IDM_TRAY_SETTINGS:
            ShowWindow(hwnd, SW_RESTORE);
            SetForegroundWindow(hwnd);
            UI_SetView(1);
            return 0;

        case IDM_TRAY_SHOW:
            ShowWindow(hwnd, SW_RESTORE);
            SetForegroundWindow(hwnd);
            return 0;

        case IDM_HELP_ABOUT: {
            MSGBOXPARAMSW mbp;
            ZeroMemory(&mbp, sizeof(mbp));
            mbp.cbSize = sizeof(mbp);
            mbp.hwndOwner = hwnd;
            mbp.hInstance = GetModuleHandleW(NULL);
            mbp.lpszText = I18N_Get(STR_ABOUT_BODY);
            mbp.lpszCaption = I18N_Get(STR_ABOUT_TITLE);
            mbp.dwStyle = MB_OK | MB_USERICON;
            mbp.lpszIcon = MAKEINTRESOURCEW(IDI_APP_ICON);
            MessageBoxIndirectW(&mbp);
            return 0;
        }

        case IDM_FILE_EXIT:
        case IDM_TRAY_EXIT:
            DestroyWindow(hwnd);
            return 0;
        }
        break;

    case WM_CLOSE:
        ShowWindow(hwnd, SW_HIDE);
        return 0;

    case WM_DESTROY:
        KillTimer(hwnd, IDT_REFRESH_TIMER);
        KillTimer(hwnd, IDT_AUTOCLEAN_TIMER);
        ApplyGlobalHotkey(hwnd, FALSE, 0);
        DestroyTrayIcon(hwnd);
        UI_Cleanup();
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPWSTR lpCmdLine, int nCmdShow)
{
    HANDLE hMutex = NULL;
    INITCOMMONCONTROLSEX icc;
    WNDCLASSEXW wc;
    DWORD dwStyle;
    RECT rcWin;
    HWND hwnd;
    MSG msg;
    int retries = 0;

    (void)hPrevInstance;

    if (lpCmdLine)
    {
        const WCHAR *workerArg = wcsstr(lpCmdLine, L"--flush-worker");
        if (workerArg != NULL)
        {
            DWORD wFlags = (DWORD)_wtol(workerArg + 14);
            LoadAppConfig(&g_cfg);
            if (wFlags == 0)
                wFlags = g_cfg.flushFlags;
            EnableMemoryPrivileges();
            FlushMemoryEx(wFlags, g_cfg.whitelist, NULL);
            return 0;
        }
        if (wcsstr(lpCmdLine, L"--run-task") != NULL)
        {
            STARTUPINFOW si;
            PROCESS_INFORMATION pi;
            WCHAR cmd[] = L"schtasks.exe /Run /TN \"MemLess\"";
            DWORD exitCode = 1;

            ZeroMemory(&si, sizeof(si));
            si.cb = sizeof(si);
            si.dwFlags = STARTF_USESHOWWINDOW;
            si.wShowWindow = SW_HIDE;
            ZeroMemory(&pi, sizeof(pi));

            if (CreateProcessW(NULL, cmd, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi))
            {
                WaitForSingleObject(pi.hProcess, 4000);
                GetExitCodeProcess(pi.hProcess, &exitCode);
                CloseHandle(pi.hProcess);
                CloseHandle(pi.hThread);
                if (exitCode == 0)
                    return 0;
            }
        }
        if (wcsstr(lpCmdLine, L"--flush") != NULL)
        {
            g_flushOnStart = TRUE;
        }
        if (wcsstr(lpCmdLine, L"--tray") != NULL)
        {
            g_startHiddenFromTray = TRUE;
        }
        {
            const WCHAR *portArg = wcsstr(lpCmdLine, L"--portable");
            if (portArg != NULL)
            {
                const WCHAR *p = portArg + 10;
                WCHAR dirBuf[MAX_PATH] = {0};
                int j = 0;
                while (*p == L' ')
                    p++;
                if (*p == L'\"')
                {
                    p++;
                    while (*p && *p != L'\"' && j < MAX_PATH - 1)
                        dirBuf[j++] = *p++;
                }
                else
                {
                    while (*p && *p != L' ' && j < MAX_PATH - 1)
                        dirBuf[j++] = *p++;
                }
                dirBuf[j] = L'\0';
                if (dirBuf[0])
                    SetPortableMode(dirBuf);
            }
        }
    }

    for (;;)
    {
        hMutex = CreateMutexW(NULL, TRUE, L"Local\\MemLess_SingleInstance_Mutex");
        if (hMutex && GetLastError() == ERROR_ALREADY_EXISTS)
        {
            if (g_flushOnStart && retries < 25)
            {
                CloseHandle(hMutex);
                hMutex = NULL;
                Sleep(100);
                retries++;
                continue;
            }
            {
                HWND existing = FindWindowW(L"MemLess_MainWindow", NULL);
                if (existing)
                {
                    ShowWindow(existing, SW_RESTORE);
                    SetForegroundWindow(existing);
                }
            }
            CloseHandle(hMutex);
            return 0;
        }
        break;
    }

    ZeroMemory(&icc, sizeof(icc));
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_WIN95_CLASSES | ICC_LISTVIEW_CLASSES | ICC_UPDOWN_CLASS | ICC_HOTKEY_CLASS;
    InitCommonControlsEx(&icc);

    ZeroMemory(&wc, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = MainWndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszMenuName = MAKEINTRESOURCEW(IDR_MAIN_MENU);
    wc.lpszClassName = L"MemLess_MainWindow";
    wc.hIcon = LoadIconW(hInstance, MAKEINTRESOURCEW(IDI_APP_ICON));
    wc.hIconSm = (HICON)LoadImageW(hInstance, MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON),
                                   GetSystemMetrics(SM_CYSMICON), 0);

    if (!RegisterClassExW(&wc))
    {
        if (hMutex)
            CloseHandle(hMutex);
        return 1;
    }

    dwStyle = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
    rcWin.left = 0;
    rcWin.top = 0;
    rcWin.right = 360;
    rcWin.bottom = 260;
    AdjustWindowRectEx(&rcWin, dwStyle, TRUE, 0);

    hwnd = CreateWindowExW(0, L"MemLess_MainWindow", L"MemLess", dwStyle, CW_USEDEFAULT, CW_USEDEFAULT,
                           rcWin.right - rcWin.left, rcWin.bottom - rcWin.top, NULL, NULL, hInstance, NULL);

    if (!hwnd)
    {
        if (hMutex)
            CloseHandle(hMutex);
        return 1;
    }

    ShowWindow(hwnd, (g_cfg.startMinimized || g_startHiddenFromTray) ? SW_HIDE : nCmdShow);
    UpdateWindow(hwnd);

    while (GetMessageW(&msg, NULL, 0, 0) > 0)
    {
        if (msg.message == WM_KEYDOWN && msg.wParam == VK_F2)
        {
            UI_SetView(1);
            continue;
        }
        if (!IsDialogMessageW(hwnd, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    if (hMutex)
        CloseHandle(hMutex);
    return (int)msg.wParam;
}
