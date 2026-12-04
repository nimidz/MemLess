#include "benchmark.h"
#include "memory.h"
#include <stdio.h>
#include <stdlib.h>

#define BENCH_CHUNK_SIZE (16ULL * 1024ULL * 1024ULL) /* 16 MB per chunk */
#define BENCH_MAX_CHUNKS 4096

typedef struct _BenchParams {
    DWORD targetPercent;
    DWORD durationSec;
    int   mode;
} BenchParams;

static HANDLE          g_hThread = NULL;
static volatile LONG   g_stopFlag = 0;
static CRITICAL_SECTION g_cs;
static BOOL            g_csInit = FALSE;
static BenchmarkStatus g_status;

static void EnsureCs(void)
{
    if (!g_csInit) {
        InitializeCriticalSection(&g_cs);
        ZeroMemory(&g_status, sizeof(g_status));
        g_csInit = TRUE;
    }
}

static DWORD WINAPI BenchmarkThreadProc(LPVOID param)
{
    BenchParams bp = *(BenchParams *)param;
    free(param);

    MemSnapshot snap;
    LPVOID *chunks = NULL;
    int chunkCount = 0;
    int maxChunks = 0;
    ULONGLONG totalAllocated = 0;
    ULONGLONG errors = 0;
    DWORD startTick = GetTickCount();
    LARGE_INTEGER freq, t0, t1;
    ULONGLONG pass = 0;
    int i;

    QueryPerformanceFrequency(&freq);
    chunks = (LPVOID *)calloc(BENCH_MAX_CHUNKS, sizeof(LPVOID));

    if (chunks && GetMemorySnapshot(&snap)) {
        ULONGLONG targetUsed = (snap.physTotal * (ULONGLONG)bp.targetPercent) / 100ULL;
        ULONGLONG reserveMargin = 256ULL * 1024ULL * 1024ULL;
        ULONGLONG maxSafeAlloc = (snap.physAvail > reserveMargin) ? (snap.physAvail - reserveMargin) : 0;
        ULONGLONG wantAlloc = (targetUsed > snap.physUsed) ? (targetUsed - snap.physUsed) : 0;

        if (wantAlloc > maxSafeAlloc) wantAlloc = maxSafeAlloc;
        maxChunks = (int)(wantAlloc / BENCH_CHUNK_SIZE);
        if (maxChunks > BENCH_MAX_CHUNKS) maxChunks = BENCH_MAX_CHUNKS;

        for (i = 0; i < maxChunks && !InterlockedCompareExchange(&g_stopFlag, 0, 0); i++) {
            LPVOID p = VirtualAlloc(NULL, (SIZE_T)BENCH_CHUNK_SIZE, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
            if (!p) break;

            /* Touch every 4KB page so Windows commits it to physical RAM */
            {
                volatile BYTE *pb = (volatile BYTE *)p;
                SIZE_T off;
                for (off = 0; off < (SIZE_T)BENCH_CHUNK_SIZE; off += 4096) {
                    pb[off] = (BYTE)(i & 0xFF);
                }
            }

            chunks[chunkCount++] = p;
            totalAllocated += BENCH_CHUNK_SIZE;

            EnterCriticalSection(&g_cs);
            g_status.allocatedBytes = totalAllocated;
            LeaveCriticalSection(&g_cs);
        }
    }

    while (!InterlockedCompareExchange(&g_stopFlag, 0, 0)) {
        DWORD now = GetTickCount();
        DWORD elapsed = (now - startTick) / 1000U;
        if (elapsed >= bp.durationSec)
            break;

        EnterCriticalSection(&g_cs);
        g_status.elapsedSec   = elapsed;
        g_status.remainingSec = bp.durationSec - elapsed;
        LeaveCriticalSection(&g_cs);

        if (bp.mode == BENCH_MODE_HOLD || chunkCount == 0) {
            Sleep(200);
        } else {
            /* Stress & Verify (OCCT-style read/write + pattern verification) */
            ULONGLONG passBytes = 0;
            double passSec = 0.0;

            QueryPerformanceCounter(&t0);
            for (i = 0; i < chunkCount && !InterlockedCompareExchange(&g_stopFlag, 0, 0); i++) {
                ULONGLONG *qw = (ULONGLONG *)chunks[i];
                SIZE_T count = (SIZE_T)(BENCH_CHUNK_SIZE / sizeof(ULONGLONG));
                ULONGLONG seed = 0xA5A55A5A3C3CC3C3ULL ^ pass ^ (ULONGLONG)i;
                SIZE_T j;

                for (j = 0; j < count; j++) {
                    qw[j] = seed ^ (ULONGLONG)j;
                }
                for (j = 0; j < count; j++) {
                    if (qw[j] != (seed ^ (ULONGLONG)j)) {
                        errors++;
                    }
                }
                passBytes += BENCH_CHUNK_SIZE * 2ULL; /* 1 write + 1 read pass */

                /* Update elapsed time during long passes */
                now = GetTickCount();
                elapsed = (now - startTick) / 1000U;
                if (elapsed >= bp.durationSec)
                    break;
            }
            QueryPerformanceCounter(&t1);

            passSec = (freq.QuadPart > 0) ? ((double)(t1.QuadPart - t0.QuadPart) / (double)freq.QuadPart) : 0.0;
            {
                double gbPerSec = (passSec > 0.001) ? (((double)passBytes / (1024.0 * 1024.0 * 1024.0)) / passSec) : 0.0;
                EnterCriticalSection(&g_cs);
                g_status.bandwidthGBs = gbPerSec;
                g_status.errors       = errors;
                g_status.elapsedSec   = elapsed;
                g_status.remainingSec = (bp.durationSec > elapsed) ? (bp.durationSec - elapsed) : 0;
                LeaveCriticalSection(&g_cs);
            }
            pass++;
        }
    }

    if (chunks) {
        for (i = 0; i < chunkCount; i++) {
            if (chunks[i]) VirtualFree(chunks[i], 0, MEM_RELEASE);
        }
        free(chunks);
    }

    EnterCriticalSection(&g_cs);
    g_status.running      = FALSE;
    g_status.completed    = TRUE;
    g_status.allocatedBytes = 0;
    g_status.remainingSec = 0;
    LeaveCriticalSection(&g_cs);

    return 0;
}

BOOL Benchmark_Start(DWORD targetPercent, DWORD durationMin, int mode)
{
    BenchParams *bp;

    EnsureCs();

    EnterCriticalSection(&g_cs);
    if (g_status.running) {
        LeaveCriticalSection(&g_cs);
        return FALSE;
    }
    if (g_hThread) {
        CloseHandle(g_hThread);
        g_hThread = NULL;
    }

    if (targetPercent < 10) targetPercent = 10;
    if (targetPercent > 95) targetPercent = 95;
    if (durationMin < 1) durationMin = 1;
    if (durationMin > 60) durationMin = 60;

    ZeroMemory(&g_status, sizeof(g_status));
    g_status.running      = TRUE;
    g_status.mode         = mode;
    g_status.remainingSec = durationMin * 60U;
    LeaveCriticalSection(&g_cs);

    bp = (BenchParams *)malloc(sizeof(BenchParams));
    if (!bp) {
        EnterCriticalSection(&g_cs);
        g_status.running = FALSE;
        LeaveCriticalSection(&g_cs);
        return FALSE;
    }
    bp->targetPercent = targetPercent;
    bp->durationSec   = durationMin * 60U;
    bp->mode          = mode;

    InterlockedExchange(&g_stopFlag, 0);
    g_hThread = CreateThread(NULL, 0, BenchmarkThreadProc, bp, 0, NULL);
    if (!g_hThread) {
        free(bp);
        EnterCriticalSection(&g_cs);
        g_status.running = FALSE;
        LeaveCriticalSection(&g_cs);
        return FALSE;
    }

    return TRUE;
}

void Benchmark_Stop(void)
{
    EnsureCs();
    InterlockedExchange(&g_stopFlag, 1);
    if (g_hThread) {
        WaitForSingleObject(g_hThread, 5000);
        CloseHandle(g_hThread);
        g_hThread = NULL;
    }
}

void Benchmark_GetStatus(BenchmarkStatus *out)
{
    if (!out) return;
    EnsureCs();
    EnterCriticalSection(&g_cs);
    *out = g_status;
    LeaveCriticalSection(&g_cs);
}

