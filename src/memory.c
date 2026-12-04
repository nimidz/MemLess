#include "memory.h"
#include <psapi.h>
#include <shellapi.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <stdlib.h>

/* NT API constants & types (clean-room definitions for Win7 - Win11) */
#ifndef NTSTATUS
typedef LONG NTSTATUS;
#endif

#define NT_SUCCESS_STATUS(Status) (((NTSTATUS)(Status)) >= 0)

#define SystemFileCacheInformationClass           21
#define SystemMemoryListInformationClass          80
#define SystemCombinePhysicalMemoryInfoClass     130
#define SystemRegistryReconciliationInfoClass    155

typedef enum _SYSTEM_MEMORY_LIST_COMMAND {
    MemoryCaptureAccessedBits = 0,
    MemoryCaptureAndResetAccessedBits,
    MemoryEmptyWorkingSets,
    MemoryFlushModifiedList,
    MemoryPurgeStandbyList,
    MemoryPurgeLowPriorityStandbyList,
    MemoryCommandMax
} SYSTEM_MEMORY_LIST_COMMAND;

typedef struct _SYSTEM_FILECACHE_INFORMATION_EX {
    SIZE_T CurrentSize;
    SIZE_T PeakSize;
    ULONG  PageFaultCount;
    SIZE_T MinimumWorkingSet;
    SIZE_T MaximumWorkingSet;
    SIZE_T CurrentSizeIncludingTransitionInPages;
    SIZE_T PeakSizeIncludingTransitionInPages;
    ULONG  TransitionRePurposeCount;
    ULONG  Flags;
} SYSTEM_FILECACHE_INFORMATION_EX;

typedef struct _MEMORY_COMBINE_INFORMATION_EX_LOCAL {
    HANDLE    Handle;
    ULONG_PTR PagesCombined;
    ULONG     Flags;
} MEMORY_COMBINE_INFORMATION_EX_LOCAL;

typedef NTSTATUS (NTAPI *PFN_NtSetSystemInformation)(
    ULONG SystemInformationClass,
    PVOID SystemInformation,
    ULONG SystemInformationLength
);

static PFN_NtSetSystemInformation GetNtSetSystemInformation(void)
{
    static PFN_NtSetSystemInformation pfn = NULL;
    if (!pfn) {
        HMODULE hNtdll = GetModuleHandleW(L"ntdll.dll");
        if (hNtdll) {
            pfn = (PFN_NtSetSystemInformation)GetProcAddress(hNtdll, "NtSetSystemInformation");
        }
    }
    return pfn;
}

BOOL GetMemorySnapshot(MemSnapshot *out)
{
    MEMORYSTATUSEX ms;
    PERFORMANCE_INFORMATION pi;

    if (!out)
        return FALSE;

    ZeroMemory(out, sizeof(*out));
    ms.dwLength = sizeof(ms);
    if (!GlobalMemoryStatusEx(&ms))
        return FALSE;

    out->loadPercent = ms.dwMemoryLoad;
    out->physTotal   = ms.ullTotalPhys;
    out->physAvail   = ms.ullAvailPhys;
    out->physUsed    = (ms.ullTotalPhys >= ms.ullAvailPhys) ? (ms.ullTotalPhys - ms.ullAvailPhys) : 0;

    out->pageTotal   = ms.ullTotalPageFile;
    out->pageAvail   = ms.ullAvailPageFile;
    out->pageUsed    = (ms.ullTotalPageFile >= ms.ullAvailPageFile) ? (ms.ullTotalPageFile - ms.ullAvailPageFile) : 0;

    ZeroMemory(&pi, sizeof(pi));
    pi.cb = sizeof(pi);
    if (GetPerformanceInfo(&pi, sizeof(pi))) {
        ULONGLONG pageSize = (ULONGLONG)pi.PageSize;
        out->commitTotal    = (ULONGLONG)pi.CommitTotal * pageSize;
        out->commitLimit    = (ULONGLONG)pi.CommitLimit * pageSize;
        out->systemCache    = (ULONGLONG)pi.SystemCache * pageSize;
        out->kernelPaged    = (ULONGLONG)pi.KernelPaged * pageSize;
        out->kernelNonpaged = (ULONGLONG)pi.KernelNonpaged * pageSize;
    }

    return TRUE;
}

