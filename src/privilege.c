#include "privilege.h"
#include <shellapi.h>
#include <stdio.h>

static BOOL SetTokenPrivilege(HANDLE hToken, LPCWSTR privName, BOOL enable)
{
    TOKEN_PRIVILEGES tp;
    LUID luid;

    if (!LookupPrivilegeValueW(NULL, privName, &luid))
        return FALSE;

    tp.PrivilegeCount = 1;
    tp.Privileges[0].Luid = luid;
    tp.Privileges[0].Attributes = enable ? SE_PRIVILEGE_ENABLED : 0;

    if (!AdjustTokenPrivileges(hToken, FALSE, &tp, sizeof(tp), NULL, NULL))
        return FALSE;

    return (GetLastError() == ERROR_SUCCESS);
}

BOOL IsProcessElevated(void)
{
    HANDLE hToken = NULL;
    TOKEN_ELEVATION elev;
    DWORD size = 0;
    BOOL elevated = FALSE;

    if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &hToken)) {
        if (GetTokenInformation(hToken, TokenElevation, &elev, sizeof(elev), &size)) {
            elevated = (elev.TokenIsElevated != 0);
        }
        CloseHandle(hToken);
    }
    return elevated;
}

BOOL EnableMemoryPrivileges(void)
{
    HANDLE hToken = NULL;
    BOOL okProfile = FALSE;
    BOOL okQuota = FALSE;

    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &hToken))
        return FALSE;

    okProfile = SetTokenPrivilege(hToken, SE_PROF_SINGLE_PROCESS_NAME, TRUE);
    okQuota   = SetTokenPrivilege(hToken, SE_INCREASE_QUOTA_NAME, TRUE);
    SetTokenPrivilege(hToken, SE_DEBUG_NAME, TRUE);

    CloseHandle(hToken);
    return (okProfile || okQuota);
}

BOOL RelaunchAsAdmin(HWND hwnd, LPCWSTR args)
{
    WCHAR exePath[MAX_PATH];
    HINSTANCE res;

    if (!GetModuleFileNameW(NULL, exePath, MAX_PATH))
        return FALSE;

    res = ShellExecuteW(hwnd, L"runas", exePath, args, NULL, SW_SHOWNORMAL);
    return ((INT_PTR)res > 32);
}

BOOL RunElevatedFlushWorker(HWND hwnd, DWORD flags)
{
    WCHAR exePath[MAX_PATH];
    WCHAR params[64];
    SHELLEXECUTEINFOW sei;

    if (!GetModuleFileNameW(NULL, exePath, MAX_PATH))
        return FALSE;

    _snwprintf(params, 64, L"--flush-worker %lu", flags);
    params[63] = L'\0';

    ZeroMemory(&sei, sizeof(sei));
    sei.cbSize       = sizeof(sei);
    sei.fMask        = SEE_MASK_NOCLOSEPROCESS;
    sei.hwnd         = hwnd;
    sei.lpVerb       = L"runas";
    sei.lpFile       = exePath;
    sei.lpParameters = params;
    sei.nShow        = SW_HIDE;

    if (!ShellExecuteExW(&sei))
        return FALSE;

    if (sei.hProcess) {
        WaitForSingleObject(sei.hProcess, 10000);
        CloseHandle(sei.hProcess);
    }
    return TRUE;
}
