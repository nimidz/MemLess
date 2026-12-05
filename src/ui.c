#include "ui.h"
#include "i18n.h"
#include "resource.h"
#include "settings.h"
#include <stdio.h>

#ifndef BCM_SETSHIELD
#define BCM_SETSHIELD 0x160C
#endif

#define GRAPH_HISTORY_LEN 60

static HFONT g_fontNormal = NULL;
static HWND g_graphRam = NULL;
static HWND g_btnToggleOverview = NULL;
static HWND g_listOverview = NULL;
static HWND g_btnFlush = NULL;
static BOOL g_overviewExpanded = TRUE;
static BOOL g_darkMode = FALSE;
static HBRUSH g_hDarkMenuBrush = NULL;
static void ApplyMenuBarTheme(HWND hwnd, BOOL dark);

static DWORD g_physPct = 0;
static DWORD g_pagePct = 0;
static DWORD g_warnPct = 65;
static DWORD g_critPct = 85;
static COLORREF g_warnColor = RGB(202, 128, 12);
static COLORREF g_critColor = RGB(192, 42, 42);
static WCHAR g_graphLabel[64] = L"RAM: 0%";

/* Compact Task Manager-style RAM Graph state */
static DWORD g_graphSamples[GRAPH_HISTORY_LEN];
static BOOL g_graphInited = FALSE;
static DWORD g_graphTick = 0;

