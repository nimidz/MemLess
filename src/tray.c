#include "tray.h"
#include "i18n.h"
#include "memory.h"
#include "resource.h"
#include <shellapi.h>
#include <stdio.h>

static HICON g_currentTrayIcon = NULL;
static BOOL g_trayAdded = FALSE;
static BOOL g_useTrayGuid = TRUE;

/* Fixed GUID so Windows remembers taskbar pin state across updates */
static const GUID kMemLessTrayGuid = {0x4d656d4c, 0x6573, 0x7354, {0x72, 0x61, 0x79, 0x49, 0x63, 0x6f, 0x6e, 0x31}};

static void InitTrayNid(NOTIFYICONDATAW *nid, HWND hwnd, UINT flags)
{
    ZeroMemory(nid, sizeof(*nid));
    nid->cbSize = sizeof(*nid);
    nid->hWnd = hwnd;
    nid->uID = IDI_APP_ICON;
    nid->uFlags = flags | (g_useTrayGuid ? NIF_GUID : 0);
    if (g_useTrayGuid)
        nid->guidItem = kMemLessTrayGuid;
}

static HICON CreatePercentTrayIcon(DWORD percent, const AppConfig *cfg)
{
    int cx = GetSystemMetrics(SM_CXSMICON);
    int cy = GetSystemMetrics(SM_CYSMICON);
    HDC hdcScreen = GetDC(NULL);
    HDC hdcMem = CreateCompatibleDC(hdcScreen);
    BITMAPV5HEADER bi;
    void *pvBits = NULL;
    HBITMAP hbmColor = NULL;
    HBITMAP hbmMask = NULL;
    HBITMAP hbmOld = NULL;
    HFONT hFont = NULL;
    HFONT hFontOld = NULL;
    COLORREF accentColor;
    RECT rc;
    WCHAR text[8];
    ICONINFO ii;
    HICON hIcon = NULL;
    DWORD warnPct = cfg ? cfg->trayWarnPercent : 65;
    DWORD critPct = cfg ? cfg->trayCritPercent : 85;
    int iconStyle = cfg ? cfg->trayIconStyle : 0;
    LPCWSTR fontName = (cfg && cfg->trayFontName[0]) ? cfg->trayFontName : L"Segoe UI";
    int fontSize = (cfg && cfg->trayFontSize >= 6) ? cfg->trayFontSize : 9;
    int fontWeight = (cfg && !cfg->trayFontBold) ? FW_NORMAL : FW_BOLD;
    int fontPx;

    if (cx < 16)
        cx = 16;
    if (cy < 16)
        cy = 16;
    fontPx = -(cx * fontSize / 14);
    if (fontPx > -6)
        fontPx = -6;

    if (percent >= critPct)
    {
        accentColor = cfg ? cfg->trayCritColor : RGB(192, 42, 42);
    }
    else if (percent >= warnPct)
    {
        accentColor = cfg ? cfg->trayWarnColor : RGB(202, 128, 12);
    }
    else
    {
        accentColor = cfg ? cfg->trayNormalColor : RGB(28, 132, 68);
    }

    ZeroMemory(&bi, sizeof(bi));
    bi.bV5Size = sizeof(bi);
    bi.bV5Width = cx;
    bi.bV5Height = -cy;
    bi.bV5Planes = 1;
    bi.bV5BitCount = 32;
    bi.bV5Compression = BI_BITFIELDS;
    bi.bV5RedMask = 0x00FF0000;
    bi.bV5GreenMask = 0x0000FF00;
    bi.bV5BlueMask = 0x000000FF;
    bi.bV5AlphaMask = 0xFF000000;

    hbmColor = CreateDIBSection(hdcScreen, (BITMAPINFO *)&bi, DIB_RGB_COLORS, &pvBits, NULL, 0);
    hbmMask = CreateBitmap(cx, cy, 1, 1, NULL);

    if (hbmColor && hbmMask)
    {
        hbmOld = (HBITMAP)SelectObject(hdcMem, hbmColor);
        rc.left = 0;
        rc.top = 0;
        rc.right = cx;
        rc.bottom = cy;

        if (iconStyle == 1)
        {
            /* Transparent background, colored bold percentage text */
            if (pvBits)
            {
                ZeroMemory(pvBits, (size_t)cx * (size_t)cy * 4);
            }
            hFont = CreateFontW(fontPx, 0, 0, 0, fontWeight, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                                CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_SWISS, fontName);
            hFontOld = (HFONT)SelectObject(hdcMem, hFont);
            SetBkMode(hdcMem, TRANSPARENT);
            SetTextColor(hdcMem, accentColor);

            _snwprintf(text, 8, L"%lu", percent > 99 ? 99 : percent);
            text[7] = L'\0';
            DrawTextW(hdcMem, text, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

            if (pvBits)
            {
                DWORD *px = (DWORD *)pvBits;
                int total = cx * cy;
                int i;
                for (i = 0; i < total; i++)
                {
                    if ((px[i] & 0x00FFFFFF) != 0)
                    {
                        px[i] |= 0xFF000000;
                    }
                    else
                    {
                        px[i] = 0x00000000;
                    }
                }
            }
            SelectObject(hdcMem, hFontOld);
            DeleteObject(hFont);
        }
        else
        {
            /* Solid colored box with white percentage text */
            HBRUSH hBrush = CreateSolidBrush(accentColor);
            HPEN hPen = CreatePen(PS_SOLID, 1, RGB(25, 25, 25));

            FillRect(hdcMem, &rc, hBrush);
            SelectObject(hdcMem, hPen);
            SelectObject(hdcMem, GetStockObject(NULL_BRUSH));
            Rectangle(hdcMem, 0, 0, cx, cy);

            hFont = CreateFontW(fontPx, 0, 0, 0, fontWeight, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                                CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, fontName);
            hFontOld = (HFONT)SelectObject(hdcMem, hFont);
            SetBkMode(hdcMem, TRANSPARENT);
            SetTextColor(hdcMem, RGB(255, 255, 255));

            _snwprintf(text, 8, L"%lu", percent > 99 ? 99 : percent);
            text[7] = L'\0';
            DrawTextW(hdcMem, text, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

            if (pvBits)
            {
                DWORD *px = (DWORD *)pvBits;
                int total = cx * cy;
                int i;
                for (i = 0; i < total; i++)
                {
                    px[i] |= 0xFF000000;
                }
            }

            SelectObject(hdcMem, hFontOld);
            DeleteObject(hFont);
            DeleteObject(hPen);
            DeleteObject(hBrush);
        }

        SelectObject(hdcMem, hbmOld);

        ZeroMemory(&ii, sizeof(ii));
        ii.fIcon = TRUE;
        ii.hbmMask = hbmMask;
        ii.hbmColor = hbmColor;
        hIcon = CreateIconIndirect(&ii);
    }

    if (hbmColor)
        DeleteObject(hbmColor);
    if (hbmMask)
        DeleteObject(hbmMask);
    DeleteDC(hdcMem);
    ReleaseDC(NULL, hdcScreen);

    return hIcon;
}

BOOL InitTrayIcon(HWND hwnd, DWORD initialPercent, const AppConfig *cfg)
{
    NOTIFYICONDATAW nid;
    HICON hIcon = CreatePercentTrayIcon(initialPercent, cfg);

    g_useTrayGuid = TRUE;
    InitTrayNid(&nid, hwnd, NIF_MESSAGE | NIF_ICON | NIF_TIP);
    nid.uCallbackMessage = WM_TRAYICON;
    nid.hIcon = hIcon;
    _snwprintf(nid.szTip, 128, L"MemLess - RAM: %lu%%", initialPercent);

    Shell_NotifyIconW(NIM_DELETE, &nid);
    if (!Shell_NotifyIconW(NIM_ADD, &nid))
    {
        g_useTrayGuid = FALSE;
        InitTrayNid(&nid, hwnd, NIF_MESSAGE | NIF_ICON | NIF_TIP);
        nid.uCallbackMessage = WM_TRAYICON;
        nid.hIcon = hIcon;
        _snwprintf(nid.szTip, 128, L"MemLess - RAM: %lu%%", initialPercent);
        if (!Shell_NotifyIconW(NIM_ADD, &nid))
        {
            if (hIcon)
                DestroyIcon(hIcon);
            return FALSE;
        }
    }

    g_trayAdded = TRUE;
    if (g_currentTrayIcon)
        DestroyIcon(g_currentTrayIcon);
    g_currentTrayIcon = hIcon;
    return TRUE;
}

void UpdateTrayIcon(HWND hwnd, DWORD percent, ULONGLONG usedBytes, ULONGLONG totalBytes, const AppConfig *cfg)
{
    NOTIFYICONDATAW nid;
    HICON hNewIcon;
    WCHAR usedStr[32], totalStr[32];

    if (!g_trayAdded)
        return;

    FormatBytesW(usedBytes, usedStr, 32);
    FormatBytesW(totalBytes, totalStr, 32);

    hNewIcon = CreatePercentTrayIcon(percent, cfg);

    InitTrayNid(&nid, hwnd, NIF_ICON | NIF_TIP);
    nid.hIcon = hNewIcon;
    _snwprintf(nid.szTip, 128, L"MemLess - RAM: %lu%% (%s / %s)", percent, usedStr, totalStr);
    nid.szTip[127] = L'\0';

    Shell_NotifyIconW(NIM_MODIFY, &nid);

    if (g_currentTrayIcon)
    {
        DestroyIcon(g_currentTrayIcon);
    }
    g_currentTrayIcon = hNewIcon;
}

void ShowTrayBalloon(HWND hwnd, LPCWSTR title, LPCWSTR message)
{
    NOTIFYICONDATAW nid;
    if (!g_trayAdded)
        return;

    InitTrayNid(&nid, hwnd, NIF_INFO);
    nid.dwInfoFlags = NIIF_INFO;
    wcsncpy(nid.szInfoTitle, title ? title : L"MemLess", 63);
    nid.szInfoTitle[63] = L'\0';
    wcsncpy(nid.szInfo, message ? message : L"", 255);
    nid.szInfo[255] = L'\0';

    Shell_NotifyIconW(NIM_MODIFY, &nid);
}

void ShowTrayContextMenu(HWND hwnd, const AppConfig *cfg)
{
    POINT pt;
    HMENU hMenu = CreatePopupMenu();
    HMENU hAreas = CreatePopupMenu();
    HMENU hAbove = CreatePopupMenu();
    HMENU hEvery = CreatePopupMenu();
    DWORD flags = cfg ? cfg->flushFlags : 0;

    if (!hMenu || !hAreas || !hAbove || !hEvery)
    {
        if (hMenu)
            DestroyMenu(hMenu);
        if (hAreas)
            DestroyMenu(hAreas);
        if (hAbove)
            DestroyMenu(hAbove);
        if (hEvery)
            DestroyMenu(hEvery);
        return;
    }

    /* Clean areas submenu */
    AppendMenuW(hAreas, MF_STRING | ((flags & MEM_FLUSH_WORKING_SET) ? MF_CHECKED : 0), IDM_TRAY_AREA_WORKING_SET,
                L"Working set");
    AppendMenuW(hAreas, MF_STRING | ((flags & MEM_FLUSH_SYSTEM_CACHE) ? MF_CHECKED : 0), IDM_TRAY_AREA_SYSTEM_CACHE,
                L"System file cache");
    AppendMenuW(hAreas, MF_STRING | ((flags & MEM_FLUSH_MODIFIED_FILE_CACHE) ? MF_CHECKED : 0),
                IDM_TRAY_AREA_MODIFIED_FILE_CACHE, L"Modified file cache");
    AppendMenuW(hAreas, MF_STRING | ((flags & MEM_FLUSH_MODIFIED_LIST) ? MF_CHECKED : 0), IDM_TRAY_AREA_MODIFIED_LIST,
                L"Modified page list*");
    AppendMenuW(hAreas, MF_STRING | ((flags & MEM_FLUSH_STANDBY_LIST) ? MF_CHECKED : 0), IDM_TRAY_AREA_STANDBY_LIST,
                L"Standby list*");
    AppendMenuW(hAreas, MF_STRING | ((flags & MEM_FLUSH_LOW_STANDBY) ? MF_CHECKED : 0), IDM_TRAY_AREA_LOW_STANDBY,
                L"Standby list (without priority)");
    AppendMenuW(hAreas, MF_STRING | ((flags & MEM_FLUSH_REGISTRY_CACHE) ? MF_CHECKED : 0), IDM_TRAY_AREA_REGISTRY_CACHE,
                L"Registry cache (win8.1+)");
    AppendMenuW(hAreas, MF_STRING | ((flags & MEM_FLUSH_COMBINE_PAGES) ? MF_CHECKED : 0), IDM_TRAY_AREA_COMBINE_PAGES,
                L"Combine memory lists (win10+)");

    /* Clean when above submenu */
    {
        BOOL on = (cfg && cfg->autoCleanEnabled && cfg->autoCleanPercentEnabled);
        DWORD pct = cfg ? cfg->autoCleanPercent : 90;
        AppendMenuW(hAbove, MF_STRING | (!on ? MF_CHECKED : 0), IDM_TRAY_ABOVE_OFF, I18N_Get(STR_TRAY_DISABLED));
        AppendMenuW(hAbove, MF_SEPARATOR, 0, NULL);
        AppendMenuW(hAbove, MF_STRING | ((on && pct == 60) ? MF_CHECKED : 0), IDM_TRAY_ABOVE_60, L"60%");
        AppendMenuW(hAbove, MF_STRING | ((on && pct == 70) ? MF_CHECKED : 0), IDM_TRAY_ABOVE_70, L"70%");
        AppendMenuW(hAbove, MF_STRING | ((on && pct == 80) ? MF_CHECKED : 0), IDM_TRAY_ABOVE_80, L"80%");
        AppendMenuW(hAbove, MF_STRING | ((on && pct == 85) ? MF_CHECKED : 0), IDM_TRAY_ABOVE_85, L"85%");
        AppendMenuW(hAbove, MF_STRING | ((on && pct == 90) ? MF_CHECKED : 0), IDM_TRAY_ABOVE_90, L"90%");
        AppendMenuW(hAbove, MF_STRING | ((on && pct == 95) ? MF_CHECKED : 0), IDM_TRAY_ABOVE_95, L"95%");
    }

    /* Clean every submenu */
    {
        BOOL on = (cfg && cfg->autoCleanEnabled && cfg->autoCleanIntervalEnabled);
        DWORD mins = cfg ? cfg->autoCleanIntervalMin : 30;
        AppendMenuW(hEvery, MF_STRING | (!on ? MF_CHECKED : 0), IDM_TRAY_EVERY_OFF, I18N_Get(STR_TRAY_DISABLED));
        AppendMenuW(hEvery, MF_SEPARATOR, 0, NULL);
        {
            static const int kMins[5] = { 5, 10, 15, 30, 60 };
            static const UINT kIds[5] = {
                IDM_TRAY_EVERY_5, IDM_TRAY_EVERY_10, IDM_TRAY_EVERY_15, IDM_TRAY_EVERY_30, IDM_TRAY_EVERY_60
            };
            int j;
            for (j = 0; j < 5; j++)
            {
                WCHAR mTxt[32];
                _snwprintf(mTxt, 32, I18N_Get(STR_FMT_MIN), kMins[j]);
                mTxt[31] = L'\0';
                AppendMenuW(hEvery, MF_STRING | ((on && (int)mins == kMins[j]) ? MF_CHECKED : 0), kIds[j], mTxt);
            }
        }
    }

    AppendMenuW(hMenu, MF_STRING, IDM_TRAY_SHOW, I18N_Get(STR_TRAY_OPEN));
    AppendMenuW(hMenu, MF_STRING, IDM_TRAY_FLUSH, I18N_Get(STR_BTN_LESS_MEM));
    AppendMenuW(hMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hAreas, I18N_Get(STR_TRAY_AREAS));
    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hAbove, I18N_Get(STR_TRAY_ABOVE));
    AppendMenuW(hMenu, MF_POPUP, (UINT_PTR)hEvery, I18N_Get(STR_TRAY_EVERY));
    AppendMenuW(hMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hMenu, MF_STRING, IDM_TRAY_SETTINGS, I18N_Get(STR_TRAY_SETTINGS));
    AppendMenuW(hMenu, MF_STRING, IDM_TRAY_EXIT, I18N_Get(STR_MENU_EXIT));

    SetMenuDefaultItem(hMenu, IDM_TRAY_SHOW, FALSE);
    GetCursorPos(&pt);
    SetForegroundWindow(hwnd);
    TrackPopupMenu(hMenu, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN, pt.x, pt.y, 0, hwnd, NULL);
    PostMessageW(hwnd, WM_NULL, 0, 0);
    DestroyMenu(hMenu);
}

void DestroyTrayIcon(HWND hwnd)
{
    if (g_trayAdded)
    {
        NOTIFYICONDATAW nid;
        InitTrayNid(&nid, hwnd, 0);
        Shell_NotifyIconW(NIM_DELETE, &nid);
        g_trayAdded = FALSE;
    }
    if (g_currentTrayIcon)
    {
        DestroyIcon(g_currentTrayIcon);
        g_currentTrayIcon = NULL;
    }
}
