#ifndef THEME_H
#define THEME_H

#include <windows.h>
#include <commctrl.h>

/* Soft Dark vs Light Gray Palette (no neon) */
#define THEME_DARK_BG        RGB(36, 36, 39)
#define THEME_DARK_SURFACE   RGB(48, 48, 52)
#define THEME_DARK_BTN       RGB(56, 56, 61)
#define THEME_DARK_BTN_HOT   RGB(70, 70, 76)
#define THEME_DARK_BORDER    RGB(78, 78, 86)
#define THEME_DARK_TEXT      RGB(232, 232, 236)

#define THEME_LIGHT_TEXT     RGB(24, 24, 24)
#define THEME_LIGHT_SURFACE  RGB(255, 255, 255)

static BOOL   g_themeDark = FALSE;
static HBRUSH g_themeBgBrush = NULL;
static HBRUSH g_themeSurfBrush = NULL;

static void Theme_EnsureBrushes(void)
{
    if (!g_themeBgBrush)
        g_themeBgBrush = CreateSolidBrush(THEME_DARK_BG);
    if (!g_themeSurfBrush)
        g_themeSurfBrush = CreateSolidBrush(THEME_DARK_SURFACE);
}

static void Theme_SetDark(BOOL dark)
{
    g_themeDark = dark;
    if (dark)
        Theme_EnsureBrushes();
}

static BOOL Theme_IsDark(void)
{
    return g_themeDark;
}

static void Theme_ApplyTitleBar(HWND hwnd, BOOL dark)
{
    HMODULE hDwm = LoadLibraryW(L"dwmapi.dll");
    if (hDwm)
    {
        typedef HRESULT (WINAPI *PFN_DwmSetWindowAttribute)(HWND, DWORD, LPCVOID, DWORD);
        PFN_DwmSetWindowAttribute pfn = (PFN_DwmSetWindowAttribute)GetProcAddress(hDwm, "DwmSetWindowAttribute");
        if (pfn)
        {
            BOOL val = dark ? TRUE : FALSE;
            if (FAILED(pfn(hwnd, 20 /* DWMWA_USE_IMMERSIVE_DARK_MODE */, &val, sizeof(val))))
                pfn(hwnd, 19, &val, sizeof(val));
        }
        FreeLibrary(hDwm);
    }
}

typedef HRESULT (WINAPI *PFN_SetWindowTheme)(HWND, LPCWSTR, LPCWSTR);

static BOOL CALLBACK Theme_EnumChildProc(HWND hChild, LPARAM lParam)
{
    PFN_SetWindowTheme pfn = (PFN_SetWindowTheme)lParam;
    WCHAR cls[32] = {0};
    GetClassNameW(hChild, cls, 32);
    if (_wcsicmp(cls, L"Button") == 0)
    {
        LONG style = GetWindowLongW(hChild, GWL_STYLE);
        LONG type = style & BS_TYPEMASK;
        if (type == BS_GROUPBOX || type == BS_AUTOCHECKBOX || type == BS_CHECKBOX)
        {
            pfn(hChild, g_themeDark ? L"" : NULL, g_themeDark ? L"" : NULL);
        }
    }
    else if (_wcsicmp(cls, L"SysListView32") == 0)
    {
        ListView_SetBkColor(hChild, g_themeDark ? THEME_DARK_SURFACE : THEME_LIGHT_SURFACE);
        ListView_SetTextBkColor(hChild, g_themeDark ? THEME_DARK_SURFACE : THEME_LIGHT_SURFACE);
        ListView_SetTextColor(hChild, g_themeDark ? THEME_DARK_TEXT : THEME_LIGHT_TEXT);
        InvalidateRect(hChild, NULL, TRUE);
    }
    return TRUE;
}

static void Theme_ApplyToWindowTree(HWND hwndRoot)
{
    HMODULE hUx = LoadLibraryW(L"uxtheme.dll");
    PFN_SetWindowTheme pfn = hUx ? (PFN_SetWindowTheme)GetProcAddress(hUx, "SetWindowTheme") : NULL;
    if (pfn)
        EnumChildWindows(hwndRoot, Theme_EnumChildProc, (LPARAM)pfn);
    if (hUx)
        FreeLibrary(hUx);
}