static LRESULT CALLBACK RamGraphWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (msg == WM_PAINT)
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc;
        int w, h;
        HDC hdcMem;
        HBITMAP hbm, hbmOld;

        GetClientRect(hwnd, &rc);
        w = rc.right - rc.left;
        h = rc.bottom - rc.top;

        hdcMem = CreateCompatibleDC(hdc);
        hbm = CreateCompatibleBitmap(hdc, w, h);
        hbmOld = (HBITMAP)SelectObject(hdcMem, hbm);

        if (w > 4 && h > 4)
        {
            DWORD curPct = g_graphSamples[GRAPH_HISTORY_LEN - 1];
            COLORREF lineColor, fillColor, gridColor, borderColor;
            HBRUSH hBg, hFill;
            HPEN hGridPen, hLinePen, hBorderPen, hOldPen;
            HFONT hOldFont;
            POINT pts[GRAPH_HISTORY_LEN + 2];
            RECT rcTxt;
            int i;

            if (curPct >= g_critPct)
            {
                lineColor = g_darkMode ? RGB(220, 96, 96) : g_critColor;
                fillColor = g_darkMode ? RGB(88, 44, 48)
                                       : RGB((GetRValue(g_critColor) + 255 * 3) / 4, (GetGValue(g_critColor) + 255 * 3) / 4,
                                             (GetBValue(g_critColor) + 255 * 3) / 4);
                borderColor = g_darkMode ? RGB(150, 70, 74) : g_critColor;
            }
            else if (curPct >= g_warnPct)
            {
                lineColor = g_darkMode ? RGB(220, 158, 66) : g_warnColor;
                fillColor = g_darkMode ? RGB(84, 66, 38)
                                       : RGB((GetRValue(g_warnColor) + 255 * 3) / 4, (GetGValue(g_warnColor) + 255 * 3) / 4,
                                             (GetBValue(g_warnColor) + 255 * 3) / 4);
                borderColor = g_darkMode ? RGB(148, 108, 52) : g_warnColor;
            }
            else
            {
                lineColor   = g_darkMode ? RGB(96, 148, 204) : RGB(17, 125, 187);
                fillColor   = g_darkMode ? RGB(54, 78, 106)  : RGB(217, 236, 249);
                borderColor = g_darkMode ? RGB(68, 73, 80)   : RGB(130, 175, 208);
            }
            gridColor = g_darkMode ? RGB(52, 56, 62) : RGB(230, 238, 246);

            hBg = CreateSolidBrush(g_darkMode ? RGB(40, 43, 48) : RGB(252, 253, 255));
            FillRect(hdcMem, &rc, hBg);
            DeleteObject(hBg);

            /* Subtle Task Manager gridlines */
            hGridPen = CreatePen(PS_SOLID, 1, gridColor);
            hOldPen = (HPEN)SelectObject(hdcMem, hGridPen);
            for (i = 1; i <= 2; i++)
            {
                int gy = (h * i) / 3;
                MoveToEx(hdcMem, 1, gy, NULL);
                LineTo(hdcMem, w - 1, gy);
            }
            {
                int stepX = (w - 2) / 6;
                int offset = (int)(g_graphTick % 10) * stepX / 10;
                if (stepX > 6)
                {
                    int gx;
                    for (gx = w - 1 - offset; gx > 1; gx -= stepX)
                    {
                        MoveToEx(hdcMem, gx, 1, NULL);
                        LineTo(hdcMem, gx, h - 1);
                    }
                }
            }
            SelectObject(hdcMem, hOldPen);
            DeleteObject(hGridPen);

            /* Curve points */
            for (i = 0; i < GRAPH_HISTORY_LEN; i++)
            {
                DWORD val = g_graphSamples[i];
                if (val > 100)
                    val = 100;
                pts[i].x = 1 + (i * (w - 3)) / (GRAPH_HISTORY_LEN - 1);
                pts[i].y = (h - 2) - (int)((val * (DWORD)(h - 4)) / 100);
            }
            pts[GRAPH_HISTORY_LEN].x = w - 2;
            pts[GRAPH_HISTORY_LEN].y = h - 2;
            pts[GRAPH_HISTORY_LEN + 1].x = 1;
            pts[GRAPH_HISTORY_LEN + 1].y = h - 2;

            hFill = CreateSolidBrush(fillColor);
            hOldPen = (HPEN)SelectObject(hdcMem, GetStockObject(NULL_PEN));
            SelectObject(hdcMem, hFill);
            Polygon(hdcMem, pts, GRAPH_HISTORY_LEN + 2);
            DeleteObject(hFill);

            hLinePen = CreatePen(PS_SOLID, 1, lineColor);
            SelectObject(hdcMem, hLinePen);
            Polyline(hdcMem, pts, GRAPH_HISTORY_LEN);
            SelectObject(hdcMem, hOldPen);
            DeleteObject(hLinePen);

            /* Subtle regular-font readout inside top-left of graph */
            if (g_fontNormal)
            {
                hOldFont = (HFONT)SelectObject(hdcMem, g_fontNormal);
                SetBkMode(hdcMem, TRANSPARENT);
                SetTextColor(hdcMem, g_darkMode ? RGB(224, 227, 231) : RGB(50, 60, 70));
                rcTxt.left = 6;
                rcTxt.top = 3;
                rcTxt.right = w - 6;
                rcTxt.bottom = 20;
                DrawTextW(hdcMem, g_graphLabel, -1, &rcTxt, DT_LEFT | DT_SINGLELINE);
                SelectObject(hdcMem, hOldFont);
            }

            /* Border */
            hBorderPen = CreatePen(PS_SOLID, 1, borderColor);
            hOldPen = (HPEN)SelectObject(hdcMem, hBorderPen);
            SelectObject(hdcMem, GetStockObject(NULL_BRUSH));
            Rectangle(hdcMem, 0, 0, w, h);
            SelectObject(hdcMem, hOldPen);
            DeleteObject(hBorderPen);
        }

        BitBlt(hdc, 0, 0, w, h, hdcMem, 0, 0, SRCCOPY);
        SelectObject(hdcMem, hbmOld);
        DeleteObject(hbm);
        DeleteDC(hdcMem);
        EndPaint(hwnd, &ps);
        return 0;
    }
    else if (msg == WM_ERASEBKGND)
    {
        return 1;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static void RegisterRamGraphClass(HINSTANCE hInst)
{
    static BOOL registered = FALSE;
    if (!registered)
    {
        WNDCLASSEXW wc;
        ZeroMemory(&wc, sizeof(wc));
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = RamGraphWndProc;
        wc.hInstance = hInst;
        wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
        wc.lpszClassName = L"MemLess_RamGraph";
        RegisterClassExW(&wc);
        registered = TRUE;
    }
}

static void PushGraphSample(DWORD pct)
{
    int i;
    if (pct > 100)
        pct = 100;
    if (!g_graphInited)
    {
        for (i = 0; i < GRAPH_HISTORY_LEN; i++)
        {
            g_graphSamples[i] = pct;
        }
        g_graphInited = TRUE;
    }
    else
    {
        for (i = 0; i < GRAPH_HISTORY_LEN - 1; i++)
        {
            g_graphSamples[i] = g_graphSamples[i + 1];
        }
        g_graphSamples[GRAPH_HISTORY_LEN - 1] = pct;
    }
    g_graphTick++;
    if (g_graphRam)
    {
        InvalidateRect(g_graphRam, NULL, FALSE);
    }
}

static void AddListColumn(HWND hList, int idx, LPCWSTR title, int width, int fmt)
{
    LVCOLUMNW lvc;
    ZeroMemory(&lvc, sizeof(lvc));
    lvc.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT;
    lvc.fmt = fmt;
    lvc.cx = width;
    lvc.pszText = (LPWSTR)title;
    ListView_InsertColumn(hList, idx, &lvc);
}

static void AddGroup(HWND hList, int groupId, LPCWSTR header)
{
    LVGROUP lvg;
    ZeroMemory(&lvg, sizeof(lvg));
    lvg.cbSize = sizeof(lvg);
    lvg.mask = LVGF_HEADER | LVGF_GROUPID;
    lvg.pszHeader = (LPWSTR)header;
    lvg.iGroupId = groupId;
    ListView_InsertGroup(hList, -1, &lvg);
}

static void AddGroupedRow(HWND hList, int row, int groupId, LPCWSTR label)
{
    LVITEMW lvi;
    ZeroMemory(&lvi, sizeof(lvi));
    lvi.mask = LVIF_TEXT | LVIF_GROUPID;
    lvi.iItem = row;
    lvi.iGroupId = groupId;
    lvi.pszText = (LPWSTR)label;
    ListView_InsertItem(hList, &lvi);
    ListView_SetItemText(hList, row, 1, L"-");
}

void UI_CreateControls(HWND hwnd, HINSTANCE hInst, const AppConfig *cfg, BOOL isElevated)
{
    DWORD exStyle = LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER;

    RegisterRamGraphClass(hInst);

    /* Single clean regular font everywhere (no bold) */
    g_fontNormal = CreateFontW(-12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                               CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");

    /* Top Row: Compact RAM graph (left) + Flush Memory Split Button (right) */
    g_graphRam = CreateWindowExW(0, L"MemLess_RamGraph", L"", WS_CHILD | WS_VISIBLE, 10, 10, 212, 46, hwnd,
                                 (HMENU)(INT_PTR)IDC_GRAPH_RAM, hInst, NULL);

    g_btnFlush = CreateWindowExW(0, L"BUTTON", L"Less Memory", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_SPLITBUTTON, 228,
                                 10, 122, 46, hwnd, (HMENU)(INT_PTR)IDC_BTN_FLUSH, hInst, NULL);
    SendMessageW(g_btnFlush, WM_SETFONT, (WPARAM)g_fontNormal, TRUE);
    if (!isElevated)
    {
        SendMessageW(g_btnFlush, BCM_SETSHIELD, 0, TRUE);
    }

    /* Collapse/Expand Memory Details toggle button */
    g_overviewExpanded = cfg ? cfg->overviewExpanded : TRUE;
    g_btnToggleOverview =
        CreateWindowExW(0, L"BUTTON", L"\x25BE Memory Details", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 10,
                        64, 340, 22, hwnd, (HMENU)(INT_PTR)IDC_BTN_TOGGLE_OVERVIEW, hInst, NULL);
    SendMessageW(g_btnToggleOverview, WM_SETFONT, (WPARAM)g_fontNormal, TRUE);

    /* Clean 4-column grid ListView (Pool | Used | Free | Load) */
    g_listOverview = CreateWindowExW(0, WC_LISTVIEWW, L"",
                                     WS_CHILD | WS_VISIBLE | WS_BORDER | LVS_REPORT | LVS_SINGLESEL | LVS_NOSORTHEADER,
                                     10, 92, 340, 158, hwnd, (HMENU)(INT_PTR)IDC_LIST_OVERVIEW, hInst, NULL);
    SendMessageW(g_listOverview, WM_SETFONT, (WPARAM)g_fontNormal, TRUE);
    ListView_SetExtendedListViewStyle(g_listOverview, exStyle | LVS_EX_GRIDLINES);
    AddListColumn(g_listOverview, 0, L"Memory Pool", 118, LVCFMT_LEFT);
    AddListColumn(g_listOverview, 1, L"Used", 76, LVCFMT_RIGHT);
    AddListColumn(g_listOverview, 2, L"Free", 76, LVCFMT_RIGHT);
    AddListColumn(g_listOverview, 3, L"Load", 50, LVCFMT_RIGHT);

    {
        static const WCHAR *kPools[] = {L"Physical RAM", L"Page File",    L"Commit Charge",
                                        L"System Cache", L"Kernel Paged", L"Kernel Non-Paged"};
        int i;
        for (i = 0; i < 6; i++)
        {
            LVITEMW lvi;
            ZeroMemory(&lvi, sizeof(lvi));
            lvi.mask = LVIF_TEXT;
            lvi.iItem = i;
            lvi.pszText = (LPWSTR)kPools[i];
            ListView_InsertItem(g_listOverview, &lvi);
            ListView_SetItemText(g_listOverview, i, 1, L"-");
            ListView_SetItemText(g_listOverview, i, 2, L"-");
            ListView_SetItemText(g_listOverview, i, 3, L"-");
        }
    }

    /* Embedded Settings Controls (540x380 client when active) */
    Settings_CreateControls(hwnd, hInst, g_fontNormal, cfg);
    UI_SetOverviewExpanded(g_overviewExpanded);
}

void UI_SetOverviewExpanded(BOOL expanded)
{
    g_overviewExpanded = expanded;
    if (g_btnToggleOverview)
    {
        SetWindowTextW(g_btnToggleOverview,
                       expanded ? I18N_Get(STR_BTN_DETAILS_OPEN) : I18N_Get(STR_BTN_DETAILS_CLOSE));
    }
    UI_SetView(0);
}

void UI_ApplyLanguage(HWND hwnd)
{
    HMENU hMenu = GetMenu(hwnd);
    if (hMenu)
    {
        ModifyMenuW(hMenu, 0, MF_BYPOSITION | MF_STRING | MF_POPUP, (UINT_PTR)GetSubMenu(hMenu, 0),
                    I18N_Get(STR_MENU_ACTION));
        ModifyMenuW(hMenu, 1, MF_BYPOSITION | MF_STRING, IDM_VIEW_OVERVIEW, I18N_Get(STR_MENU_MONITOR));
        ModifyMenuW(hMenu, 2, MF_BYPOSITION | MF_STRING, IDM_VIEW_SETTINGS, I18N_Get(STR_MENU_SETTINGS));
        ModifyMenuW(hMenu, 3, MF_BYPOSITION | MF_STRING | MF_POPUP, (UINT_PTR)GetSubMenu(hMenu, 3),
                    I18N_Get(STR_MENU_HELP));

        ModifyMenuW(hMenu, IDM_FILE_FLUSH, MF_BYCOMMAND | MF_STRING, IDM_FILE_FLUSH, I18N_Get(STR_MENU_LESS_MEM));
        ModifyMenuW(hMenu, IDM_FILE_EXIT, MF_BYCOMMAND | MF_STRING, IDM_FILE_EXIT, I18N_Get(STR_MENU_EXIT));
        ModifyMenuW(hMenu, IDM_HELP_ABOUT, MF_BYCOMMAND | MF_STRING, IDM_HELP_ABOUT, I18N_Get(STR_MENU_ABOUT));
        DrawMenuBar(hwnd);
        if (g_darkMode) ApplyMenuBarTheme(hwnd, TRUE);
    }

    if (g_btnFlush)
    {
        SetWindowTextW(g_btnFlush, I18N_Get(STR_BTN_LESS_MEM));
    }
    if (g_btnToggleOverview)
    {
        SetWindowTextW(g_btnToggleOverview,
                       g_overviewExpanded ? I18N_Get(STR_BTN_DETAILS_OPEN) : I18N_Get(STR_BTN_DETAILS_CLOSE));
    }

    if (g_listOverview)
    {
        static const I18nKey kColKeys[4] = { STR_COL_POOL, STR_COL_USED, STR_COL_FREE, STR_COL_LOAD };
        static const I18nKey kPoolKeys[6] = {
            STR_POOL_PHYS, STR_POOL_PAGE, STR_POOL_COMMIT,
            STR_POOL_CACHE, STR_POOL_KPAGED, STR_POOL_KNONPAGED
        };
        int i;
        for (i = 0; i < 4; i++)
        {
            LVCOLUMNW lvc;
            ZeroMemory(&lvc, sizeof(lvc));
            lvc.mask = LVCF_TEXT;
            lvc.pszText = (LPWSTR)I18N_Get(kColKeys[i]);
            ListView_SetColumn(g_listOverview, i, &lvc);
        }
        for (i = 0; i < 6; i++)
        {
            ListView_SetItemText(g_listOverview, i, 0, (LPWSTR)I18N_Get(kPoolKeys[i]));
        }
    }
}

void UI_SetView(int viewIndex)
{
    BOOL showOverview = (viewIndex == 0);
    HWND hwndParent = GetParent(g_btnFlush);

    if (hwndParent)
    {
        RECT rcWin;
        DWORD dwStyle = (DWORD)GetWindowLongPtrW(hwndParent, GWL_STYLE);
        rcWin.left = 0;
        rcWin.top = 0;
        if (showOverview)
        {
            rcWin.right = 360;
            rcWin.bottom = g_overviewExpanded ? 260 : 96;
        }
        else
        {
            rcWin.right = 440;
            rcWin.bottom = 340;
        }
        AdjustWindowRectEx(&rcWin, dwStyle, TRUE, 0);
        SetWindowPos(hwndParent, NULL, 0, 0, rcWin.right - rcWin.left, rcWin.bottom - rcWin.top,
                     SWP_NOMOVE | SWP_NOZORDER);
    }

    ShowWindow(g_graphRam, showOverview ? SW_SHOW : SW_HIDE);
    ShowWindow(g_btnFlush, showOverview ? SW_SHOW : SW_HIDE);
    ShowWindow(g_btnToggleOverview, showOverview ? SW_SHOW : SW_HIDE);
    ShowWindow(g_listOverview, (showOverview && g_overviewExpanded) ? SW_SHOW : SW_HIDE);

    Settings_Show(!showOverview);
}

void UI_UpdateMemoryStats(const MemSnapshot *snap, const AppConfig *cfg)
{
    WCHAR buf[128], sUsed[32], sAvail[32], sTotal[32];

    if (!snap)
        return;

    if (cfg)
    {
        g_warnPct = cfg->trayWarnPercent;
        g_critPct = cfg->trayCritPercent;
        g_warnColor = cfg->trayWarnColor;
        g_critColor = cfg->trayCritColor;
    }

    g_physPct = snap->loadPercent;
    g_pagePct = (snap->pageTotal > 0) ? (DWORD)((snap->pageUsed * 100ULL) / snap->pageTotal) : 0;

    FormatBytesW(snap->physUsed, sUsed, 32);
    FormatBytesW(snap->physTotal, sTotal, 32);
    _snwprintf(g_graphLabel, 64, L"RAM: %lu%% (%s / %s)", snap->loadPercent, sUsed, sTotal);
    g_graphLabel[63] = L'\0';

    PushGraphSample(snap->loadPercent);

    /* Row 0: Physical RAM */
    {
        double exactPct = (snap->physTotal > 0) ? ((double)snap->physUsed * 100.0 / (double)snap->physTotal) : 0.0;
        FormatBytesW(snap->physUsed, sUsed, 32);
        FormatBytesW(snap->physAvail, sAvail, 32);
        _snwprintf(buf, 128, L"%.1f%%", exactPct);
        ListView_SetItemText(g_listOverview, 0, 1, sUsed);
        ListView_SetItemText(g_listOverview, 0, 2, sAvail);
        ListView_SetItemText(g_listOverview, 0, 3, buf);
    }

    /* Row 1: Page File */
    {
        double pagePct = (snap->pageTotal > 0) ? ((double)snap->pageUsed * 100.0 / (double)snap->pageTotal) : 0.0;
        FormatBytesW(snap->pageUsed, sUsed, 32);
        FormatBytesW(snap->pageAvail, sAvail, 32);
        _snwprintf(buf, 128, L"%.1f%%", pagePct);
        ListView_SetItemText(g_listOverview, 1, 1, sUsed);
        ListView_SetItemText(g_listOverview, 1, 2, sAvail);
        ListView_SetItemText(g_listOverview, 1, 3, buf);
    }

    /* Row 2: Commit Charge */
    {
        ULONGLONG commitAvail = (snap->commitLimit >= snap->commitTotal) ? (snap->commitLimit - snap->commitTotal) : 0;
        double commitPct =
            (snap->commitLimit > 0) ? ((double)snap->commitTotal * 100.0 / (double)snap->commitLimit) : 0.0;
        FormatBytesW(snap->commitTotal, sUsed, 32);
        FormatBytesW(commitAvail, sAvail, 32);
        _snwprintf(buf, 128, L"%.1f%%", commitPct);
        ListView_SetItemText(g_listOverview, 2, 1, sUsed);
        ListView_SetItemText(g_listOverview, 2, 2, sAvail);
        ListView_SetItemText(g_listOverview, 2, 3, buf);
    }

    /* Row 3: System Cache */
    FormatBytesW(snap->systemCache, sUsed, 32);
    ListView_SetItemText(g_listOverview, 3, 1, sUsed);
    ListView_SetItemText(g_listOverview, 3, 2, L"-");
    ListView_SetItemText(g_listOverview, 3, 3, L"-");

    /* Row 4: Kernel Paged */
    FormatBytesW(snap->kernelPaged, sUsed, 32);
    ListView_SetItemText(g_listOverview, 4, 1, sUsed);
    ListView_SetItemText(g_listOverview, 4, 2, L"-");
    ListView_SetItemText(g_listOverview, 4, 3, L"-");

    /* Row 5: Kernel Non-Paged */
    FormatBytesW(snap->kernelNonpaged, sUsed, 32);
    ListView_SetItemText(g_listOverview, 5, 1, sUsed);
    ListView_SetItemText(g_listOverview, 5, 2, L"-");
    ListView_SetItemText(g_listOverview, 5, 3, L"-");
}

LRESULT UI_HandleOverviewCustomDraw(LPNMLVCUSTOMDRAW cd)
{
    if (!cd)
        return CDRF_DODEFAULT;

    if (cd->nmcd.dwDrawStage == CDDS_PREPAINT)
    {
        return CDRF_NOTIFYITEMDRAW;
    }
    if (cd->nmcd.dwDrawStage == CDDS_ITEMPREPAINT)
    {
        DWORD row = (DWORD)cd->nmcd.dwItemSpec;
        DWORD pct = 0;
        if (row == 0)
            pct = g_physPct;
        else if (row == 1)
            pct = g_pagePct;

        if (pct >= g_critPct)
        {
            cd->clrText = g_darkMode ? RGB(230, 108, 108) : g_critColor;
            return CDRF_NEWFONT;
        }
        else if (pct >= g_warnPct)
        {
            cd->clrText = g_darkMode ? RGB(228, 168, 76) : g_warnColor;
            return CDRF_NEWFONT;
        }
        else if (g_darkMode)
        {
            cd->clrText = RGB(224, 227, 231);
            cd->clrTextBk = RGB(40, 43, 48);
            return CDRF_NEWFONT;
        }
    }
    return CDRF_DODEFAULT;
}

void UI_ShowFlushSplitMenu(HWND hwnd)
{
    RECT rc;
    HMENU hMenu = CreatePopupMenu();
    if (!hMenu)
        return;

    AppendMenuW(hMenu, MF_STRING, IDM_FLUSH_WORKING_SET, L"Working set");
    AppendMenuW(hMenu, MF_STRING, IDM_FLUSH_SYSTEM_CACHE, L"System file cache");
    AppendMenuW(hMenu, MF_STRING, IDM_FLUSH_MODIFIED_FILE_CACHE, L"Modified file cache");
    AppendMenuW(hMenu, MF_STRING, IDM_FLUSH_MODIFIED_LIST, L"Modified page list*");
    AppendMenuW(hMenu, MF_STRING, IDM_FLUSH_STANDBY_LIST, L"Standby list*");
    AppendMenuW(hMenu, MF_STRING, IDM_FLUSH_LOW_STANDBY, L"Standby list (without priority)");
    AppendMenuW(hMenu, MF_STRING, IDM_FLUSH_REGISTRY_CACHE, L"Registry cache (win8.1+)");
    AppendMenuW(hMenu, MF_STRING, IDM_FLUSH_COMBINE_PAGES, L"Combine memory lists (win10+)");

    GetWindowRect(g_btnFlush, &rc);
    TrackPopupMenu(hMenu, TPM_LEFTALIGN | TPM_TOPALIGN, rc.left, rc.bottom, 0, hwnd, NULL);
    DestroyMenu(hMenu);
}

void UI_Cleanup(void)
{
    if (g_fontNormal)
    {
        DeleteObject(g_fontNormal);
        g_fontNormal = NULL;
    }
}

static I18nKey SubmenuIdToKey(UINT id)
{
    switch (id)
    {
    case IDM_FILE_FLUSH: return STR_MENU_LESS_MEM;
    case IDM_FILE_EXIT:  return STR_MENU_EXIT;
    case IDM_HELP_ABOUT: return STR_MENU_ABOUT;
    default:             return STR_MENU_ABOUT;
    }
}

static void ApplyMenuBarTheme(HWND hwnd, BOOL dark)
{
    typedef int (WINAPI *PFN_SetPreferredAppMode)(int);
    typedef void (WINAPI *PFN_FlushMenuThemes)(void);
    static const I18nKey kTopKeys[4] = { STR_MENU_ACTION, STR_MENU_MONITOR, STR_MENU_SETTINGS, STR_MENU_HELP };
    HMENU hMenu = GetMenu(hwnd);
    HMODULE hUx;
    MENUINFO mi;
    int i;

    if (!hMenu) return;

    hUx = LoadLibraryW(L"uxtheme.dll");
    if (hUx)
    {
        PFN_SetPreferredAppMode pfnAppMode = (PFN_SetPreferredAppMode)GetProcAddress(hUx, MAKEINTRESOURCEA(135));
        PFN_FlushMenuThemes pfnFlushMenus = (PFN_FlushMenuThemes)GetProcAddress(hUx, MAKEINTRESOURCEA(136));
        if (pfnAppMode) pfnAppMode(dark ? 1 /* AllowDark */ : 0 /* Default */);
        if (pfnFlushMenus) pfnFlushMenus();
        FreeLibrary(hUx);
    }

    if (dark && !g_hDarkMenuBrush)
        g_hDarkMenuBrush = CreateSolidBrush(RGB(38, 41, 46));

    ZeroMemory(&mi, sizeof(mi));
    mi.cbSize = sizeof(mi);
    mi.fMask = MIM_BACKGROUND | MIM_APPLYTOSUBMENUS;
    mi.hbrBack = dark ? g_hDarkMenuBrush : NULL;
    SetMenuInfo(hMenu, &mi);

    for (i = 0; i < 4; i++)
    {
        MENUITEMINFOW mii;
        HMENU hSub;
        ZeroMemory(&mii, sizeof(mii));
        mii.cbSize = sizeof(mii);
        mii.fMask = MIIM_FTYPE | MIIM_DATA;
        if (GetMenuItemInfoW(hMenu, i, TRUE, &mii))
        {
            if (dark)
                mii.fType |= MFT_OWNERDRAW;
            else
                mii.fType &= ~MFT_OWNERDRAW;
            mii.dwItemData = (ULONG_PTR)kTopKeys[i];
            SetMenuItemInfoW(hMenu, i, TRUE, &mii);
        }

        hSub = GetSubMenu(hMenu, i);
        if (hSub)
        {
            int j, count = GetMenuItemCount(hSub);
            for (j = 0; j < count; j++)
            {
                MENUITEMINFOW smii;
                ZeroMemory(&smii, sizeof(smii));
                smii.cbSize = sizeof(smii);
                smii.fMask = MIIM_FTYPE | MIIM_ID | MIIM_DATA;
                if (GetMenuItemInfoW(hSub, j, TRUE, &smii))
                {
                    if (dark)
                    {
                        smii.fType |= MFT_OWNERDRAW;
                        smii.dwItemData = (smii.fType & MFT_SEPARATOR)
                            ? (ULONG_PTR)0x20000
                            : ((ULONG_PTR)0x10000 | (ULONG_PTR)SubmenuIdToKey(smii.wID));
                    }
                    else
                    {
                        smii.fType &= ~MFT_OWNERDRAW;
                        smii.dwItemData = 0;
                    }
                    SetMenuItemInfoW(hSub, j, TRUE, &smii);
                }
            }
        }
    }
    DrawMenuBar(hwnd);
}

BOOL UI_HandleMenuMeasureItem(HWND hwnd, LPMEASUREITEMSTRUCT mis)
{
    HDC hdc;
    HFONT hOld;
    SIZE sz = { 48, 20 };
    LPCWSTR txt;
    WCHAR clean[64];
    int i, j = 0;
    BOOL isSub;

    if (!mis || mis->CtlType != ODT_MENU) return FALSE;
    if (mis->itemData == 0x20000)
    {
        mis->itemWidth = 80;
        mis->itemHeight = 7;
        return TRUE;
    }

    isSub = (mis->itemData & 0x10000) != 0;
    txt = I18N_Get((I18nKey)(mis->itemData & 0xFFFF));
    for (i = 0; txt[i] && j < 63; i++)
    {
        if (txt[i] != L'&') clean[j++] = txt[i];
    }
    clean[j] = L'\0';

    hdc = GetDC(hwnd);
    hOld = g_fontNormal ? (HFONT)SelectObject(hdc, g_fontNormal) : NULL;
    GetTextExtentPoint32W(hdc, clean, j, &sz);
    if (hOld) SelectObject(hdc, hOld);
    ReleaseDC(hwnd, hdc);

    mis->itemWidth = (UINT)(sz.cx + (isSub ? 36 : 8));
    mis->itemHeight = (UINT)(sz.cy + (isSub ? 10 : 6));
    return TRUE;
}

BOOL UI_HandleMenuDrawItem(LPDRAWITEMSTRUCT dis)
{
    LPCWSTR txt;
    WCHAR clean[64];
    int i, j = 0;
    BOOL hot, isSub;
    HBRUSH hBg;
    HFONT hOld;
    RECT rc;

    if (!dis || dis->CtlType != ODT_MENU) return FALSE;

    if (dis->itemData == 0x20000)
    {
        HPEN hPen = CreatePen(PS_SOLID, 1, RGB(66, 70, 78));
        HPEN hOldPen;
        int cy = (dis->rcItem.top + dis->rcItem.bottom) / 2;
        hBg = CreateSolidBrush(RGB(38, 41, 46));
        FillRect(dis->hDC, &dis->rcItem, hBg);
        DeleteObject(hBg);
        hOldPen = (HPEN)SelectObject(dis->hDC, hPen);
        MoveToEx(dis->hDC, dis->rcItem.left + 8, cy, NULL);
        LineTo(dis->hDC, dis->rcItem.right - 8, cy);
        SelectObject(dis->hDC, hOldPen);
        DeleteObject(hPen);
        return TRUE;
    }

    isSub = (dis->itemData & 0x10000) != 0;
    txt = I18N_Get((I18nKey)(dis->itemData & 0xFFFF));
    for (i = 0; txt[i] && j < 63; i++)
    {
        if (txt[i] != L'&') clean[j++] = txt[i];
    }
    clean[j] = L'\0';

    hot = (dis->itemState & (ODS_SELECTED | ODS_HOTLIGHT)) != 0;
    hBg = CreateSolidBrush(hot ? RGB(58, 62, 70) : RGB(38, 41, 46));
    FillRect(dis->hDC, &dis->rcItem, hBg);
    DeleteObject(hBg);

    SetBkMode(dis->hDC, TRANSPARENT);
    SetTextColor(dis->hDC, RGB(224, 227, 231));
    hOld = g_fontNormal ? (HFONT)SelectObject(dis->hDC, g_fontNormal) : NULL;
    rc = dis->rcItem;
    if (isSub)
    {
        rc.left += 16;
        DrawTextW(dis->hDC, clean, j, &rc, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    }
    else
    {
        DrawTextW(dis->hDC, clean, j, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
    if (hOld) SelectObject(dis->hDC, hOld);
    return TRUE;
}

BOOL UI_IsOverviewHeader(HWND hwndFrom)
{
    return (g_listOverview && hwndFrom && hwndFrom == ListView_GetHeader(g_listOverview));
}

LRESULT UI_HandleHeaderCustomDraw(HWND hwndHdr, LPNMCUSTOMDRAW cd)
{
    static const I18nKey kColKeys[4] = { STR_COL_POOL, STR_COL_USED, STR_COL_FREE, STR_COL_LOAD };
    if (!g_darkMode || !cd)
        return CDRF_DODEFAULT;

    if (cd->dwDrawStage == CDDS_PREPAINT)
    {
        RECT rcHdr;
        HBRUSH hBg = CreateSolidBrush(RGB(48, 52, 58));
        HPEN hPen = CreatePen(PS_SOLID, 1, RGB(66, 70, 78));
        HPEN hOldPen;
        GetClientRect(hwndHdr, &rcHdr);
        FillRect(cd->hdc, &rcHdr, hBg);
        DeleteObject(hBg);
        hOldPen = (HPEN)SelectObject(cd->hdc, hPen);
        MoveToEx(cd->hdc, rcHdr.left, rcHdr.bottom - 1, NULL);
        LineTo(cd->hdc, rcHdr.right, rcHdr.bottom - 1);
        SelectObject(cd->hdc, hOldPen);
        DeleteObject(hPen);
        return CDRF_NOTIFYITEMDRAW;
    }

    if (cd->dwDrawStage == CDDS_ITEMPREPAINT)
    {
        int idx = (int)cd->dwItemSpec;
        RECT rc = cd->rc;
        HBRUSH hBg = CreateSolidBrush((cd->uItemState & CDIS_HOT) ? RGB(58, 62, 70) : RGB(48, 52, 58));
        HPEN hPen = CreatePen(PS_SOLID, 1, RGB(66, 70, 78));
        HPEN hOldPen;
        HFONT hOldFont;
        UINT fmt = (idx == 0) ? (DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS)
                              : (DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

        FillRect(cd->hdc, &rc, hBg);
        DeleteObject(hBg);

        hOldPen = (HPEN)SelectObject(cd->hdc, hPen);
        MoveToEx(cd->hdc, rc.right - 1, rc.top + 3, NULL);
        LineTo(cd->hdc, rc.right - 1, rc.bottom - 3);
        MoveToEx(cd->hdc, rc.left, rc.bottom - 1, NULL);
        LineTo(cd->hdc, rc.right, rc.bottom - 1);
        SelectObject(cd->hdc, hOldPen);
        DeleteObject(hPen);

        if (idx >= 0 && idx < 4)
        {
            rc.left += 6;
            rc.right -= 6;
            SetBkMode(cd->hdc, TRANSPARENT);
            SetTextColor(cd->hdc, RGB(224, 227, 231));
            hOldFont = g_fontNormal ? (HFONT)SelectObject(cd->hdc, g_fontNormal) : NULL;
            DrawTextW(cd->hdc, I18N_Get(kColKeys[idx]), -1, &rc, fmt);
            if (hOldFont) SelectObject(cd->hdc, hOldFont);
        }
        return CDRF_SKIPDEFAULT;
    }

    return CDRF_DODEFAULT;
}

void UI_ApplyTheme(HWND hwnd, BOOL dark)
{
    typedef HRESULT (WINAPI *PFN_DwmSetWindowAttribute)(HWND, DWORD, LPCVOID, DWORD);
    typedef HRESULT (WINAPI *PFN_SetWindowTheme)(HWND, LPCWSTR, LPCWSTR);
    HMODULE hDwm, hUx;
    COLORREF bgSurf = dark ? RGB(40, 43, 48) : GetSysColor(COLOR_WINDOW);
    COLORREF txtCol = dark ? RGB(224, 227, 231) : GetSysColor(COLOR_WINDOWTEXT);

    g_darkMode = dark;

    hDwm = LoadLibraryW(L"dwmapi.dll");
    if (hDwm)
    {
        PFN_DwmSetWindowAttribute pfnDwm = (PFN_DwmSetWindowAttribute)GetProcAddress(hDwm, "DwmSetWindowAttribute");
        if (pfnDwm)
        {
            BOOL val = dark ? TRUE : FALSE;
            if (FAILED(pfnDwm(hwnd, 20 /* DWMWA_USE_IMMERSIVE_DARK_MODE */, &val, sizeof(val))))
                pfnDwm(hwnd, 19, &val, sizeof(val));
        }
        FreeLibrary(hDwm);
    }

    hUx = LoadLibraryW(L"uxtheme.dll");
    if (hUx)
    {
        PFN_SetWindowTheme pfnTheme = (PFN_SetWindowTheme)GetProcAddress(hUx, "SetWindowTheme");
        if (pfnTheme)
        {
            LPCWSTR themeName = dark ? L"DarkMode_Explorer" : L"Explorer";
            if (g_btnFlush) pfnTheme(g_btnFlush, themeName, NULL);
            if (g_btnToggleOverview) pfnTheme(g_btnToggleOverview, themeName, NULL);
            if (g_listOverview)
            {
                HWND hHdr = ListView_GetHeader(g_listOverview);
                pfnTheme(g_listOverview, themeName, NULL);
                if (hHdr) pfnTheme(hHdr, dark ? L"DarkMode_ItemsView" : L"Explorer", NULL);
            }
        }
        FreeLibrary(hUx);
    }

    if (g_listOverview)
    {
        ListView_SetExtendedListViewStyle(g_listOverview,
            LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | (dark ? 0 : LVS_EX_GRIDLINES));
        ListView_SetBkColor(g_listOverview, bgSurf);
        ListView_SetTextBkColor(g_listOverview, bgSurf);
        ListView_SetTextColor(g_listOverview, txtCol);
        InvalidateRect(g_listOverview, NULL, TRUE);
    }

    if (g_graphRam)
        InvalidateRect(g_graphRam, NULL, FALSE);

    Settings_ApplyTheme(dark);
    ApplyMenuBarTheme(hwnd, dark);
    RedrawWindow(hwnd, NULL, NULL, RDW_ERASE | RDW_INVALIDATE | RDW_UPDATENOW | RDW_ALLCHILDREN);
}
