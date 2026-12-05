#include "settings.h"
#include "i18n.h"
#include "memory.h"
#include "resource.h"
#include "updater.h"
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>
#include <stdio.h>

static HWND g_hParent   = NULL;
static HWND g_hListCat  = NULL;
static HWND g_catPanels[5] = { NULL, NULL, NULL, NULL, NULL };
static int  g_activeCat = 0;
static BOOL g_visible   = FALSE;
static BOOL g_syncing   = FALSE;
static BOOL g_darkMode  = FALSE;
static HBRUSH g_hDarkBgBrush   = NULL;
static HBRUSH g_hDarkSurfBrush = NULL;

static COLORREF g_normalColorPreview = RGB(28, 132, 68);
static COLORREF g_warnColorPreview = RGB(202, 128, 12);
static COLORREF g_critColorPreview = RGB(192, 42, 42);
static COLORREF g_customColors[16] = { 0 };
static WCHAR    g_trayFontName[LF_FACESIZE] = L"Segoe UI";
static int      g_trayFontSize = 9;
static BOOL     g_trayFontBold = TRUE;

static const struct {
    DWORD flag;
    LPCWSTR label;
} kMemRegions[] = {
    { MEM_FLUSH_WORKING_SET,         L"Working set" },
    { MEM_FLUSH_SYSTEM_CACHE,        L"System file cache" },
    { MEM_FLUSH_MODIFIED_LIST,       L"Modified page list*" },
    { MEM_FLUSH_STANDBY_LIST,        L"Standby list*" },
    { MEM_FLUSH_LOW_STANDBY,         L"Standby list (no priority)" },
    { MEM_FLUSH_MODIFIED_FILE_CACHE, L"Modified file cache" },
    { MEM_FLUSH_REGISTRY_CACHE,      L"Registry cache (win8.1+)" },
    { MEM_FLUSH_COMBINE_PAGES,       L"Combine memory (win10+)" }
};

static const WCHAR *kTrayClickNames[] = {
    L"Open / Hide",
    L"Less memory",
    L"Toggle Auto-Clean",
    L"Open Settings",
    L"Trim Working Set",
    L"Purge Standby List",
    L"Nothing"
};

