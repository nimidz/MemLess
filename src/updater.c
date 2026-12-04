#include <windows.h>
#include <winhttp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "updater.h"

#define MEMLESS_VER_MAJOR 1
#define MEMLESS_VER_MINOR 0
#define MEMLESS_VER_PATCH 0

#ifndef WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2
#define WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2 0x00000800
#endif
#ifndef WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_1
#define WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_1 0x00000200
#endif
#ifndef WINHTTP_FLAG_SECURE_PROTOCOL_TLS1
#define WINHTTP_FLAG_SECURE_PROTOCOL_TLS1 0x00000080
#endif

static BOOL ParseSemVer(const char *tag, int *maj, int *min, int *pat)
{
    int a = 0, b = 0, c = 0;
    if (!tag)
        return FALSE;
    if (*tag == 'v' || *tag == 'V')
        tag++;
    if (sscanf(tag, "%d.%d.%d", &a, &b, &c) >= 2)
    {
        *maj = a;
        *min = b;
        *pat = c;
        return TRUE;
    }
    return FALSE;
}

static BOOL IsRemoteNewer(const char *tag)
{
    int maj = 0, min = 0, pat = 0;
    if (!ParseSemVer(tag, &maj, &min, &pat))
        return FALSE;
    if (maj != MEMLESS_VER_MAJOR)
        return maj > MEMLESS_VER_MAJOR;
    if (min != MEMLESS_VER_MINOR)
        return min > MEMLESS_VER_MINOR;
    return pat > MEMLESS_VER_PATCH;
}

static BOOL ExtractJsonTagName(const char *json, char *outTag, size_t outCap)
{
    const char *p = strstr(json, "\"tag_name\"");
    const char *q1, *q2;
    size_t len;

    if (!p)
        return FALSE;
    p = strchr(p + 10, ':');
    if (!p)
        return FALSE;
    q1 = strchr(p, '\"');
    if (!q1)
        return FALSE;
    q1++;
    q2 = strchr(q1, '\"');
    if (!q2)
        return FALSE;

    len = (size_t)(q2 - q1);
    if (len == 0 || len >= outCap)
        return FALSE;
    memcpy(outTag, q1, len);
    outTag[len] = '\0';
    return TRUE;
}

typedef struct _UpdateCheckParam
{
    HWND hwndNotify;
    BOOL manual;
} UpdateCheckParam;

static DWORD WINAPI UpdateCheckThread(LPVOID param)
{
    UpdateCheckParam *ucp = (UpdateCheckParam *)param;
    HWND hwndNotify = ucp ? ucp->hwndNotify : NULL;
    BOOL manual = ucp ? ucp->manual : FALSE;
    HINTERNET hSession = NULL, hConnect = NULL, hRequest = NULL;
    DWORD protocols =
        WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2 | WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_1 | WINHTTP_FLAG_SECURE_PROTOCOL_TLS1;
    BOOL ok = FALSE;
    char buf[8192];
    DWORD total = 0, avail = 0, read = 0;
    char tag[64] = {0};
    BOOL parsed = FALSE;

    if (ucp)
        free(ucp);
    if (!manual)
        Sleep(2500);
    if (!IsWindow(hwndNotify))
        return 0;

    hSession = WinHttpOpen(L"MemLess/1.0.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME,
                           WINHTTP_NO_PROXY_BYPASS, 0);
    if (!hSession)
        goto cleanup;

    if (!WinHttpSetOption(hSession, WINHTTP_OPTION_SECURE_PROTOCOLS, &protocols, sizeof(protocols)))
    {
        protocols = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1;
        WinHttpSetOption(hSession, WINHTTP_OPTION_SECURE_PROTOCOLS, &protocols, sizeof(protocols));
    }

    hConnect = WinHttpConnect(hSession, L"api.github.com", INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (!hConnect)
        goto cleanup;

    hRequest = WinHttpOpenRequest(hConnect, L"GET", L"/repos/nimidz/memless/releases/latest", NULL, WINHTTP_NO_REFERER,
                                  WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
    if (!hRequest)
        goto cleanup;

    WinHttpAddRequestHeaders(hRequest, L"Accept: application/vnd.github+json\r\n", (DWORD)-1, WINHTTP_ADDREQ_FLAG_ADD);

    ok = WinHttpSendRequest(hRequest, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0);
    if (ok)
        ok = WinHttpReceiveResponse(hRequest, NULL);
    if (!ok)
        goto cleanup;

    while (total + 1 < sizeof(buf))
    {
        if (!WinHttpQueryDataAvailable(hRequest, &avail) || avail == 0)
            break;
        if (avail > sizeof(buf) - 1 - total)
            avail = (DWORD)(sizeof(buf) - 1 - total);
        if (!WinHttpReadData(hRequest, buf + total, avail, &read) || read == 0)
            break;
        total += read;
    }
    buf[total] = '\0';

    parsed = ExtractJsonTagName(buf, tag, sizeof(tag));
    if (parsed)
    {
        if (IsRemoteNewer(tag))
        {
            int wlen = MultiByteToWideChar(CP_UTF8, 0, tag, -1, NULL, 0);
            if (wlen > 0)
            {
                WCHAR *wtag = (WCHAR *)malloc((size_t)wlen * sizeof(WCHAR));
                if (wtag)
                {
                    MultiByteToWideChar(CP_UTF8, 0, tag, -1, wtag, wlen);
                    if (!PostMessageW(hwndNotify, WM_APP_UPDATE_FOUND, 0, (LPARAM)wtag))
                        free(wtag);
                }
            }
        }
        else if (manual)
        {
            PostMessageW(hwndNotify, WM_APP_UPDATE_NONE, 0, 0);
        }
    }
    else if (manual)
    {
        PostMessageW(hwndNotify, WM_APP_UPDATE_ERR, 0, 0);
    }

cleanup:
    if ((!ok || !parsed) && manual && IsWindow(hwndNotify))
    {
        if (!ok)
            PostMessageW(hwndNotify, WM_APP_UPDATE_ERR, 0, 0);
    }
    if (hRequest)
        WinHttpCloseHandle(hRequest);
    if (hConnect)
        WinHttpCloseHandle(hConnect);
    if (hSession)
        WinHttpCloseHandle(hSession);
    return 0;
}

static void StartCheckInternal(HWND hwndNotify, BOOL manual)
{
    UpdateCheckParam *ucp = (UpdateCheckParam *)malloc(sizeof(UpdateCheckParam));
    HANDLE hThread;
    if (!ucp)
        return;
    ucp->hwndNotify = hwndNotify;
    ucp->manual = manual;
    hThread = CreateThread(NULL, 0, UpdateCheckThread, (LPVOID)ucp, 0, NULL);
    if (hThread)
        CloseHandle(hThread);
    else
        free(ucp);
}

void Updater_StartBackgroundCheck(HWND hwndNotify)
{
    StartCheckInternal(hwndNotify, FALSE);
}

void Updater_CheckNow(HWND hwndNotify)
{
    StartCheckInternal(hwndNotify, TRUE);
}
