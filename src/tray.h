#ifndef TRAY_H
#define TRAY_H

#include <windows.h>
#include "config.h"

/**
 * Adds the MemLess icon to the Windows system tray.
 */
BOOL InitTrayIcon(HWND hwnd, DWORD initialPercent, const AppConfig *cfg);

/**
 * Updates the dynamic percentage icon and tooltip in the system tray.
 */
void UpdateTrayIcon(HWND hwnd, DWORD percent, ULONGLONG usedBytes, ULONGLONG totalBytes,
                    const AppConfig *cfg);

/**
 * Displays a tray balloon notification.
 */
void ShowTrayBalloon(HWND hwnd, LPCWSTR title, LPCWSTR message);

/**
 * Displays the right-click context menu with Clean areas, Clean when above, and Clean every submenus.
 */
void ShowTrayContextMenu(HWND hwnd, const AppConfig *cfg);

/**
 * Removes the tray icon and releases GDI icon resources.
 */
void DestroyTrayIcon(HWND hwnd);

#endif /* TRAY_H */
