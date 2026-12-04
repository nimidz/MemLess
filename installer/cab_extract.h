#ifndef CAB_EXTRACT_H
#define CAB_EXTRACT_H

#include <windows.h>
#include <fdi.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct _CabExtractCtx {
    LPCWSTR wantExeName;
    LPCWSTR outExePath;
    LPCWSTR outLicPath; /* NULL for portable */
    BOOL    gotExe;
} CabExtractCtx;

static void * DIAMONDAPI CabAlloc(ULONG cb) { return malloc(cb); }
static void   DIAMONDAPI CabFree(void *pv) { free(pv); }

static INT_PTR DIAMONDAPI CabOpen(char *pszFile, int oflag, int pmode)
{
    DWORD access = (oflag & 0x0001 /* _O_WRONLY */) ? GENERIC_WRITE : GENERIC_READ;
    DWORD disp   = (oflag & 0x0100 /* _O_CREAT */)  ? CREATE_ALWAYS : OPEN_EXISTING;
    HANDLE h;
    int wlen = MultiByteToWideChar(CP_UTF8, 0, pszFile, -1, NULL, 0);
    WCHAR *wpath = (WCHAR *)malloc((size_t)wlen * sizeof(WCHAR));
    UNREFERENCED_PARAMETER(pmode);
    if (!wpath) return -1;
    MultiByteToWideChar(CP_UTF8, 0, pszFile, -1, wpath, wlen);
    h = CreateFileW(wpath, access, FILE_SHARE_READ, NULL, disp, FILE_ATTRIBUTE_NORMAL, NULL);
    free(wpath);
    return (h == INVALID_HANDLE_VALUE) ? -1 : (INT_PTR)h;
}

static UINT DIAMONDAPI CabRead(INT_PTR hf, void *pv, UINT cb)
{
    DWORD rd = 0;
    return ReadFile((HANDLE)hf, pv, cb, &rd, NULL) ? (UINT)rd : (UINT)-1;
}

static UINT DIAMONDAPI CabWrite(INT_PTR hf, void *pv, UINT cb)
{
    DWORD wr = 0;
    return WriteFile((HANDLE)hf, pv, cb, &wr, NULL) ? (UINT)wr : (UINT)-1;
}

static int DIAMONDAPI CabClose(INT_PTR hf)
{
    return CloseHandle((HANDLE)hf) ? 0 : -1;
}

static long DIAMONDAPI CabSeek(INT_PTR hf, long dist, int seektype)
{
    DWORD method = (seektype == 0) ? FILE_BEGIN : (seektype == 1 ? FILE_CURRENT : FILE_END);
    return (long)SetFilePointer((HANDLE)hf, dist, NULL, method);
}

static INT_PTR DIAMONDAPI CabNotify(FDINOTIFICATIONTYPE fdint, PFDINOTIFICATION pfdin)
{
    CabExtractCtx *ctx = (CabExtractCtx *)pfdin->pv;
    if (fdint == fdintCOPY_FILE && ctx && pfdin->psz1)
    {
        WCHAR wname[128] = {0};
        LPCWSTR target = NULL;
        MultiByteToWideChar(CP_UTF8, 0, pfdin->psz1, -1, wname, 128);
        if (_wcsicmp(wname, ctx->wantExeName) == 0)
            target = ctx->outExePath;
        else if (ctx->outLicPath && _wcsicmp(wname, L"LICENSE.txt") == 0)
            target = ctx->outLicPath;

        if (target)
        {
            HANDLE h = CreateFileW(target, GENERIC_WRITE, FILE_SHARE_READ, NULL,
                                   CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
            if (h != INVALID_HANDLE_VALUE)
            {
                if (_wcsicmp(wname, ctx->wantExeName) == 0)
                    ctx->gotExe = TRUE;
                return (INT_PTR)h;
            }
        }
        return 0;
    }
    else if (fdint == fdintCLOSE_FILE_INFO)
    {
        if (pfdin->hf && pfdin->hf != -1)
            CloseHandle((HANDLE)pfdin->hf);
        return TRUE;
    }
    return 0;
}

static BOOL ExtractFromCabResource(HINSTANCE hInst, UINT cabResId,
                                   LPCWSTR wantExeName, LPCWSTR outExePath, LPCWSTR outLicPath)
{
    HRSRC hRes = FindResourceW(hInst, MAKEINTRESOURCEW(cabResId), RT_RCDATA);
    HGLOBAL hMem;
    const void *pData;
    DWORD sz, wr = 0;
    WCHAR tempDir[MAX_PATH] = {0};
    WCHAR cabW[MAX_PATH] = {0};
    char cabDirA[MAX_PATH] = {0};
    char cabNameA[64] = "ml_payload.cab";
    HANDLE hFile;
    ERF erf;
    HFDI hfdi;
    CabExtractCtx ctx;

    if (!hRes) return FALSE;
    hMem = LoadResource(hInst, hRes);
    if (!hMem) return FALSE;
    pData = LockResource(hMem);
    sz = SizeofResource(hInst, hRes);
    if (!pData || sz == 0) return FALSE;

    GetTempPathW(MAX_PATH, tempDir);
    _snwprintf_s(cabW, MAX_PATH, _TRUNCATE, L"%sml_payload.cab", tempDir);
    hFile = CreateFileW(cabW, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE) return FALSE;
    WriteFile(hFile, pData, sz, &wr, NULL);
    CloseHandle(hFile);
    if (wr != sz) { DeleteFileW(cabW); return FALSE; }

    WideCharToMultiByte(CP_UTF8, 0, tempDir, -1, cabDirA, MAX_PATH, NULL, NULL);
    ZeroMemory(&erf, sizeof(erf));
    ZeroMemory(&ctx, sizeof(ctx));
    ctx.wantExeName = wantExeName;
    ctx.outExePath  = outExePath;
    ctx.outLicPath  = outLicPath;

    hfdi = FDICreate(CabAlloc, CabFree, CabOpen, CabRead, CabWrite, CabClose, CabSeek, cpuUNKNOWN, &erf);
    if (hfdi)
    {
        FDICopy(hfdi, cabNameA, cabDirA, 0, CabNotify, NULL, &ctx);
        FDIDestroy(hfdi);
    }

    DeleteFileW(cabW);
    return ctx.gotExe;
}

#endif /* CAB_EXTRACT_H */

