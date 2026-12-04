#ifndef PRIVILEGE_H
#define PRIVILEGE_H

#include <windows.h>

/**
 * Returns TRUE if the current process is running with elevated (Administrator) privileges.
 */
BOOL IsProcessElevated(void);

/**
 * Enables SeProfileSingleProcessPrivilege, SeIncreaseQuotaPrivilege, and SeDebugPrivilege
 * on the current process token. Returns TRUE if at least the memory list privileges succeeded.
 */
BOOL EnableMemoryPrivileges(void);

/**
 * Relaunches the current executable with UAC elevation ("runas") and optional args.
 * Returns TRUE if ShellExecuteW succeeded (caller should then exit).
 */
BOOL RelaunchAsAdmin(HWND hwnd, LPCWSTR args);

/**
 * Runs a silent elevated one-shot "--flush-worker <flags>" process via UAC
 * and waits for it to finish, without closing or restarting the caller GUI.
 */
BOOL RunElevatedFlushWorker(HWND hwnd, DWORD flags);

#endif /* PRIVILEGE_H */
