#include "theme.h"
#include <uxtheme.h>

static BOOL g_darkMode = FALSE;
static HBRUSH g_hDarkBgBrush = NULL;
static HBRUSH g_hDarkCtrlBrush = NULL;

typedef HRESULT (WINAPI *PFN_SetWindowTheme)(HWND, LPCWSTR, LPCWSTR);
typedef HRESULT (WINAPI *PFN_DwmSetWindowAttribute)(HWND, DWORD, LPCVOID, DWORD);
typedef int (WINAPI *PFN_SetPreferredAppMode)(int);
typedef void (WINAPI *PFN_FlushMenuThemes)(void);

static PFN_SetWindowTheme pfnSetWindowTheme = NULL;

static void EnsureUxThemeProcs(void)
{
    static BOOL loaded = FALSE;
    if (!loaded)
    {
        HMODULE hUx = LoadLibraryW(L"uxtheme.dll");
        loaded = TRUE;
        if (hUx)
        {
            pfnSetWindowTheme = (PFN_SetWindowTheme)GetProcAddress(hUx, "SetWindowTheme");
        }
    }
}

static void ApplyAppMenuTheme(BOOL dark)
{
    HMODULE hUx = GetModuleHandleW(L"uxtheme.dll");
    if (!hUx) hUx = LoadLibraryW(L"uxtheme.dll");
    if (hUx)
    {
        PFN_SetPreferredAppMode pSetMode = (PFN_SetPreferredAppMode)GetProcAddress(hUx, MAKEINTRESOURCEA(135));
        PFN_FlushMenuThemes pFlush = (PFN_FlushMenuThemes)GetProcAddress(hUx, MAKEINTRESOURCEA(136));
        if (pSetMode) pSetMode(dark ? 2 /* ForceDark */ : 0 /* Default */);
        if (pFlush) pFlush();
    }
}

void Theme_Init(void)
{
    if (!g_hDarkBgBrush)
        g_hDarkBgBrush = CreateSolidBrush(THEME_DARK_BG);
    if (!g_hDarkCtrlBrush)
        g_hDarkCtrlBrush = CreateSolidBrush(THEME_DARK_CTRL);
    EnsureUxThemeProcs();
}

void Theme_Cleanup(void)
{
    if (g_hDarkBgBrush) { DeleteObject(g_hDarkBgBrush); g_hDarkBgBrush = NULL; }
    if (g_hDarkCtrlBrush) { DeleteObject(g_hDarkCtrlBrush); g_hDarkCtrlBrush = NULL; }
}

void Theme_SetDark(BOOL dark)
{
    g_darkMode = dark ? TRUE : FALSE;
    Theme_Init();
    ApplyAppMenuTheme(g_darkMode);
}

BOOL Theme_IsDark(void)
{
    return g_darkMode;
}

static BOOL CALLBACK ThemeEnumChildProc(HWND hwndChild, LPARAM lParam)
{
    BOOL dark = (BOOL)lParam;
    WCHAR cls[64] = {0};
    DWORD style = (DWORD)GetWindowLongPtrW(hwndChild, GWL_STYLE);

    GetClassNameW(hwndChild, cls, 64);

    if (_wcsicmp(cls, L"Button") == 0)
    {
        DWORD btnType = style & BS_TYPEMASK;
        if (btnType == BS_CHECKBOX || btnType == BS_AUTOCHECKBOX ||
            btnType == BS_RADIOBUTTON || btnType == BS_AUTORADIOBUTTON ||
            btnType == BS_GROUPBOX)
        {
            if (pfnSetWindowTheme)
                pfnSetWindowTheme(hwndChild, dark ? L"" : NULL, dark ? L"" : NULL);
        }
        else if (btnType != BS_OWNERDRAW)
        {
            if (pfnSetWindowTheme)
                pfnSetWindowTheme(hwndChild, dark ? L"DarkMode_Explorer" : NULL, NULL);
        }
    }
    else if (_wcsicmp(cls, L"ComboBox") == 0)
    {
        if (pfnSetWindowTheme)
            pfnSetWindowTheme(hwndChild, dark ? L"DarkMode_CFD" : NULL, NULL);
    }
    else if (_wcsicmp(cls, L"SysListView32") == 0)
    {
        ListView_SetBkColor(hwndChild, dark ? THEME_DARK_CTRL : GetSysColor(COLOR_WINDOW));
        ListView_SetTextBkColor(hwndChild, dark ? THEME_DARK_CTRL : GetSysColor(COLOR_WINDOW));
        ListView_SetTextColor(hwndChild, dark ? THEME_DARK_TEXT : GetSysColor(COLOR_WINDOWTEXT));
        if (pfnSetWindowTheme)
            pfnSetWindowTheme(hwndChild, dark ? L"DarkMode_Explorer" : L"Explorer", NULL);
    }
    else if (_wcsicmp(cls, L"ListBox") == 0 || _wcsicmp(cls, L"Edit") == 0)
    {
        if (pfnSetWindowTheme)
            pfnSetWindowTheme(hwndChild, dark ? L"DarkMode_Explorer" : NULL, NULL);
    }

    InvalidateRect(hwndChild, NULL, TRUE);
    return TRUE;
}