static BOOL FlushModifiedFileCacheAllDrives(void)
{
    WCHAR drives[512];
    DWORD len = GetLogicalDriveStringsW(511, drives);
    WCHAR *p = drives;
    BOOL anyOk = FALSE;

    if (len == 0)
        return FALSE;

    while (*p) {
        if (GetDriveTypeW(p) == DRIVE_FIXED) {
            WCHAR volPath[16];
            HANDLE hVol;
            _snwprintf(volPath, 16, L"\\\\.\\%c:", p[0]);
            volPath[15] = L'\0';

            hVol = CreateFileW(
                volPath,
                GENERIC_READ | GENERIC_WRITE,
                FILE_SHARE_READ | FILE_SHARE_WRITE,
                NULL,
                OPEN_EXISTING,
                0,
                NULL
            );
            if (hVol != INVALID_HANDLE_VALUE) {
                if (FlushFileBuffers(hVol)) {
                    anyOk = TRUE;
                }
                CloseHandle(hVol);
            }
        }
        p += wcslen(p) + 1;
    }
    return anyOk;
}

static BOOL IsProcessWhitelisted(const WCHAR *procName, LPCWSTR whitelist)
{
    WCHAR copy[512];
    WCHAR *ctx = NULL;
    WCHAR *tok;

    if (!whitelist || !whitelist[0] || !procName || !procName[0])
        return FALSE;

    wcsncpy(copy, whitelist, 511);
    copy[511] = L'\0';

    tok = wcstok_s(copy, L";, \t\r\n", &ctx);
    while (tok) {
        if (_wcsicmp(procName, tok) == 0)
            return TRUE;
        tok = wcstok_s(NULL, L";, \t\r\n", &ctx);
    }
    return FALSE;
}

static int TrimAllProcessesExceptWhitelist(LPCWSTR whitelist)
{
    HANDLE hSnap;
    PROCESSENTRY32W pe;
    DWORD selfPid = GetCurrentProcessId();
    int trimmed = 0;

    hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnap == INVALID_HANDLE_VALUE)
        return 0;

    pe.dwSize = sizeof(pe);
    if (Process32FirstW(hSnap, &pe)) {
        do {
            if (pe.th32ProcessID == 0 || pe.th32ProcessID == 4 || pe.th32ProcessID == selfPid)
                continue;
            if (IsProcessWhitelisted(pe.szExeFile, whitelist))
                continue;
            if (TrimProcessWorkingSet(pe.th32ProcessID))
                trimmed++;
        } while (Process32NextW(hSnap, &pe));
    }

    CloseHandle(hSnap);
    return trimmed;
}