static LRESULT CALLBACK SettingsPageWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (msg == WM_ERASEBKGND) {
        RECT rc;
        GetClientRect(hwnd, &rc);
        FillRect((HDC)wParam, &rc, (g_darkMode && g_hDarkBgBrush) ? g_hDarkBgBrush : (HBRUSH)(COLOR_BTNFACE + 1));
        return 1;
    }
    if (g_darkMode && (msg == WM_CTLCOLORSTATIC || msg == WM_CTLCOLORBTN)) {
        HDC hdc = (HDC)wParam;
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, RGB(224, 227, 231));
        return (LRESULT)(g_hDarkBgBrush ? g_hDarkBgBrush : GetStockObject(BLACK_BRUSH));
    }
    if (g_darkMode && (msg == WM_CTLCOLOREDIT || msg == WM_CTLCOLORLISTBOX)) {
        HDC hdc = (HDC)wParam;
        SetBkColor(hdc, RGB(40, 43, 48));
        SetTextColor(hdc, RGB(224, 227, 231));
        return (LRESULT)(g_hDarkSurfBrush ? g_hDarkSurfBrush : GetStockObject(BLACK_BRUSH));
    }
    if (msg == WM_DRAWITEM) {
        LPDRAWITEMSTRUCT dis = (LPDRAWITEMSTRUCT)lParam;
        if (dis && (dis->CtlID == IDC_SET_BTN_NORMAL_COL ||
                    dis->CtlID == IDC_SET_BTN_WARN_COLOR ||
                    dis->CtlID == IDC_SET_BTN_CRIT_COLOR)) {
            COLORREF col = g_normalColorPreview;
            if (dis->CtlID == IDC_SET_BTN_WARN_COLOR) col = g_warnColorPreview;
            else if (dis->CtlID == IDC_SET_BTN_CRIT_COLOR) col = g_critColorPreview;
            HBRUSH hBr = CreateSolidBrush(col);
            HPEN hPen = CreatePen(PS_SOLID, 1, RGB(90, 90, 90));
            HPEN hOldPen = (HPEN)SelectObject(dis->hDC, hPen);
            HBRUSH hOldBr = (HBRUSH)SelectObject(dis->hDC, hBr);
            Rectangle(dis->hDC, dis->rcItem.left, dis->rcItem.top, dis->rcItem.right, dis->rcItem.bottom);
            SelectObject(dis->hDC, hOldBr);
            SelectObject(dis->hDC, hOldPen);
            DeleteObject(hPen);
            DeleteObject(hBr);
            return TRUE;
        }
    }
    if (msg == WM_COMMAND) {
        return SendMessageW(GetParent(hwnd), WM_COMMAND, wParam, lParam);
    }
    if (msg == WM_NOTIFY) {
        return SendMessageW(GetParent(hwnd), WM_NOTIFY, wParam, lParam);
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static void RegisterSettingsPageClass(HINSTANCE hInst)
{
    static BOOL registered = FALSE;
    if (!registered) {
        WNDCLASSEXW wc;
        ZeroMemory(&wc, sizeof(wc));
        wc.cbSize        = sizeof(wc);
        wc.lpfnWndProc   = SettingsPageWndProc;
        wc.hInstance     = hInst;
        wc.hCursor       = LoadCursorW(NULL, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
        wc.lpszClassName = L"MemLess_SettingsPage";
        RegisterClassExW(&wc);
        registered = TRUE;
    }
}

static HWND MakeCtrl(HWND parent, HINSTANCE hInst, LPCWSTR cls, LPCWSTR text,
                     DWORD style, DWORD exStyle, int x, int y, int w, int h, int id, HFONT font)
{
    HWND ctrl = CreateWindowExW(exStyle, cls, text, style, x, y, w, h,
                                parent, (HMENU)(INT_PTR)id, hInst, NULL);
    if (ctrl && font) {
        SendMessageW(ctrl, WM_SETFONT, (WPARAM)font, TRUE);
    }
    return ctrl;
}

static void UpdateCategoryVisibility(void)
{
    int i;
    ShowWindow(g_hListCat, g_visible ? SW_SHOW : SW_HIDE);
    ShowWindow(GetDlgItem(g_hParent, IDC_SET_BTN_RESET), g_visible ? SW_SHOW : SW_HIDE);
    ShowWindow(GetDlgItem(g_hParent, IDC_SET_BTN_BACK),  g_visible ? SW_SHOW : SW_HIDE);

    for (i = 0; i < 5; i++) {
        if (g_catPanels[i]) {
            ShowWindow(g_catPanels[i], (g_visible && i == g_activeCat) ? SW_SHOW : SW_HIDE);
        }
    }
    if (g_visible && g_activeCat >= 0 && g_activeCat < 5 && g_catPanels[g_activeCat]) {
        SetWindowPos(g_catPanels[g_activeCat], HWND_TOP, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    }

    RedrawWindow(g_hParent, NULL, NULL,
                 RDW_ERASE | RDW_INVALIDATE | RDW_UPDATENOW | RDW_ALLCHILDREN);
}

void Settings_SyncFromConfig(HWND hwndParent, const AppConfig *cfg)
{
    HWND p0 = g_catPanels[0]; /* Cleaning */
    HWND p1 = g_catPanels[1]; /* Auto-Clean */
    HWND p2 = g_catPanels[2]; /* General */
    HWND p3 = g_catPanels[3]; /* Tray */
    HWND hList;
    int i;

    (void)hwndParent;
    if (!cfg || !p0 || !p1 || !p2 || !p3) return;

    g_syncing = TRUE;

    /* Panel 0: Cleaning */
    hList = GetDlgItem(p0, IDC_SET_LIST_REGIONS);
    for (i = 0; i < (int)(sizeof(kMemRegions)/sizeof(kMemRegions[0])); i++) {
        ListView_SetCheckState(hList, i, (cfg->flushFlags & kMemRegions[i].flag) != 0);
    }
    SetDlgItemTextW(p0, IDC_SET_EDIT_WHITELIST, cfg->whitelist);

    /* Panel 1: Auto-Clean */
    CheckDlgButton(p1, IDC_SET_CHK_AUTOPCT, cfg->autoCleanPercentEnabled ? BST_CHECKED : BST_UNCHECKED);
    SendDlgItemMessageW(p1, IDC_SET_SPIN_AUTOPCT, UDM_SETPOS32, 0, (LPARAM)cfg->autoCleanPercent);

    CheckDlgButton(p1, IDC_SET_CHK_AUTOINT, cfg->autoCleanIntervalEnabled ? BST_CHECKED : BST_UNCHECKED);
    SendDlgItemMessageW(p1, IDC_SET_SPIN_AUTOINT, UDM_SETPOS32, 0, (LPARAM)cfg->autoCleanIntervalMin);

    CheckDlgButton(p1, IDC_SET_CHK_FULLSCREEN, cfg->pauseOnFullscreen ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(p1, IDC_SET_CHK_HOTKEY, cfg->hotkeyEnabled ? BST_CHECKED : BST_UNCHECKED);
    SendDlgItemMessageW(p1, IDC_SET_HOTKEY_CTRL, HKM_SETHOTKEY, (WPARAM)cfg->hotkeyCode, 0);

    /* Panel 2: General */
    CheckDlgButton(p2, IDC_SET_CHK_STARTUP, (IsPortableMode() ? FALSE : cfg->startWithWindows) ? BST_CHECKED : BST_UNCHECKED);
    EnableWindow(GetDlgItem(p2, IDC_SET_CHK_STARTUP), !IsPortableMode());
    CheckDlgButton(p2, IDC_SET_CHK_MINIMIZED,     cfg->startMinimized ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(p2, IDC_SET_CHK_CONFIRM,       cfg->confirmBeforeClean ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(p2, IDC_SET_CHK_TOPMOST,       cfg->alwaysOnTop ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(p2, IDC_SET_CHK_BALLOON,       cfg->showBalloon ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(p2, IDC_SET_CHK_UPDATE,        cfg->checkUpdates ? BST_CHECKED : BST_UNCHECKED);
    SendDlgItemMessageW(p2, IDC_SET_COMBO_LANG, CB_SETCURSEL, I18N_FindLanguage(cfg->language), 0);
    SendDlgItemMessageW(p2, IDC_SET_COMBO_THEME, CB_SETCURSEL, cfg->darkMode ? 1 : 0, 0);

    /* Panel 3: Tray */
    SendDlgItemMessageW(p3, IDC_SET_COMBO_TRAYSTYLE, CB_SETCURSEL,
                        (cfg->trayIconStyle == 1) ? 1 : 0, 0);
    SendDlgItemMessageW(p3, IDC_SET_SPIN_WARN, UDM_SETPOS32, 0, (LPARAM)cfg->trayWarnPercent);
    SendDlgItemMessageW(p3, IDC_SET_SPIN_CRIT, UDM_SETPOS32, 0, (LPARAM)cfg->trayCritPercent);

    g_normalColorPreview = cfg->trayNormalColor;
    g_warnColorPreview = cfg->trayWarnColor;
    g_critColorPreview = cfg->trayCritColor;
    InvalidateRect(GetDlgItem(p3, IDC_SET_BTN_NORMAL_COL), NULL, FALSE);
    InvalidateRect(GetDlgItem(p3, IDC_SET_BTN_WARN_COLOR), NULL, FALSE);
    InvalidateRect(GetDlgItem(p3, IDC_SET_BTN_CRIT_COLOR), NULL, FALSE);

    wcsncpy(g_trayFontName, cfg->trayFontName[0] ? cfg->trayFontName : L"Segoe UI", LF_FACESIZE - 1);
    g_trayFontName[LF_FACESIZE - 1] = L'\0';
    g_trayFontSize = (cfg->trayFontSize >= 6) ? cfg->trayFontSize : 9;
    g_trayFontBold = cfg->trayFontBold;
    {
        WCHAR fbuf[96];
        _snwprintf(fbuf, 96, L"%s, %dpt%s", g_trayFontName, g_trayFontSize, g_trayFontBold ? L" Bold" : L"");
        fbuf[95] = L'\0';
        SetDlgItemTextW(p3, IDC_SET_BTN_TRAYFONT, fbuf);
    }

    SendDlgItemMessageW(p3, IDC_SET_COMBO_LCLICK, CB_SETCURSEL, cfg->trayLeftClick, 0);
    SendDlgItemMessageW(p3, IDC_SET_COMBO_MCLICK, CB_SETCURSEL, cfg->trayMiddleClick, 0);

    g_syncing = FALSE;
}

static void ReadFromUI(AppConfig *cfg)
{
    HWND p0 = g_catPanels[0];
    HWND p1 = g_catPanels[1];
    HWND p2 = g_catPanels[2];
    HWND p3 = g_catPanels[3];
    HWND hList;
    DWORD flags = 0;
    int i, val;

    if (!cfg || !p0 || !p1 || !p2 || !p3) return;

    hList = GetDlgItem(p0, IDC_SET_LIST_REGIONS);
    for (i = 0; i < (int)(sizeof(kMemRegions)/sizeof(kMemRegions[0])); i++) {
        if (ListView_GetCheckState(hList, i)) {
            flags |= kMemRegions[i].flag;
        }
    }
    cfg->flushFlags = flags;
    GetDlgItemTextW(p0, IDC_SET_EDIT_WHITELIST, cfg->whitelist, 512);

    cfg->autoCleanPercentEnabled  = (IsDlgButtonChecked(p1, IDC_SET_CHK_AUTOPCT) == BST_CHECKED);
    cfg->autoCleanIntervalEnabled = (IsDlgButtonChecked(p1, IDC_SET_CHK_AUTOINT) == BST_CHECKED);
    cfg->autoCleanEnabled         = (cfg->autoCleanPercentEnabled || cfg->autoCleanIntervalEnabled);
    cfg->pauseOnFullscreen        = (IsDlgButtonChecked(p1, IDC_SET_CHK_FULLSCREEN) == BST_CHECKED);

    val = (int)SendDlgItemMessageW(p1, IDC_SET_SPIN_AUTOPCT, UDM_GETPOS32, 0, 0);
    if (val < 30) val = 30;
    if (val > 99) val = 99;
    cfg->autoCleanPercent = (DWORD)val;

    val = (int)SendDlgItemMessageW(p1, IDC_SET_SPIN_AUTOINT, UDM_GETPOS32, 0, 0);
    if (val < 1) val = 1;
    if (val > 1440) val = 1440;
    cfg->autoCleanIntervalMin = (DWORD)val;

    cfg->hotkeyEnabled = (IsDlgButtonChecked(p1, IDC_SET_CHK_HOTKEY) == BST_CHECKED);
    cfg->hotkeyCode    = (DWORD)SendDlgItemMessageW(p1, IDC_SET_HOTKEY_CTRL, HKM_GETHOTKEY, 0, 0);

    cfg->startWithWindows      = (IsDlgButtonChecked(p2, IDC_SET_CHK_STARTUP) == BST_CHECKED);
    cfg->startMinimized        = (IsDlgButtonChecked(p2, IDC_SET_CHK_MINIMIZED) == BST_CHECKED);
    cfg->confirmBeforeClean    = (IsDlgButtonChecked(p2, IDC_SET_CHK_CONFIRM) == BST_CHECKED);
    cfg->alwaysOnTop           = (IsDlgButtonChecked(p2, IDC_SET_CHK_TOPMOST) == BST_CHECKED);
    cfg->showBalloon           = (IsDlgButtonChecked(p2, IDC_SET_CHK_BALLOON) == BST_CHECKED);
    cfg->checkUpdates          = (IsDlgButtonChecked(p2, IDC_SET_CHK_UPDATE) == BST_CHECKED);
    val = (int)SendDlgItemMessageW(p2, IDC_SET_COMBO_LANG, CB_GETCURSEL, 0, 0);
    wcsncpy(cfg->language, I18N_GetLanguageName(val), 47);
    cfg->language[47] = L'\0';
    cfg->darkMode = ((int)SendDlgItemMessageW(p2, IDC_SET_COMBO_THEME, CB_GETCURSEL, 0, 0) == 1);

    val = (int)SendDlgItemMessageW(p3, IDC_SET_SPIN_WARN, UDM_GETPOS32, 0, 0);
    if (val < 10) val = 10;
    if (val > 95) val = 95;
    cfg->trayWarnPercent = (DWORD)val;

    val = (int)SendDlgItemMessageW(p3, IDC_SET_SPIN_CRIT, UDM_GETPOS32, 0, 0);
    if (val < 20) val = 20;
    if (val > 99) val = 99;
    if ((DWORD)val <= cfg->trayWarnPercent) {
        val = (int)cfg->trayWarnPercent + 5;
        if (val > 99) val = 99;
    }
    cfg->trayCritPercent = (DWORD)val;

    cfg->trayNormalColor = g_normalColorPreview;
    cfg->trayWarnColor = g_warnColorPreview;
    cfg->trayCritColor = g_critColorPreview;
    wcsncpy(cfg->trayFontName, g_trayFontName, LF_FACESIZE - 1);
    cfg->trayFontName[LF_FACESIZE - 1] = L'\0';
    cfg->trayFontSize = g_trayFontSize;
    cfg->trayFontBold = g_trayFontBold;

    val = (int)SendDlgItemMessageW(p3, IDC_SET_COMBO_TRAYSTYLE, CB_GETCURSEL, 0, 0);
    cfg->trayIconStyle = (val == 1) ? 1 : 0;

    val = (int)SendDlgItemMessageW(p3, IDC_SET_COMBO_LCLICK, CB_GETCURSEL, 0, 0);
    cfg->trayLeftClick = (val >= 0 && val <= 6) ? val : TRAY_ACT_OPEN;

    val = (int)SendDlgItemMessageW(p3, IDC_SET_COMBO_MCLICK, CB_GETCURSEL, 0, 0);
    cfg->trayMiddleClick = (val >= 0 && val <= 6) ? val : TRAY_ACT_FLUSH;
}

static void PopulateClickCombo(HWND hCombo, BOOL includeMenu)
{
    int sel = (int)SendMessageW(hCombo, CB_GETCURSEL, 0, 0);
    if (sel < 0) sel = 0;
    SendMessageW(hCombo, CB_RESETCONTENT, 0, 0);
    if (includeMenu) {
        SendMessageW(hCombo, CB_ADDSTRING, 0, (LPARAM)L"Context menu");
    }
    SendMessageW(hCombo, CB_ADDSTRING, 0, (LPARAM)I18N_Get(STR_CLICK_OPEN));
    SendMessageW(hCombo, CB_ADDSTRING, 0, (LPARAM)I18N_Get(STR_CLICK_FLUSH));
    SendMessageW(hCombo, CB_ADDSTRING, 0, (LPARAM)I18N_Get(STR_CLICK_NONE));
    SendMessageW(hCombo, CB_SETCURSEL, sel, 0);
}

void Settings_CreateControls(HWND hwndParent, HINSTANCE hInst, HFONT hFont, const AppConfig *cfg)
{
    HWND hList, hEdit, hSpin, hCombo;
    LVCOLUMNW lvc;
    static const WCHAR *kCats[] = {
        L"Cleaning", L"Auto-Clean", L"General", L"Tray", L"About"
    };
    int i;

    g_hParent = hwndParent;
    g_syncing = TRUE;
    RegisterSettingsPageClass(hInst);

    /* Compact 440x340 Settings layout */
    g_hListCat = MakeCtrl(hwndParent, hInst, L"LISTBOX", L"",
        WS_CHILD | WS_TABSTOP | WS_BORDER | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT, 0,
        10, 10, 110, 284, IDC_SET_LIST_CAT, hFont);
    for (i = 0; i < 5; i++) {
        SendMessageW(g_hListCat, LB_ADDSTRING, 0, (LPARAM)kCats[i]);
    }
    SendMessageW(g_hListCat, LB_SETCURSEL, 0, 0);
    g_activeCat = 0;

    MakeCtrl(hwndParent, hInst, L"BUTTON", L"Reset",
        WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON, 0,
        128, 302, 82, 28, IDC_SET_BTN_RESET, hFont);
    MakeCtrl(hwndParent, hInst, L"BUTTON", L"Back",
        WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON, 0,
        348, 302, 82, 28, IDC_SET_BTN_BACK, hFont);

    for (i = 0; i < 5; i++) {
        g_catPanels[i] = CreateWindowExW(
            WS_EX_CONTROLPARENT, L"MemLess_SettingsPage", L"",
            WS_CHILD | WS_CLIPSIBLINGS,
            128, 10, 302, 284, hwndParent, NULL, hInst, NULL
        );
    }

    /* --- Panel 0: Cleaning --- */
    MakeCtrl(g_catPanels[0], hInst, L"BUTTON", L"Regions",
        WS_CHILD | WS_VISIBLE | BS_GROUPBOX, 0, 0, 0, 302, 212, IDC_SET_GRP_REGIONS, hFont);

    hList = MakeCtrl(g_catPanels[0], hInst, WC_LISTVIEWW, L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_BORDER | LVS_REPORT | LVS_NOCOLUMNHEADER | LVS_SINGLESEL,
        0, 10, 18, 282, 184, IDC_SET_LIST_REGIONS, hFont);
    ListView_SetExtendedListViewStyle(hList, LVS_EX_CHECKBOXES | LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);

    ZeroMemory(&lvc, sizeof(lvc));
    lvc.mask = LVCF_WIDTH;
    lvc.cx   = 256;
    ListView_InsertColumn(hList, 0, &lvc);

    for (i = 0; i < (int)(sizeof(kMemRegions)/sizeof(kMemRegions[0])); i++) {
        LVITEMW lvi;
        ZeroMemory(&lvi, sizeof(lvi));
        lvi.mask    = LVIF_TEXT;
        lvi.iItem   = i;
        lvi.pszText = (LPWSTR)kMemRegions[i].label;
        ListView_InsertItem(hList, &lvi);
    }

    MakeCtrl(g_catPanels[0], hInst, L"BUTTON", L"Exclude processes",
        WS_CHILD | WS_VISIBLE | BS_GROUPBOX, 0, 0, 218, 302, 66, IDC_SET_LBL_WHITELIST, hFont);
    MakeCtrl(g_catPanels[0], hInst, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, WS_EX_CLIENTEDGE,
        10, 238, 282, 21, IDC_SET_EDIT_WHITELIST, hFont);
    MakeCtrl(g_catPanels[0], hInst, L"STATIC", L"Example: obs64.exe; game.exe",
        WS_CHILD | WS_VISIBLE, 0, 10, 263, 282, 16, IDC_SET_LBL_WHITELIST_EX, hFont);

    /* --- Panel 1: Auto-Clean --- */
    MakeCtrl(g_catPanels[1], hInst, L"BUTTON", L"Auto-Clean",
        WS_CHILD | WS_VISIBLE | BS_GROUPBOX, 0, 0, 0, 302, 120, IDC_SET_GRP_MEMMGMT, hFont);
    MakeCtrl(g_catPanels[1], hInst, L"BUTTON", L"Clean above (%)",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 0, 12, 24, 180, 20, IDC_SET_CHK_AUTOPCT, hFont);
    hEdit = MakeCtrl(g_catPanels[1], hInst, L"EDIT", L"90",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_NUMBER | ES_RIGHT, WS_EX_CLIENTEDGE,
        226, 23, 46, 21, IDC_SET_EDIT_AUTOPCT, hFont);
    hSpin = MakeCtrl(g_catPanels[1], hInst, UPDOWN_CLASSW, NULL,
        WS_CHILD | WS_VISIBLE | UDS_SETBUDDYINT | UDS_ARROWKEYS | UDS_NOTHOUSANDS,
        0, 272, 23, 18, 21, IDC_SET_SPIN_AUTOPCT, hFont);
    SendMessageW(hSpin, UDM_SETBUDDY, (WPARAM)hEdit, 0);
    SendMessageW(hSpin, UDM_SETRANGE32, 30, 99);

    MakeCtrl(g_catPanels[1], hInst, L"BUTTON", L"Clean every (min)",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 0, 12, 52, 180, 20, IDC_SET_CHK_AUTOINT, hFont);
    hEdit = MakeCtrl(g_catPanels[1], hInst, L"EDIT", L"30",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_NUMBER | ES_RIGHT, WS_EX_CLIENTEDGE,
        226, 51, 46, 21, IDC_SET_EDIT_AUTOINT, hFont);
    hSpin = MakeCtrl(g_catPanels[1], hInst, UPDOWN_CLASSW, NULL,
        WS_CHILD | WS_VISIBLE | UDS_SETBUDDYINT | UDS_ARROWKEYS | UDS_NOTHOUSANDS,
        0, 272, 51, 18, 21, IDC_SET_SPIN_AUTOINT, hFont);
    SendMessageW(hSpin, UDM_SETBUDDY, (WPARAM)hEdit, 0);
    SendMessageW(hSpin, UDM_SETRANGE32, 1, 1440);

    MakeCtrl(g_catPanels[1], hInst, L"BUTTON", L"Pause in fullscreen",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 0, 12, 82, 260, 22, IDC_SET_CHK_FULLSCREEN, hFont);

    MakeCtrl(g_catPanels[1], hInst, L"BUTTON", L"Hotkey",
        WS_CHILD | WS_VISIBLE | BS_GROUPBOX, 0, 0, 128, 302, 62, IDC_SET_GRP_HOTKEY, hFont);
    MakeCtrl(g_catPanels[1], hInst, L"BUTTON", L"Flush:",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 0, 12, 154, 70, 20, IDC_SET_CHK_HOTKEY, hFont);
    MakeCtrl(g_catPanels[1], hInst, HOTKEY_CLASSW, L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP, 0, 120, 153, 170, 21, IDC_SET_HOTKEY_CTRL, hFont);

    /* --- Panel 2: General --- */
    MakeCtrl(g_catPanels[2], hInst, L"BUTTON", L"General",
        WS_CHILD | WS_VISIBLE | BS_GROUPBOX, 0, 0, 0, 302, 284, IDC_SET_GRP_GEN, hFont);
    MakeCtrl(g_catPanels[2], hInst, L"BUTTON", L"Start with Windows",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 0, 14, 24, 270, 22, IDC_SET_CHK_STARTUP, hFont);
    MakeCtrl(g_catPanels[2], hInst, L"BUTTON", L"Start minimized",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 0, 14, 52, 270, 22, IDC_SET_CHK_MINIMIZED, hFont);
    MakeCtrl(g_catPanels[2], hInst, L"BUTTON", L"Confirm before flush",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 0, 14, 80, 270, 22, IDC_SET_CHK_CONFIRM, hFont);
    MakeCtrl(g_catPanels[2], hInst, L"BUTTON", L"Always on top",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 0, 14, 108, 270, 22, IDC_SET_CHK_TOPMOST, hFont);
    MakeCtrl(g_catPanels[2], hInst, L"BUTTON", L"Tray notifications",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 0, 14, 136, 270, 22, IDC_SET_CHK_BALLOON, hFont);
    MakeCtrl(g_catPanels[2], hInst, L"BUTTON", L"Check for updates automatically",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 0, 14, 164, 270, 22, IDC_SET_CHK_UPDATE, hFont);
    MakeCtrl(g_catPanels[2], hInst, L"STATIC", L"Language:",
        WS_CHILD | WS_VISIBLE, 0, 14, 200, 96, 20, IDC_SET_LBL_LANG, hFont);
    hCombo = MakeCtrl(g_catPanels[2], hInst, L"COMBOBOX", L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL, 0,
        118, 197, 170, 180, IDC_SET_COMBO_LANG, hFont);
    for (i = 0; i < I18N_LANG_COUNT; i++) {
        SendMessageW(hCombo, CB_ADDSTRING, 0, (LPARAM)I18N_GetLanguageName(i));
    }
    MakeCtrl(g_catPanels[2], hInst, L"STATIC", L"Theme:",
        WS_CHILD | WS_VISIBLE, 0, 14, 232, 96, 20, IDC_SET_LBL_THEME, hFont);
    hCombo = MakeCtrl(g_catPanels[2], hInst, L"COMBOBOX", L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST, 0,
        118, 229, 170, 90, IDC_SET_COMBO_THEME, hFont);
    SendMessageW(hCombo, CB_ADDSTRING, 0, (LPARAM)L"Light");
    SendMessageW(hCombo, CB_ADDSTRING, 0, (LPARAM)L"Dark");
    SendMessageW(hCombo, CB_SETCURSEL, 0, 0);

    /* --- Panel 3: Tray --- */
    MakeCtrl(g_catPanels[3], hInst, L"BUTTON", L"Icon & Colors",
        WS_CHILD | WS_VISIBLE | BS_GROUPBOX, 0, 0, 0, 302, 162, IDC_SET_GRP_TRAY, hFont);

    MakeCtrl(g_catPanels[3], hInst, L"STATIC", L"Icon style:",
        WS_CHILD | WS_VISIBLE, 0, 12, 22, 100, 20, IDC_SET_LBL_TRAYSTYLE, hFont);
    hCombo = MakeCtrl(g_catPanels[3], hInst, L"COMBOBOX", L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST, 0,
        130, 19, 160, 90, IDC_SET_COMBO_TRAYSTYLE, hFont);
    SendMessageW(hCombo, CB_ADDSTRING, 0, (LPARAM)L"Solid box");
    SendMessageW(hCombo, CB_ADDSTRING, 0, (LPARAM)L"Transparent text");

    MakeCtrl(g_catPanels[3], hInst, L"STATIC", L"Text font:",
        WS_CHILD | WS_VISIBLE, 0, 12, 50, 100, 20, IDC_SET_LBL_TRAYFONT, hFont);
    MakeCtrl(g_catPanels[3], hInst, L"BUTTON", L"Segoe UI, 9pt Bold",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0,
        130, 47, 160, 23, IDC_SET_BTN_TRAYFONT, hFont);

    MakeCtrl(g_catPanels[3], hInst, L"STATIC", L"Normal color:",
        WS_CHILD | WS_VISIBLE, 0, 12, 79, 120, 20, IDC_SET_LBL_NORMAL_COL, hFont);
    MakeCtrl(g_catPanels[3], hInst, L"BUTTON", L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, 0,
        262, 76, 28, 21, IDC_SET_BTN_NORMAL_COL, hFont);

    MakeCtrl(g_catPanels[3], hInst, L"STATIC", L"Warning (%):",
        WS_CHILD | WS_VISIBLE, 0, 12, 107, 100, 20, IDC_SET_LBL_WARN, hFont);
    hEdit = MakeCtrl(g_catPanels[3], hInst, L"EDIT", L"65",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_NUMBER | ES_RIGHT, WS_EX_CLIENTEDGE,
        190, 104, 44, 21, IDC_SET_EDIT_WARN, hFont);
    hSpin = MakeCtrl(g_catPanels[3], hInst, UPDOWN_CLASSW, NULL,
        WS_CHILD | WS_VISIBLE | UDS_SETBUDDYINT | UDS_ARROWKEYS | UDS_NOTHOUSANDS,
        0, 234, 104, 18, 21, IDC_SET_SPIN_WARN, hFont);
    SendMessageW(hSpin, UDM_SETBUDDY, (WPARAM)hEdit, 0);
    SendMessageW(hSpin, UDM_SETRANGE32, 10, 95);
    MakeCtrl(g_catPanels[3], hInst, L"BUTTON", L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, 0,
        262, 104, 28, 21, IDC_SET_BTN_WARN_COLOR, hFont);

    MakeCtrl(g_catPanels[3], hInst, L"STATIC", L"Critical (%):",
        WS_CHILD | WS_VISIBLE, 0, 12, 135, 100, 20, IDC_SET_LBL_CRIT, hFont);
    hEdit = MakeCtrl(g_catPanels[3], hInst, L"EDIT", L"85",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_NUMBER | ES_RIGHT, WS_EX_CLIENTEDGE,
        190, 132, 44, 21, IDC_SET_EDIT_CRIT, hFont);
    hSpin = MakeCtrl(g_catPanels[3], hInst, UPDOWN_CLASSW, NULL,
        WS_CHILD | WS_VISIBLE | UDS_SETBUDDYINT | UDS_ARROWKEYS | UDS_NOTHOUSANDS,
        0, 234, 132, 18, 21, IDC_SET_SPIN_CRIT, hFont);
    SendMessageW(hSpin, UDM_SETBUDDY, (WPARAM)hEdit, 0);
    SendMessageW(hSpin, UDM_SETRANGE32, 20, 99);
    MakeCtrl(g_catPanels[3], hInst, L"BUTTON", L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, 0,
        262, 132, 28, 21, IDC_SET_BTN_CRIT_COLOR, hFont);

    MakeCtrl(g_catPanels[3], hInst, L"BUTTON", L"Mouse Clicks",
        WS_CHILD | WS_VISIBLE | BS_GROUPBOX, 0, 0, 168, 302, 92, IDC_SET_GRP_CLICKS, hFont);

    MakeCtrl(g_catPanels[3], hInst, L"STATIC", L"Left click:",
        WS_CHILD | WS_VISIBLE, 0, 12, 193, 100, 20, IDC_SET_LBL_LCLICK, hFont);
    hCombo = MakeCtrl(g_catPanels[3], hInst, L"COMBOBOX", L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST, 0,
        130, 190, 160, 140, IDC_SET_COMBO_LCLICK, hFont);
    PopulateClickCombo(hCombo, FALSE);

    MakeCtrl(g_catPanels[3], hInst, L"STATIC", L"Middle click:",
        WS_CHILD | WS_VISIBLE, 0, 12, 223, 100, 20, IDC_SET_LBL_MCLICK, hFont);
    hCombo = MakeCtrl(g_catPanels[3], hInst, L"COMBOBOX", L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST, 0,
        130, 220, 160, 140, IDC_SET_COMBO_MCLICK, hFont);
    PopulateClickCombo(hCombo, FALSE);

    /* --- Panel 4: About --- */
    MakeCtrl(g_catPanels[4], hInst, L"BUTTON", L"Config & Info",
        WS_CHILD | WS_VISIBLE | BS_GROUPBOX, 0, 0, 0, 302, 284, IDC_SET_GRP_ADV, hFont);
    MakeCtrl(g_catPanels[4], hInst, L"STATIC",
        L"* Requires Administrator privileges.\n\n"
        L"Flush auto-elevates via UAC when needed.",
        WS_CHILD | WS_VISIBLE, 0, 14, 26, 274, 64, IDC_SET_LBL_ADV_INFO, hFont);
    MakeCtrl(g_catPanels[4], hInst, L"BUTTON", L"Open MemLess.ini",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, 14, 100, 130, 26, IDC_SET_BTN_OPEN_INI, hFont);
    MakeCtrl(g_catPanels[4], hInst, L"BUTTON", L"Check for updates",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0, 152, 100, 136, 26, IDC_SET_BTN_CHECK_UPDATE, hFont);

    Settings_SyncFromConfig(hwndParent, cfg);
}

void Settings_Show(BOOL visible)
{
    g_visible = visible;
    UpdateCategoryVisibility();
}

static void ApplyRealtime(HWND hwndParent, AppConfig *cfg)
{
    if (g_syncing || !cfg) return;
    ReadFromUI(cfg);
    SaveAppConfig(cfg);
    PostMessageW(hwndParent, WM_APP_SETTINGS_CHANGED, 0, 0);
}

static BOOL PickColor(HWND hwndOwner, COLORREF *inOutColor)
{
    CHOOSECOLORW cc;
    ZeroMemory(&cc, sizeof(cc));
    cc.lStructSize  = sizeof(cc);
    cc.hwndOwner    = hwndOwner;
    cc.rgbResult    = *inOutColor;
    cc.lpCustColors = g_customColors;
    cc.Flags        = CC_FULLOPEN | CC_RGBINIT;
    if (ChooseColorW(&cc)) {
        *inOutColor = cc.rgbResult;
        return TRUE;
    }
    return FALSE;
}

BOOL Settings_HandleNotify(HWND hwndParent, LPNMHDR nm, AppConfig *cfg)
{
    if (g_syncing || !nm || !cfg) return FALSE;
    if (nm->idFrom == IDC_SET_LIST_REGIONS && nm->code == LVN_ITEMCHANGED) {
        LPNMLISTVIEW pnmv = (LPNMLISTVIEW)nm;
        if ((pnmv->uChanged & LVIF_STATE) &&
            ((pnmv->uOldState ^ pnmv->uNewState) & LVIS_STATEIMAGEMASK)) {
            ApplyRealtime(hwndParent, cfg);
        }
        return TRUE;
    }
    return FALSE;
}

BOOL Settings_HandleCommand(HWND hwndParent, WPARAM wParam, AppConfig *cfg)
{
    WORD id = LOWORD(wParam);
    WORD code = HIWORD(wParam);

    if (id == IDC_SET_LIST_CAT && code == LBN_SELCHANGE) {
        int sel = (int)SendMessageW(g_hListCat, LB_GETCURSEL, 0, 0);
        if (sel >= 0 && sel < 5) {
            g_activeCat = sel;
            UpdateCategoryVisibility();
        }
        return TRUE;
    }

    if (id == IDC_SET_BTN_RESET) {
        if (MessageBoxW(hwndParent, I18N_Get(STR_MSG_CONFIRM_RESET), L"MemLess",
                        MB_YESNO | MB_ICONQUESTION) == IDYES) {
            ResetAppConfigDefaults(cfg);
            Settings_SyncFromConfig(hwndParent, cfg);
            SetStartWithWindows(cfg->startWithWindows);
            SaveAppConfig(cfg);
            PostMessageW(hwndParent, WM_APP_SETTINGS_CHANGED, 0, 0);
        }
        return TRUE;
    }

    if (id == IDC_SET_BTN_BACK) {
        PostMessageW(hwndParent, WM_APP_BACK_OVERVIEW, 0, 0);
        return TRUE;
    }

    if (id == IDC_SET_BTN_CHECK_UPDATE) {
        Updater_CheckNow(hwndParent);
        return TRUE;
    }

    if (id == IDC_SET_BTN_OPEN_INI) {
        WCHAR ini[MAX_PATH], *slash;
        SaveAppConfig(cfg);
        GetModuleFileNameW(NULL, ini, MAX_PATH);
        slash = wcsrchr(ini, L'\\');
        if (slash) {
            *(slash + 1) = L'\0';
            wcsncat(ini, L"MemLess.ini", MAX_PATH - wcslen(ini) - 1);
        }
        ShellExecuteW(hwndParent, L"open", ini, NULL, NULL, SW_SHOWNORMAL);
        return TRUE;
    }

    if (id == IDC_SET_BTN_NORMAL_COL) {
        if (PickColor(hwndParent, &g_normalColorPreview)) {
            InvalidateRect(GetDlgItem(g_catPanels[3], IDC_SET_BTN_NORMAL_COL), NULL, FALSE);
            ApplyRealtime(hwndParent, cfg);
        }
        return TRUE;
    }

    if (id == IDC_SET_BTN_TRAYFONT) {
        LOGFONTW lf;
        CHOOSEFONTW cf;
        HDC hdc = GetDC(hwndParent);
        int dpiY = GetDeviceCaps(hdc, LOGPIXELSY);
        ReleaseDC(hwndParent, hdc);

        ZeroMemory(&lf, sizeof(lf));
        lf.lfHeight = -MulDiv(g_trayFontSize, dpiY, 72);
        lf.lfWeight = g_trayFontBold ? FW_BOLD : FW_NORMAL;
        lf.lfCharSet = DEFAULT_CHARSET;
        wcsncpy(lf.lfFaceName, g_trayFontName, LF_FACESIZE - 1);

        ZeroMemory(&cf, sizeof(cf));
        cf.lStructSize = sizeof(cf);
        cf.hwndOwner   = hwndParent;
        cf.lpLogFont   = &lf;
        cf.Flags       = CF_SCREENFONTS | CF_INITTOLOGFONTSTRUCT | CF_NOSCRIPTSEL | CF_LIMITSIZE;
        cf.nSizeMin    = 6;
        cf.nSizeMax    = 16;

        if (ChooseFontW(&cf)) {
            WCHAR fbuf[96];
            wcsncpy(g_trayFontName, lf.lfFaceName, LF_FACESIZE - 1);
            g_trayFontName[LF_FACESIZE - 1] = L'\0';
            g_trayFontSize = (cf.iPointSize + 5) / 10;
            if (g_trayFontSize < 6) g_trayFontSize = 6;
            if (g_trayFontSize > 16) g_trayFontSize = 16;
            g_trayFontBold = (lf.lfWeight >= FW_SEMIBOLD);

            _snwprintf(fbuf, 96, L"%s, %dpt%s", g_trayFontName, g_trayFontSize, g_trayFontBold ? L" Bold" : L"");
            fbuf[95] = L'\0';
            SetDlgItemTextW(g_catPanels[3], IDC_SET_BTN_TRAYFONT, fbuf);
            ApplyRealtime(hwndParent, cfg);
        }
        return TRUE;
    }

    if (id == IDC_SET_BTN_WARN_COLOR) {
        if (PickColor(hwndParent, &g_warnColorPreview)) {
            InvalidateRect(GetDlgItem(g_catPanels[3], IDC_SET_BTN_WARN_COLOR), NULL, FALSE);
            ApplyRealtime(hwndParent, cfg);
        }
        return TRUE;
    }

    if (id == IDC_SET_BTN_CRIT_COLOR) {
        if (PickColor(hwndParent, &g_critColorPreview)) {
            InvalidateRect(GetDlgItem(g_catPanels[3], IDC_SET_BTN_CRIT_COLOR), NULL, FALSE);
            ApplyRealtime(hwndParent, cfg);
        }
        return TRUE;
    }

    if (g_syncing) return FALSE;

    if (id == IDC_SET_CHK_STARTUP) {
        ApplyRealtime(hwndParent, cfg);
        SetStartWithWindows(cfg->startWithWindows);
        return TRUE;
    }

    if ((id == IDC_SET_CHK_AUTOPCT || id == IDC_SET_CHK_AUTOINT ||
         id == IDC_SET_CHK_FULLSCREEN || id == IDC_SET_CHK_HOTKEY ||
         id == IDC_SET_CHK_MINIMIZED || id == IDC_SET_CHK_CONFIRM ||
         id == IDC_SET_CHK_TOPMOST || id == IDC_SET_CHK_BALLOON ||
         id == IDC_SET_CHK_UPDATE) && code == BN_CLICKED) {
        ApplyRealtime(hwndParent, cfg);
        return TRUE;
    }

    if ((id == IDC_SET_COMBO_TRAYSTYLE || id == IDC_SET_COMBO_LCLICK ||
         id == IDC_SET_COMBO_MCLICK || id == IDC_SET_COMBO_LANG ||
         id == IDC_SET_COMBO_THEME) && code == CBN_SELCHANGE) {
        ApplyRealtime(hwndParent, cfg);
        return TRUE;
    }

    if (id == IDC_SET_EDIT_WHITELIST && code == EN_CHANGE) {
        GetDlgItemTextW(g_catPanels[0], IDC_SET_EDIT_WHITELIST, cfg->whitelist, 512);
        SaveAppConfig(cfg);
        return TRUE;
    }

    if ((id == IDC_SET_EDIT_AUTOPCT || id == IDC_SET_EDIT_AUTOINT ||
         id == IDC_SET_EDIT_WARN || id == IDC_SET_EDIT_CRIT ||
         id == IDC_SET_HOTKEY_CTRL) && code == EN_CHANGE) {
        ApplyRealtime(hwndParent, cfg);
        return TRUE;
    }

    return FALSE;
}

void Settings_ApplyLanguage(HWND hwndParent)
{
    int savedCat = g_activeCat;
    int i;
    static const I18nKey kCatKeys[5] = {
        STR_CAT_CLEANING, STR_CAT_AUTOCLEAN, STR_CAT_GENERAL,
        STR_CAT_TRAY, STR_CAT_ABOUT
    };

    if (g_hListCat) {
        SendMessageW(g_hListCat, LB_RESETCONTENT, 0, 0);
        for (i = 0; i < 5; i++) {
            SendMessageW(g_hListCat, LB_ADDSTRING, 0, (LPARAM)I18N_Get(kCatKeys[i]));
        }
        SendMessageW(g_hListCat, LB_SETCURSEL, savedCat, 0);
    }

    SetDlgItemTextW(hwndParent, IDC_SET_BTN_RESET, I18N_Get(STR_BTN_RESET));
    SetDlgItemTextW(hwndParent, IDC_SET_BTN_BACK,  I18N_Get(STR_BTN_BACK));

    if (g_catPanels[0]) {
        SetDlgItemTextW(g_catPanels[0], IDC_SET_GRP_REGIONS,      I18N_Get(STR_GRP_REGIONS));
        SetDlgItemTextW(g_catPanels[0], IDC_SET_LBL_WHITELIST,    I18N_Get(STR_GRP_EXCLUDE));
        SetDlgItemTextW(g_catPanels[0], IDC_SET_LBL_WHITELIST_EX, I18N_Get(STR_LBL_EXCLUDE_EX));
    }
    if (g_catPanels[1]) {
        SetDlgItemTextW(g_catPanels[1], IDC_SET_GRP_MEMMGMT,    I18N_Get(STR_GRP_AUTOCLEAN));
        SetDlgItemTextW(g_catPanels[1], IDC_SET_CHK_AUTOPCT,    I18N_Get(STR_CHK_CLEAN_ABOVE));
        SetDlgItemTextW(g_catPanels[1], IDC_SET_CHK_AUTOINT,    I18N_Get(STR_CHK_CLEAN_EVERY));
        SetDlgItemTextW(g_catPanels[1], IDC_SET_CHK_FULLSCREEN, I18N_Get(STR_CHK_PAUSE_FS));
        SetDlgItemTextW(g_catPanels[1], IDC_SET_GRP_HOTKEY,     I18N_Get(STR_GRP_HOTKEY));
        SetDlgItemTextW(g_catPanels[1], IDC_SET_CHK_HOTKEY,     I18N_Get(STR_CHK_HOTKEY));
    }
    if (g_catPanels[2]) {
        SetDlgItemTextW(g_catPanels[2], IDC_SET_GRP_GEN,           I18N_Get(STR_GRP_GENERAL));
        SetDlgItemTextW(g_catPanels[2], IDC_SET_CHK_STARTUP,       I18N_Get(STR_CHK_STARTUP));
        SetDlgItemTextW(g_catPanels[2], IDC_SET_CHK_MINIMIZED,     I18N_Get(STR_CHK_MINIMIZED));
        SetDlgItemTextW(g_catPanels[2], IDC_SET_CHK_CONFIRM,       I18N_Get(STR_CHK_CONFIRM));
        SetDlgItemTextW(g_catPanels[2], IDC_SET_CHK_TOPMOST,       I18N_Get(STR_CHK_TOPMOST));
        SetDlgItemTextW(g_catPanels[2], IDC_SET_CHK_BALLOON,       I18N_Get(STR_CHK_BALLOON));
        SetDlgItemTextW(g_catPanels[2], IDC_SET_CHK_UPDATE,        I18N_Get(STR_CHK_CHECK_UPDATE));
        SetDlgItemTextW(g_catPanels[2], IDC_SET_LBL_LANG,          I18N_Get(STR_LBL_LANGUAGE));
        SetDlgItemTextW(g_catPanels[2], IDC_SET_LBL_THEME,         I18N_Get(STR_LBL_THEME));
        {
            HWND hTheme = GetDlgItem(g_catPanels[2], IDC_SET_COMBO_THEME);
            int selTheme = (int)SendMessageW(hTheme, CB_GETCURSEL, 0, 0);
            if (selTheme < 0) selTheme = 0;
            SendMessageW(hTheme, CB_RESETCONTENT, 0, 0);
            SendMessageW(hTheme, CB_ADDSTRING, 0, (LPARAM)I18N_Get(STR_THEME_LIGHT));
            SendMessageW(hTheme, CB_ADDSTRING, 0, (LPARAM)I18N_Get(STR_THEME_DARK));
            SendMessageW(hTheme, CB_SETCURSEL, selTheme, 0);
        }
    }
    if (g_catPanels[3]) {
        HWND hStyle = GetDlgItem(g_catPanels[3], IDC_SET_COMBO_TRAYSTYLE);
        int selStyle = (int)SendMessageW(hStyle, CB_GETCURSEL, 0, 0);
        if (selStyle < 0) selStyle = 0;

        SetDlgItemTextW(g_catPanels[3], IDC_SET_GRP_TRAY,       I18N_Get(STR_GRP_ICON_COLORS));
        SetDlgItemTextW(g_catPanels[3], IDC_SET_LBL_TRAYSTYLE,  I18N_Get(STR_LBL_ICON_STYLE));
        SendMessageW(hStyle, CB_RESETCONTENT, 0, 0);
        SendMessageW(hStyle, CB_ADDSTRING, 0, (LPARAM)I18N_Get(STR_STYLE_SOLID));
        SendMessageW(hStyle, CB_ADDSTRING, 0, (LPARAM)I18N_Get(STR_STYLE_TRANSPARENT));
        SendMessageW(hStyle, CB_SETCURSEL, selStyle, 0);

        SetDlgItemTextW(g_catPanels[3], IDC_SET_LBL_TRAYFONT,   I18N_Get(STR_LBL_TEXT_FONT));
        SetDlgItemTextW(g_catPanels[3], IDC_SET_LBL_NORMAL_COL, I18N_Get(STR_LBL_NORMAL_COL));
        SetDlgItemTextW(g_catPanels[3], IDC_SET_LBL_WARN,       I18N_Get(STR_LBL_WARN_PCT));
        SetDlgItemTextW(g_catPanels[3], IDC_SET_LBL_CRIT,       I18N_Get(STR_LBL_CRIT_PCT));
        SetDlgItemTextW(g_catPanels[3], IDC_SET_GRP_CLICKS,     I18N_Get(STR_GRP_CLICKS));
        SetDlgItemTextW(g_catPanels[3], IDC_SET_LBL_LCLICK,     I18N_Get(STR_LBL_LCLICK));
        SetDlgItemTextW(g_catPanels[3], IDC_SET_LBL_MCLICK,     I18N_Get(STR_LBL_MCLICK));
        PopulateClickCombo(GetDlgItem(g_catPanels[3], IDC_SET_COMBO_LCLICK), FALSE);
        PopulateClickCombo(GetDlgItem(g_catPanels[3], IDC_SET_COMBO_MCLICK), FALSE);
    }
    if (g_catPanels[4]) {
        SetDlgItemTextW(g_catPanels[4], IDC_SET_GRP_ADV,          I18N_Get(STR_GRP_CONFIG_INFO));
        SetDlgItemTextW(g_catPanels[4], IDC_SET_LBL_ADV_INFO,     I18N_Get(STR_LBL_ADMIN_NOTE));
        SetDlgItemTextW(g_catPanels[4], IDC_SET_BTN_OPEN_INI,     I18N_Get(STR_BTN_OPEN_INI));
        SetDlgItemTextW(g_catPanels[4], IDC_SET_BTN_CHECK_UPDATE, I18N_Get(STR_BTN_CHECK_UPDATE));
    }
}

typedef HRESULT (WINAPI *PFN_SetWindowTheme_S)(HWND, LPCWSTR, LPCWSTR);

static BOOL CALLBACK ThemeChildEnumProc(HWND hwnd, LPARAM lParam)
{
    PFN_SetWindowTheme_S pfn = (PFN_SetWindowTheme_S)lParam;
    WCHAR cls[32] = {0};
    GetClassNameW(hwnd, cls, 32);
    if (_wcsicmp(cls, L"Button") == 0)
    {
        LONG style = GetWindowLongW(hwnd, GWL_STYLE) & BS_TYPEMASK;
        if (style == BS_GROUPBOX || style == BS_AUTOCHECKBOX || style == BS_CHECKBOX)
            pfn(hwnd, g_darkMode ? L"" : NULL, g_darkMode ? L"" : NULL);
        else if (style != BS_OWNERDRAW)
            pfn(hwnd, g_darkMode ? L"DarkMode_Explorer" : L"Explorer", NULL);
    }
    else if (_wcsicmp(cls, L"ComboBox") == 0 || _wcsicmp(cls, L"msctls_updown32") == 0)
    {
        pfn(hwnd, g_darkMode ? L"DarkMode_CFD" : L"Explorer", NULL);
    }
    else if (_wcsicmp(cls, L"Edit") == 0 ||
             _wcsicmp(cls, L"SysListView32") == 0 || _wcsicmp(cls, L"ListBox") == 0)
    {
        pfn(hwnd, g_darkMode ? L"DarkMode_Explorer" : L"Explorer", NULL);
    }
    return TRUE;
}

void Settings_ApplyTheme(BOOL dark)
{
    HMODULE hUx;
    PFN_SetWindowTheme_S pfnTheme = NULL;
    HWND hListReg;
    COLORREF bgSurf = dark ? RGB(40, 43, 48) : GetSysColor(COLOR_WINDOW);
    COLORREF txtCol = dark ? RGB(224, 227, 231) : GetSysColor(COLOR_WINDOWTEXT);
    int i;

    g_darkMode = dark;
    if (!g_hDarkBgBrush)   g_hDarkBgBrush   = CreateSolidBrush(RGB(32, 34, 37));
    if (!g_hDarkSurfBrush) g_hDarkSurfBrush = CreateSolidBrush(RGB(40, 43, 48));

    hUx = LoadLibraryW(L"uxtheme.dll");
    if (hUx)
        pfnTheme = (PFN_SetWindowTheme_S)GetProcAddress(hUx, "SetWindowTheme");

    if (pfnTheme)
    {
        if (g_hListCat) pfnTheme(g_hListCat, dark ? L"DarkMode_Explorer" : L"Explorer", NULL);
        if (g_hParent)
        {
            HWND hReset = GetDlgItem(g_hParent, IDC_SET_BTN_RESET);
            HWND hBack  = GetDlgItem(g_hParent, IDC_SET_BTN_BACK);
            if (hReset) pfnTheme(hReset, dark ? L"DarkMode_Explorer" : L"Explorer", NULL);
            if (hBack)  pfnTheme(hBack,  dark ? L"DarkMode_Explorer" : L"Explorer", NULL);
        }
        for (i = 0; i < 5; i++)
        {
            if (g_catPanels[i])
                EnumChildWindows(g_catPanels[i], ThemeChildEnumProc, (LPARAM)pfnTheme);
        }
    }

    if (hUx) FreeLibrary(hUx);

    if (g_catPanels[0])
    {
        hListReg = GetDlgItem(g_catPanels[0], IDC_SET_LIST_REGIONS);
        if (hListReg)
        {
            ListView_SetBkColor(hListReg, bgSurf);
            ListView_SetTextBkColor(hListReg, bgSurf);
            ListView_SetTextColor(hListReg, txtCol);
            InvalidateRect(hListReg, NULL, TRUE);
        }
    }
}
