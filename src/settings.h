#ifndef SETTINGS_H
#define SETTINGS_H

#include <windows.h>
#include "config.h"

/**
 * Creates all embedded Settings controls inside the fixed 340x380 client area.
 */
void Settings_CreateControls(HWND hwndParent, HINSTANCE hInst, HFONT hFont, const AppConfig *cfg);

/**
 * Shows or hides the embedded Settings view.
 */
void Settings_Show(BOOL visible);

/**
 * Handles WM_NOTIFY for Settings controls (e.g. Checked ListView real-time apply).
 * Returns TRUE if handled.
 */
BOOL Settings_HandleNotify(HWND hwndParent, LPNMHDR nm, AppConfig *cfg);

/**
 * Handles WM_COMMAND for Settings controls in real-time.
 * Returns TRUE if handled.
 */
BOOL Settings_HandleCommand(HWND hwndParent, WPARAM wParam, AppConfig *cfg);

/**
 * Syncs Settings UI controls from `cfg`.
 */
void Settings_SyncFromConfig(HWND hwndParent, const AppConfig *cfg);

/**
 * Refreshes the live RAM Benchmark status labels inside Settings -> Benchmark.
 */
void Settings_UpdateBenchmarkStatus(void);

/**
 * Updates Settings category names and control labels to the active i18n language.
 */
void Settings_ApplyLanguage(HWND hwndParent);

#endif /* SETTINGS_H */
