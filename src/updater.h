#ifndef UPDATER_H
#define UPDATER_H

#include <windows.h>

#define WM_APP_UPDATE_FOUND (WM_APP + 10)

/**
 * Starts a silent background thread that checks GitHub releases
 * (nimidz/memless) for a newer version and posts WM_APP_UPDATE_FOUND
 * with a heap-allocated LPWSTR tag string (caller must free()) if found.
 */
void Updater_StartBackgroundCheck(HWND hwndNotify);

#endif /* UPDATER_H */

