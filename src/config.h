#ifndef CONFIG_H
#define CONFIG_H

#include <windows.h>

/* Tray click action IDs */
#define TRAY_ACT_OPEN          0
#define TRAY_ACT_FLUSH         1
#define TRAY_ACT_AUTOCLEAN     2
#define TRAY_ACT_SETTINGS      3
#define TRAY_ACT_TRIM_WS       4
#define TRAY_ACT_PURGE_STANDBY 5
#define TRAY_ACT_NONE          6
#define TRAY_ACT_MENU          7

typedef struct _AppConfig {
    DWORD flushFlags;

    BOOL  autoCleanEnabled;
    BOOL  autoCleanPercentEnabled;
    DWORD autoCleanPercent;
    BOOL  autoCleanIntervalEnabled;
    DWORD autoCleanIntervalMin;

    BOOL  startWithWindows;
    BOOL  startMinimized;
    BOOL  alwaysOnTop;
    BOOL  showBalloon;
    BOOL  confirmBeforeClean;
    BOOL  pauseOnFullscreen;
    BOOL  checkUpdates;
    ULONGLONG lastUpdateCheckSec;
    int   themeMode; /* 0: Light, 1: Soft Dark */

    BOOL  hotkeyEnabled;
    DWORD hotkeyCode; /* LOBYTE: virtual key, HIBYTE: HOTKEYF_* */

    DWORD trayWarnPercent;
    DWORD trayCritPercent;
    COLORREF trayNormalColor;
    COLORREF trayWarnColor;
    COLORREF trayCritColor;
    WCHAR trayFontName[LF_FACESIZE];
    int   trayFontSize;
    BOOL  trayFontBold;
    int   trayIconStyle; /* 0: Solid box, 1: Transparent text */
    int   trayLeftClick;
    int   trayMiddleClick;
    BOOL  autoRefreshProcesses;
    BOOL  overviewExpanded;

    WCHAR whitelist[512];
    WCHAR language[48];
} AppConfig;

void SetPortableMode(LPCWSTR portableDir);
BOOL IsPortableMode(void);

/**
 * Resets all fields in `cfg` to factory defaults.
 */
void ResetAppConfigDefaults(AppConfig *cfg);

/**
 * Loads configuration from MemLess.ini next to the executable.
 */
void LoadAppConfig(AppConfig *cfg);

/**
 * Saves configuration to MemLess.ini next to the executable.
 */
void SaveAppConfig(const AppConfig *cfg);

/**
 * Adds or removes MemLess from HKCU\...\Run or Task Scheduler (Skip UAC) for "Start with Windows".
 */
BOOL SetStartWithWindows(BOOL enable);

/**
 * Registers or unregisters the global flush hotkey.
 */
void ApplyGlobalHotkey(HWND hwnd, BOOL enable, DWORD hotkeyCode);

#endif /* CONFIG_H */
