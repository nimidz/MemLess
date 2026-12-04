#ifndef MEMORY_H
#define MEMORY_H

#include <windows.h>

/* Flush target bitmask flags */
#define MEM_FLUSH_WORKING_SET           0x01
#define MEM_FLUSH_SYSTEM_CACHE          0x02
#define MEM_FLUSH_MODIFIED_LIST         0x04
#define MEM_FLUSH_STANDBY_LIST          0x08
#define MEM_FLUSH_LOW_STANDBY           0x10
#define MEM_FLUSH_MODIFIED_FILE_CACHE   0x20
#define MEM_FLUSH_REGISTRY_CACHE        0x40
#define MEM_FLUSH_COMBINE_PAGES         0x80

typedef struct _MemSnapshot {
    DWORD loadPercent;

    ULONGLONG physTotal;
    ULONGLONG physAvail;
    ULONGLONG physUsed;

    ULONGLONG pageTotal;
    ULONGLONG pageAvail;
    ULONGLONG pageUsed;

    ULONGLONG commitTotal;
    ULONGLONG commitLimit;

    ULONGLONG systemCache;
    ULONGLONG kernelPaged;
    ULONGLONG kernelNonpaged;
} MemSnapshot;

typedef struct _FlushResult {
    ULONGLONG beforeUsed;
    ULONGLONG afterUsed;
    LONGLONG  freedBytes;
    DWORD     beforePercent;
    DWORD     afterPercent;
    DWORD     succeededFlags;
    DWORD     failedFlags;
} FlushResult;

typedef struct _ProcessMemInfo {
    DWORD     pid;
    WCHAR     name[MAX_PATH];
    ULONGLONG workingSet;
    ULONGLONG privateUsage;
} ProcessMemInfo;

/**
 * Captures current physical, page file, commit, and kernel/system cache memory statistics.
 */
BOOL GetMemorySnapshot(MemSnapshot *out);

/**
 * Executes selected memory flush operations via NtSetSystemInformation.
 */
BOOL FlushMemory(DWORD flags, FlushResult *res);

/**
 * Executes selected memory flush operations with an optional process whitelist
 * (comma or semicolon separated .exe names) for Working Set trimming.
 */
BOOL FlushMemoryEx(DWORD flags, LPCWSTR whitelist, FlushResult *res);

/**
 * Returns TRUE if a fullscreen application or game is currently active.
 */
BOOL IsFullscreenAppActive(void);

/**
 * Enumerates running processes sorted descending by WorkingSetSize.
 * Returns number of processes written to `outList` (up to `maxCount`).
 */
int EnumTopProcesses(ProcessMemInfo *outList, int maxCount);

/**
 * Trims the working set of a single process by PID using EmptyWorkingSet.
 */
BOOL TrimProcessWorkingSet(DWORD pid);

/**
 * Trims working sets of all non-critical processes. Returns count of trimmed processes.
 */
int TrimAllProcessesWorkingSet(void);

/**
 * Formats a byte count into a human-readable string (e.g. "1.42 GB" or "512.0 MB").
 */
void FormatBytesW(ULONGLONG bytes, WCHAR *buf, size_t cchBuf);

#endif /* MEMORY_H */