BOOL FlushMemoryEx(DWORD flags, LPCWSTR whitelist, FlushResult *res)
{
    MemSnapshot beforeSnap, afterSnap;
    PFN_NtSetSystemInformation pNtSetSystemInfo;
    DWORD okFlags = 0;
    DWORD failFlags = 0;

    if (res)
        ZeroMemory(res, sizeof(*res));

    GetMemorySnapshot(&beforeSnap);
    pNtSetSystemInfo = GetNtSetSystemInformation();

    if (flags & MEM_FLUSH_WORKING_SET) {
        if (whitelist && whitelist[0]) {
            if (TrimAllProcessesExceptWhitelist(whitelist) > 0) okFlags |= MEM_FLUSH_WORKING_SET;
            else failFlags |= MEM_FLUSH_WORKING_SET;
        } else if (pNtSetSystemInfo) {
            SYSTEM_MEMORY_LIST_COMMAND cmd = MemoryEmptyWorkingSets;
            NTSTATUS st = pNtSetSystemInfo(SystemMemoryListInformationClass, &cmd, sizeof(cmd));
            if (NT_SUCCESS_STATUS(st)) okFlags |= MEM_FLUSH_WORKING_SET;
            else failFlags |= MEM_FLUSH_WORKING_SET;
        } else {
            failFlags |= MEM_FLUSH_WORKING_SET;
        }
    }

    if (pNtSetSystemInfo) {

        if (flags & MEM_FLUSH_SYSTEM_CACHE) {
            SYSTEM_FILECACHE_INFORMATION_EX sfci;
            ZeroMemory(&sfci, sizeof(sfci));
            sfci.MinimumWorkingSet = (SIZE_T)-1;
            sfci.MaximumWorkingSet = (SIZE_T)-1;
            NTSTATUS st = pNtSetSystemInfo(SystemFileCacheInformationClass, &sfci, sizeof(sfci));
            if (NT_SUCCESS_STATUS(st)) okFlags |= MEM_FLUSH_SYSTEM_CACHE;
            else failFlags |= MEM_FLUSH_SYSTEM_CACHE;
        }

        if (flags & MEM_FLUSH_MODIFIED_LIST) {
            SYSTEM_MEMORY_LIST_COMMAND cmd = MemoryFlushModifiedList;
            NTSTATUS st = pNtSetSystemInfo(SystemMemoryListInformationClass, &cmd, sizeof(cmd));
            if (NT_SUCCESS_STATUS(st)) okFlags |= MEM_FLUSH_MODIFIED_LIST;
            else failFlags |= MEM_FLUSH_MODIFIED_LIST;
        }

        if (flags & MEM_FLUSH_STANDBY_LIST) {
            SYSTEM_MEMORY_LIST_COMMAND cmd = MemoryPurgeStandbyList;
            NTSTATUS st = pNtSetSystemInfo(SystemMemoryListInformationClass, &cmd, sizeof(cmd));
            if (NT_SUCCESS_STATUS(st)) okFlags |= MEM_FLUSH_STANDBY_LIST;
            else failFlags |= MEM_FLUSH_STANDBY_LIST;
        }

        if (flags & MEM_FLUSH_LOW_STANDBY) {
            SYSTEM_MEMORY_LIST_COMMAND cmd = MemoryPurgeLowPriorityStandbyList;
            NTSTATUS st = pNtSetSystemInfo(SystemMemoryListInformationClass, &cmd, sizeof(cmd));
            if (NT_SUCCESS_STATUS(st)) okFlags |= MEM_FLUSH_LOW_STANDBY;
            else failFlags |= MEM_FLUSH_LOW_STANDBY;
        }

        if (flags & MEM_FLUSH_MODIFIED_FILE_CACHE) {
            if (FlushModifiedFileCacheAllDrives()) okFlags |= MEM_FLUSH_MODIFIED_FILE_CACHE;
            else failFlags |= MEM_FLUSH_MODIFIED_FILE_CACHE;
        }

        if (flags & MEM_FLUSH_REGISTRY_CACHE) {
            NTSTATUS st = pNtSetSystemInfo(SystemRegistryReconciliationInfoClass, NULL, 0);
            if (NT_SUCCESS_STATUS(st)) okFlags |= MEM_FLUSH_REGISTRY_CACHE;
            else failFlags |= MEM_FLUSH_REGISTRY_CACHE;
        }

        if (flags & MEM_FLUSH_COMBINE_PAGES) {
            MEMORY_COMBINE_INFORMATION_EX_LOCAL mci;
            ZeroMemory(&mci, sizeof(mci));
            NTSTATUS st = pNtSetSystemInfo(SystemCombinePhysicalMemoryInfoClass, &mci, sizeof(mci));
            if (NT_SUCCESS_STATUS(st)) okFlags |= MEM_FLUSH_COMBINE_PAGES;
            else failFlags |= MEM_FLUSH_COMBINE_PAGES;
        }
    } else {
        failFlags = flags;
    }

    GetMemorySnapshot(&afterSnap);

    if (res) {
        res->beforeUsed     = beforeSnap.physUsed;
        res->afterUsed      = afterSnap.physUsed;
        res->freedBytes     = (LONGLONG)beforeSnap.physUsed - (LONGLONG)afterSnap.physUsed;
        res->beforePercent  = beforeSnap.loadPercent;
        res->afterPercent   = afterSnap.loadPercent;
        res->succeededFlags = okFlags;
        res->failedFlags    = failFlags;
    }

    return (okFlags != 0);
}

BOOL FlushMemory(DWORD flags, FlushResult *res)
{
    return FlushMemoryEx(flags, NULL, res);
}

BOOL IsFullscreenAppActive(void)
{
    QUERY_USER_NOTIFICATION_STATE state;
    if (SUCCEEDED(SHQueryUserNotificationState(&state))) {
        return (state == QUNS_BUSY ||
                state == QUNS_RUNNING_D3D_FULL_SCREEN ||
                state == QUNS_PRESENTATION_MODE);
    }
    return FALSE;
}

static int CompareProcessDesc(const void *a, const void *b)
{
    const ProcessMemInfo *pa = (const ProcessMemInfo *)a;
    const ProcessMemInfo *pb = (const ProcessMemInfo *)b;
    if (pb->workingSet > pa->workingSet) return 1;
    if (pb->workingSet < pa->workingSet) return -1;
    return 0;
}

