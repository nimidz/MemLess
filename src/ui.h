#ifndef UI_H
#define UI_H

#include <windows.h>
#include <commctrl.h>
#include "config.h"
#include "memory.h"

/**
 * Creates all controls for the compact 340x380 fixed window.
 */
void UI_CreateControls(HWND hwnd, HINSTANCE hInst, const AppConfig *cfg, BOOL isElevated);

/**
 * Switches between Overview (0) and Settings (1) inside the same window.
 */
void UI_SetView(int viewIndex);

/**
 * Expands or collapses the Overview details table and resizes the window accordingly.
 */
void UI_SetOverviewExpanded(BOOL expanded);

/**
 * Updates the compact RAM graph and grouped Overview ListView.
 */
void UI_UpdateMemoryStats(const MemSnapshot *snap, const AppConfig *cfg);

/**
 * Handles NM_CUSTOMDRAW for the grouped Overview ListView (high-usage color highlighting).
 */
LRESULT UI_HandleOverviewCustomDraw(LPNMLVCUSTOMDRAW cd);

/**
 * Shows the dropdown menu for the Flush Memory split button.
 */
void UI_ShowFlushSplitMenu(HWND hwnd);

/**
 * Releases UI GDI font.
 */
void UI_Cleanup(void);

/**
 * Updates main window menu bar and front-page strings to the active i18n language.
 */
void UI_ApplyLanguage(HWND hwnd);

/**
 * Applies Light (FALSE) or Soft Dark (TRUE) theme to main window and controls.
 */
void UI_ApplyTheme(HWND hwnd, BOOL dark);

/**
 * Handles WM_MEASUREITEM / WM_DRAWITEM for dark-mode menu bar items.
 */
BOOL UI_HandleMenuMeasureItem(HWND hwnd, LPMEASUREITEMSTRUCT mis);
BOOL UI_HandleMenuDrawItem(LPDRAWITEMSTRUCT dis);

/**
 * Custom-draw helpers for the main Monitor ListView header in dark mode.
 */
BOOL UI_IsOverviewHeader(HWND hwndFrom);
LRESULT UI_HandleHeaderCustomDraw(HWND hwndHdr, LPNMCUSTOMDRAW cd);

#endif /* UI_H */
