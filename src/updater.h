#ifndef UPDATER_H
#define UPDATER_H

#include <windows.h>

#define WM_APP_UPDATE_FOUND (WM_APP + 10)
#define WM_APP_UPDATE_NONE  (WM_APP + 11)
#define WM_APP_UPDATE_ERR   (WM_APP + 12)

/**
 * Starts a silent background thread that checks GitHub releases
 * (nimidz/memless) for a newer version.
 */
void Updater_StartBackgroundCheck(HWND hwndNotify);

/**
 * Starts a manual background check that also notifies if up-to-date or on error.
 */
void Updater_CheckNow(HWND hwndNotify);

#endif /* UPDATER_H */