void Theme_ApplyToWindow(HWND hwnd)
{
    HMODULE hDwm;
    if (!hwnd || !IsWindow(hwnd)) return;
    Theme_Init();

    hDwm = LoadLibraryW(L"dwmapi.dll");
    if (hDwm)
    {
        PFN_DwmSetWindowAttribute pDwm = (PFN_DwmSetWindowAttribute)GetProcAddress(hDwm, "DwmSetWindowAttribute");
        if (pDwm)
        {
            BOOL val = g_darkMode;
            pDwm(hwnd, 20 /* DWMWA_USE_IMMERSIVE_DARK_MODE */, &val, sizeof(val));
        }
        FreeLibrary(hDwm);
    }

    EnumChildWindows(hwnd, ThemeEnumChildProc, (LPARAM)g_darkMode);
    DrawMenuBar(hwnd);
    RedrawWindow(hwnd, NULL, NULL, RDW_ERASE | RDW_INVALIDATE | RDW_UPDATENOW | RDW_ALLCHILDREN);
}

BOOL Theme_HandleEraseBkgnd(HWND hwnd, HDC hdc)
{
    RECT rc;
    if (!g_darkMode || !g_hDarkBgBrush) return FALSE;
    GetClientRect(hwnd, &rc);
    FillRect(hdc, &rc, g_hDarkBgBrush);
    return TRUE;
}

BOOL Theme_HandleCtlColor(UINT msg, WPARAM wParam, LPARAM lParam, LRESULT *outRes)
{
    HDC hdc = (HDC)wParam;
    UNREFERENCED_PARAMETER(lParam);

    if (!g_darkMode) return FALSE;
    Theme_Init();

    if (msg == WM_CTLCOLORSTATIC || msg == WM_CTLCOLORBTN)
    {
        SetTextColor(hdc, THEME_DARK_TEXT);
        SetBkColor(hdc, THEME_DARK_BG);
        SetBkMode(hdc, OPAQUE);
        *outRes = (LRESULT)g_hDarkBgBrush;
        return TRUE;
    }
    if (msg == WM_CTLCOLOREDIT || msg == WM_CTLCOLORLISTBOX)
    {
        SetTextColor(hdc, THEME_DARK_TEXT);
        SetBkColor(hdc, THEME_DARK_CTRL);
        SetBkMode(hdc, OPAQUE);
        *outRes = (LRESULT)g_hDarkCtrlBrush;
        return TRUE;
    }
    return FALSE;
}

LRESULT Theme_HandleHeaderCustomDraw(LPNMLVCUSTOMDRAW cd)
{
    if (!cd || !g_darkMode) return CDRF_DODEFAULT;
    if (cd->nmcd.dwDrawStage == CDDS_PREPAINT)
        return CDRF_NOTIFYITEMDRAW;
    if (cd->nmcd.dwDrawStage == CDDS_ITEMPREPAINT)
    {
        HBRUSH hBr = CreateSolidBrush(THEME_DARK_HDR);
        HPEN hPen = CreatePen(PS_SOLID, 1, THEME_DARK_BORDER);
        HPEN hOldPen = (HPEN)SelectObject(cd->nmcd.hdc, hPen);
        RECT rc = cd->nmcd.rc;
        WCHAR text[128] = {0};
        HDITEMW hdi;

        FillRect(cd->nmcd.hdc, &rc, hBr);
        MoveToEx(cd->nmcd.hdc, rc.right - 1, rc.top + 2, NULL);
        LineTo(cd->nmcd.hdc, rc.right - 1, rc.bottom - 2);
        MoveToEx(cd->nmcd.hdc, rc.left, rc.bottom - 1, NULL);
        LineTo(cd->nmcd.hdc, rc.right, rc.bottom - 1);

        ZeroMemory(&hdi, sizeof(hdi));
        hdi.mask = HDI_TEXT;
        hdi.pszText = text;
        hdi.cchTextMax = 128;
        Header_GetItem(cd->nmcd.hdr.hwndFrom, (int)cd->nmcd.dwItemSpec, &hdi);

        SetBkMode(cd->nmcd.hdc, TRANSPARENT);
        SetTextColor(cd->nmcd.hdc, THEME_DARK_TEXT);
        rc.left += 6;
        rc.right -= 6;
        DrawTextW(cd->nmcd.hdc, text, -1, &rc,
                  DT_SINGLELINE | DT_VCENTER | ((cd->nmcd.dwItemSpec > 0) ? DT_RIGHT : DT_LEFT));

        SelectObject(cd->nmcd.hdc, hOldPen);
        DeleteObject(hPen);
        DeleteObject(hBr);
        return CDRF_SKIPDEFAULT;
    }
    return CDRF_DODEFAULT;
}

