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
#define WINHTTP_FLAG_SECURE_PROTOCOL_TLS1   0x00000080
#endif

static BOOL ParseSemVerW(LPCWSTR tag, int *maj, int *min, int *pat)
{
    int a = 0, b = 0, c = 0;
    if (!tag) return FALSE;
    if (*tag == L'v' || *tag == L'V') tag++;
    if (swscanf(tag, L"%d.%d.%d", &a, &b, &c) >= 2) {
        *maj = a;
        *min = b;
        *pat = c;
        return TRUE;
    }
    return FALSE;
}

static BOOL IsRemoteNewerW(LPCWSTR tag)
{
    int maj = 0, min = 0, pat = 0;
    if (!ParseSemVerW(tag, &maj, &min, &pat))
        return FALSE;
    if (maj != MEMLESS_VER_MAJOR) return maj > MEMLESS_VER_MAJOR;
    if (min != MEMLESS_VER_MINOR) return min > MEMLESS_VER_MINOR;
    return pat > MEMLESS_VER_PATCH;
}

typedef struct _UpdateCheckParam {
    HWND hwndNotify;
    BOOL manual;
} UpdateCheckParam;

static DWORD WINAPI UpdateCheckThread(LPVOID param)
{
    UpdateCheckParam *ucp = (UpdateCheckParam *)param;
    HWND hwndNotify = ucp ? ucp->hwndNotify : NULL;
    BOOL manual = ucp ? ucp->manual : FALSE;
    HINTERNET hSession = NULL, hConnect = NULL, hRequest = NULL;
    DWORD protocols = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2 |
                      WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_1 |
                      WINHTTP_FLAG_SECURE_PROTOCOL_TLS1;
    DWORD redirPolicy = WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
    BOOL ok = FALSE;
    BOOL parsed = FALSE;
    WCHAR loc[512] = {0};
    DWORD locSz = sizeof(loc);

    if (ucp) free(ucp);
    if (!manual) Sleep(2500);
    if (!IsWindow(hwndNotify)) return 0;

    hSession = WinHttpOpen(L"MemLess/1.0.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                           WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!hSession) goto cleanup;

    if (!WinHttpSetOption(hSession, WINHTTP_OPTION_SECURE_PROTOCOLS, &protocols, sizeof(protocols))) {
        protocols = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1;
        WinHttpSetOption(hSession, WINHTTP_OPTION_SECURE_PROTOCOLS, &protocols, sizeof(protocols));
    }

    hConnect = WinHttpConnect(hSession, L"github.com", INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (!hConnect) goto cleanup;

    hRequest = WinHttpOpenRequest(hConnect, L"GET", L"/nimidz/MemLess/releases/latest",
                                  NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                  WINHTTP_FLAG_SECURE);
    if (!hRequest) goto cleanup;

    WinHttpSetOption(hRequest, WINHTTP_OPTION_REDIRECT_POLICY, &redirPolicy, sizeof(redirPolicy));

    ok = WinHttpSendRequest(hRequest, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                            WINHTTP_NO_REQUEST_DATA, 0, 0, 0);
    if (ok) ok = WinHttpReceiveResponse(hRequest, NULL);
    if (!ok) goto cleanup;

    if (WinHttpQueryHeaders(hRequest, WINHTTP_QUERY_LOCATION, WINHTTP_HEADER_NAME_BY_INDEX,
                            loc, &locSz, WINHTTP_NO_HEADER_INDEX))
    {
        LPCWSTR tagPtr = wcsstr(loc, L"/releases/tag/");
        if (tagPtr)
        {
            tagPtr += 14;
            if (*tagPtr)
            {
                parsed = TRUE;
                if (IsRemoteNewerW(tagPtr))
                {
                    size_t len = wcslen(tagPtr) + 1;
                    WCHAR *wtag = (WCHAR *)malloc(len * sizeof(WCHAR));
                    if (wtag)
                    {
                        wcscpy(wtag, tagPtr);
                        if (!PostMessageW(hwndNotify, WM_APP_UPDATE_FOUND, 0, (LPARAM)wtag))
                            free(wtag);
                    }
                }
                else if (manual)
                {
                    PostMessageW(hwndNotify, WM_APP_UPDATE_NONE, 0, 0);
                }
            }
        }
    }

    if (!parsed && manual)
        PostMessageW(hwndNotify, WM_APP_UPDATE_ERR, 0, 0);

cleanup:
    if (!ok && manual && IsWindow(hwndNotify))
        PostMessageW(hwndNotify, WM_APP_UPDATE_ERR, 0, 0);
    if (hRequest) WinHttpCloseHandle(hRequest);
    if (hConnect) WinHttpCloseHandle(hConnect);
    if (hSession) WinHttpCloseHandle(hSession);
    return 0;
}

static void StartCheckInternal(HWND hwndNotify, BOOL manual)
{
    UpdateCheckParam *ucp = (UpdateCheckParam *)malloc(sizeof(UpdateCheckParam));
    HANDLE hThread;
    if (!ucp) return;
    ucp->hwndNotify = hwndNotify;
    ucp->manual = manual;
    hThread = CreateThread(NULL, 0, UpdateCheckThread, (LPVOID)ucp, 0, NULL);
    if (hThread) CloseHandle(hThread);
    else free(ucp);
}

void Updater_StartBackgroundCheck(HWND hwndNotify)
{
    StartCheckInternal(hwndNotify, FALSE);
}

void Updater_CheckNow(HWND hwndNotify)
{
    StartCheckInternal(hwndNotify, TRUE);
}
