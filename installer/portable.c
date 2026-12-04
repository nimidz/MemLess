#include <windows.h>
#include <shlobj.h>
#include <stdio.h>
#include "installer.h"

#ifndef IMAGE_FILE_MACHINE_ARM64
#define IMAGE_FILE_MACHINE_ARM64 0xAA64
#endif

static UINT SelectPortablePayload(void)
{
    typedef BOOL (WINAPI *PFN_IsWow64Process2)(HANDLE, USHORT *, USHORT *);
    PFN_IsWow64Process2 pfnWow2 = (PFN_IsWow64Process2)GetProcAddress(
        GetModuleHandleW(L"kernel32.dll"), "IsWow64Process2");
    SYSTEM_INFO si;

    if (pfnWow2)
    {
        USHORT procMach = 0, natMach = 0;
        if (pfnWow2(GetCurrentProcess(), &procMach, &natMach))
        {
            if (natMach == IMAGE_FILE_MACHINE_ARM64)
            {
#ifdef HAS_ARM64
                return IDR_PAYLOAD_ARM64;
#else
                return IDR_PAYLOAD_X64;
#endif
            }
            if (natMach == 0x8664)
                return IDR_PAYLOAD_X64;
            return IDR_PAYLOAD_X86;
        }
    }

    ZeroMemory(&si, sizeof(si));
    GetNativeSystemInfo(&si);
    if (si.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_AMD64 ||
        si.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_ARM64)
        return IDR_PAYLOAD_X64;

    return IDR_PAYLOAD_X86;
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE hPrev, LPWSTR lpCmd, int nShow)
{
    UINT resId = SelectPortablePayload();
    HRSRC hRes;
    HGLOBAL hMem;
    const void *pData;
    DWORD sz, written = 0;
    WCHAR tempDir[MAX_PATH] = {0};
    WCHAR binDir[MAX_PATH] = {0};
    WCHAR targetExe[MAX_PATH] = {0};
    WCHAR selfDir[MAX_PATH] = {0};
    WCHAR *slash;
    HANDLE hFile;
    WIN32_FILE_ATTRIBUTE_DATA fad;
    WCHAR params[MAX_PATH + 32];

    UNREFERENCED_PARAMETER(hPrev);
    UNREFERENCED_PARAMETER(lpCmd);
    UNREFERENCED_PARAMETER(nShow);

    hRes = FindResourceW(hInst, MAKEINTRESOURCEW(resId), RT_RCDATA);
    if (!hRes) return 1;
    hMem = LoadResource(hInst, hRes);
    if (!hMem) return 1;
    pData = LockResource(hMem);
    sz = SizeofResource(hInst, hRes);
    if (!pData || sz == 0) return 1;

    GetTempPathW(MAX_PATH, tempDir);
    _snwprintf_s(binDir, MAX_PATH, _TRUNCATE, L"%sMemLess-Portable-1.0.0", tempDir);
    CreateDirectoryW(binDir, NULL);
    _snwprintf_s(targetExe, MAX_PATH, _TRUNCATE, L"%s\\MemLess.exe", binDir);

    if (!GetFileAttributesExW(targetExe, GetFileExInfoStandard, &fad) ||
        fad.nFileSizeLow != sz)
    {
        hFile = CreateFileW(targetExe, GENERIC_WRITE, FILE_SHARE_READ, NULL,
                            CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        if (hFile != INVALID_HANDLE_VALUE)
        {
            WriteFile(hFile, pData, sz, &written, NULL);
            CloseHandle(hFile);
        }
    }

    GetModuleFileNameW(NULL, selfDir, MAX_PATH);
    slash = wcsrchr(selfDir, L'\\');
    if (slash) *slash = L'\0';

    _snwprintf_s(params, MAX_PATH + 32, _TRUNCATE, L"--portable \"%s\"", selfDir);
    ShellExecuteW(NULL, L"open", targetExe, params, selfDir, SW_SHOWNORMAL);
    return 0;
}