static LRESULT Theme_HandleCtlColor(UINT msg, HDC hdc)
{
    if (!g_themeDark)
        return 0;
    Theme_EnsureBrushes();

    if (msg == WM_CTLCOLORSTATIC || msg == WM_CTLCOLORBTN)
    {
        SetTextColor(hdc, THEME_DARK_TEXT);
        SetBkColor(hdc, THEME_DARK_BG);
        SetBkMode(hdc, OPAQUE);
        return (LRESULT)g_themeBgBrush;
    }
    if (msg == WM_CTLCOLOREDIT || msg == WM_CTLCOLORLISTBOX)
    {
        SetTextColor(hdc, THEME_DARK_TEXT);
        SetBkColor(hdc, THEME_DARK_SURFACE);
        SetBkMode(hdc, OPAQUE);
        return (LRESULT)g_themeSurfBrush;
    }
    return 0;
}

static LRESULT Theme_HandleButtonCustomDraw(LPNMCUSTOMDRAW cd)
{
    WCHAR cls[32] = {0};
    WCHAR text[128] = {0};
    LONG style, type;
    HBRUSH hBr;
    HPEN hPen, hOldPen;
    RECT rc;
    BOOL pressed, hot, disabled;

    if (!g_themeDark || !cd)
        return CDRF_DODEFAULT;

    GetClassNameW(cd->hdr.hwndFrom, cls, 32);
    if (_wcsicmp(cls, L"Button") != 0)
        return CDRF_DODEFAULT;

    style = GetWindowLongW(cd->hdr.hwndFrom, GWL_STYLE);
    type = style & BS_TYPEMASK;
    if (type != BS_PUSHBUTTON && type != BS_DEFPUSHBUTTON &&
        type != BS_SPLITBUTTON && type != BS_DEFSPLITBUTTON)
        return CDRF_DODEFAULT;

    if (cd->dwDrawStage != CDDS_PREPAINT)
        return CDRF_DODEFAULT;

    rc = cd->rc;
    pressed  = (cd->uItemState & CDIS_SELECTED) != 0;
    hot      = (cd->uItemState & CDIS_HOT) != 0;
    disabled = (cd->uItemState & CDIS_DISABLED) != 0;

    hBr = CreateSolidBrush(pressed ? THEME_DARK_BG : (hot ? THEME_DARK_BTN_HOT : THEME_DARK_BTN));
    hPen = CreatePen(PS_SOLID, 1, THEME_DARK_BORDER);
    hOldPen = (HPEN)SelectObject(cd->hdc, hPen);
    SelectObject(cd->hdc, hBr);
    Rectangle(cd->hdc, rc.left, rc.top, rc.right, rc.bottom);
    SelectObject(cd->hdc, hOldPen);
    DeleteObject(hPen);
    DeleteObject(hBr);

    if (type == BS_SPLITBUTTON || type == BS_DEFSPLITBUTTON)
    {
        RECT rcDrop = rc;
        rcDrop.left = rc.right - 20;
        HPEN hDiv = CreatePen(PS_SOLID, 1, THEME_DARK_BORDER);
        HPEN hOld = (HPEN)SelectObject(cd->hdc, hDiv);
        MoveToEx(cd->hdc, rcDrop.left, rc.top + 5, NULL);
        LineTo(cd->hdc, rcDrop.left, rc.bottom - 5);
        SelectObject(cd->hdc, hOld);
        DeleteObject(hDiv);
        SetBkMode(cd->hdc, TRANSPARENT);
        SetTextColor(cd->hdc, disabled ? RGB(130, 130, 138) : THEME_DARK_TEXT);
        DrawTextW(cd->hdc, L"\x25BE", -1, &rcDrop, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        rc.right -= 20;
    }

    GetWindowTextW(cd->hdr.hwndFrom, text, 128);
    SetBkMode(cd->hdc, TRANSPARENT);
    SetTextColor(cd->hdc, disabled ? RGB(130, 130, 138) : THEME_DARK_TEXT);
    DrawTextW(cd->hdc, text, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    return CDRF_SKIPDEFAULT;
}

static void Theme_Cleanup(void)
{
    if (g_themeBgBrush) { DeleteObject(g_themeBgBrush); g_themeBgBrush = NULL; }
    if (g_themeSurfBrush) { DeleteObject(g_themeSurfBrush); g_themeSurfBrush = NULL; }
}

#endif /* THEME_H */