int EnumTopProcesses(ProcessMemInfo *outList, int maxCount)
{
    HANDLE hSnap;
    PROCESSENTRY32W pe;
    int count = 0;

    if (!outList || maxCount <= 0)
        return 0;

    hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnap == INVALID_HANDLE_VALUE)
        return 0;

    pe.dwSize = sizeof(pe);
    if (Process32FirstW(hSnap, &pe)) {
        do {
            HANDLE hProc;
            PROCESS_MEMORY_COUNTERS_EX pmc;

            if (pe.th32ProcessID == 0 || pe.th32ProcessID == 4)
                continue;

            hProc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_VM_READ, FALSE, pe.th32ProcessID);
            if (!hProc)
                hProc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pe.th32ProcessID);

            if (hProc) {
                ZeroMemory(&pmc, sizeof(pmc));
                pmc.cb = sizeof(pmc);
                if (GetProcessMemoryInfo(hProc, (PROCESS_MEMORY_COUNTERS *)&pmc, sizeof(pmc))) {
                    if (count < maxCount) {
                        outList[count].pid          = pe.th32ProcessID;
                        outList[count].workingSet   = (ULONGLONG)pmc.WorkingSetSize;
                        outList[count].privateUsage = (ULONGLONG)pmc.PrivateUsage;
                        wcsncpy(outList[count].name, pe.szExeFile, MAX_PATH - 1);
                        outList[count].name[MAX_PATH - 1] = L'\0';
                        count++;
                    }
                }
                CloseHandle(hProc);
            }
        } while (Process32NextW(hSnap, &pe));
    }

    CloseHandle(hSnap);

    if (count > 1) {
        qsort(outList, (size_t)count, sizeof(ProcessMemInfo), CompareProcessDesc);
    }
    return count;
}

BOOL TrimProcessWorkingSet(DWORD pid)
{
    HANDLE hProc;
    BOOL ok = FALSE;

    if (pid == 0 || pid == 4)
        return FALSE;

    hProc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_SET_QUOTA, FALSE, pid);
    if (hProc) {
        ok = EmptyWorkingSet(hProc);
        CloseHandle(hProc);
    }
    return ok;
}

static BOOL IsCriticalProcessName(const WCHAR *name)
{
    static const WCHAR *kSkip[] = {
        L"System", L"Registry", L"smss.exe", L"csrss.exe",
        L"wininit.exe", L"services.exe", L"lsass.exe", L"Memory Compression"
    };
    size_t i;
    for (i = 0; i < sizeof(kSkip) / sizeof(kSkip[0]); i++) {
        if (_wcsicmp(name, kSkip[i]) == 0)
            return TRUE;
    }
    return FALSE;
}

int TrimAllProcessesWorkingSet(void)
{
    HANDLE hSnap;
    PROCESSENTRY32W pe;
    DWORD selfPid = GetCurrentProcessId();
    int trimmed = 0;

    hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnap == INVALID_HANDLE_VALUE)
        return 0;

    pe.dwSize = sizeof(pe);
    if (Process32FirstW(hSnap, &pe)) {
        do {
            if (pe.th32ProcessID == 0 || pe.th32ProcessID == 4 || pe.th32ProcessID == selfPid)
                continue;
            if (IsCriticalProcessName(pe.szExeFile))
                continue;
            if (TrimProcessWorkingSet(pe.th32ProcessID))
                trimmed++;
        } while (Process32NextW(hSnap, &pe));
    }

    CloseHandle(hSnap);
    return trimmed;
}

void FormatBytesW(ULONGLONG bytes, WCHAR *buf, size_t cchBuf)
{
    double val = (double)bytes;
    if (bytes >= (1024ULL * 1024ULL * 1024ULL)) {
        _snwprintf(buf, cchBuf, L"%.2f GB", val / (1024.0 * 1024.0 * 1024.0));
    } else if (bytes >= (1024ULL * 1024ULL)) {
        _snwprintf(buf, cchBuf, L"%.1f MB", val / (1024.0 * 1024.0));
    } else if (bytes >= 1024ULL) {
        _snwprintf(buf, cchBuf, L"%.0f KB", val / 1024.0);
    } else {
        _snwprintf(buf, cchBuf, L"%llu B", bytes);
    }
    buf[cchBuf - 1] = L'\0';
}

