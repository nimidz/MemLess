#include <windows.h>
#include <shlobj.h>
#include <stdio.h>
#include "installer.h"
#include "cab_extract.h"

#ifndef IMAGE_FILE_MACHINE_ARM64
#define IMAGE_FILE_MACHINE_ARM64 0xAA64
#endif

static LPCWSTR SelectPortableExeName(void)
{
    typedef BOOL(WINAPI * PFN_IsWow64Process2)(HANDLE, USHORT *, USHORT *);
    PFN_IsWow64Process2 pfnWow2 =
        (PFN_IsWow64Process2)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "IsWow64Process2");
    SYSTEM_INFO si;

    if (pfnWow2)
    {
        USHORT procMach = 0, natMach = 0;
        if (pfnWow2(GetCurrentProcess(), &procMach, &natMach))
        {
            if (natMach == IMAGE_FILE_MACHINE_ARM64)
            {
#ifdef HAS_ARM64
                return L"MemLess-arm64.exe";
#else
                return L"MemLess-x64.exe";
#endif
            }
            if (natMach == 0x8664)
                return L"MemLess-x64.exe";
            return L"MemLess-x86.exe";
        }
    }

    ZeroMemory(&si, sizeof(si));
    GetNativeSystemInfo(&si);
    if (si.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_AMD64 ||
        si.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_ARM64)
        return L"MemLess-x64.exe";

    return L"MemLess-x86.exe";
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE hPrev, LPWSTR lpCmd, int nShow)
{
    WCHAR tempDir[MAX_PATH] = {0};
    WCHAR binDir[MAX_PATH] = {0};
    WCHAR targetExe[MAX_PATH] = {0};
    WCHAR selfDir[MAX_PATH] = {0};
    WCHAR *slash;
    WCHAR params[MAX_PATH + 32];

    UNREFERENCED_PARAMETER(hPrev);
    UNREFERENCED_PARAMETER(lpCmd);
    UNREFERENCED_PARAMETER(nShow);

    GetTempPathW(MAX_PATH, tempDir);
    _snwprintf_s(binDir, MAX_PATH, _TRUNCATE, L"%sMemLess-Portable-1.0.0", tempDir);
    CreateDirectoryW(binDir, NULL);
    _snwprintf_s(targetExe, MAX_PATH, _TRUNCATE, L"%s\\MemLess.exe", binDir);

    if (!ExtractFromCabResource(hInst, IDR_PAYLOAD_CAB, SelectPortableExeName(), targetExe, NULL))
        return 1;

    GetModuleFileNameW(NULL, selfDir, MAX_PATH);
    slash = wcsrchr(selfDir, L'\\');
    if (slash)
        *slash = L'\0';

    _snwprintf_s(params, MAX_PATH + 32, _TRUNCATE, L"--portable \"%s\"", selfDir);
    ShellExecuteW(NULL, L"open", targetExe, params, selfDir, SW_SHOWNORMAL);
    return 0;
}
