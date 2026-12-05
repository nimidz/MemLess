#ifndef THEME_H
#define THEME_H

#include <windows.h>
#include <commctrl.h>

/* Soft eye-friendly Dark Mode palette (no neon) */
#define THEME_DARK_BG        RGB(32, 32, 36)
#define THEME_DARK_CTRL      RGB(42, 42, 48)
#define THEME_DARK_HDR       RGB(38, 38, 44)
#define THEME_DARK_TEXT      RGB(232, 234, 237)
#define THEME_DARK_MUTED     RGB(170, 174, 182)
#define THEME_DARK_BORDER    RGB(78, 78, 88)

void Theme_Init(void);
void Theme_Cleanup(void);
void Theme_SetDark(BOOL dark);
BOOL Theme_IsDark(void);

void Theme_ApplyToWindow(HWND hwnd);
BOOL Theme_HandleEraseBkgnd(HWND hwnd, HDC hdc);
BOOL Theme_HandleCtlColor(UINT msg, WPARAM wParam, LPARAM lParam, LRESULT *outRes);
LRESULT Theme_HandleHeaderCustomDraw(LPNMLVCUSTOMDRAW cd);

#endif /* THEME_H */

