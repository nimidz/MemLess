#ifndef BENCHMARK_H
#define BENCHMARK_H

#include <windows.h>

#define BENCH_MODE_HOLD   0
#define BENCH_MODE_STRESS 1

typedef struct _BenchmarkStatus {
    BOOL      running;
    BOOL      completed;
    int       mode;
    ULONGLONG allocatedBytes;
    double    bandwidthGBs;
    ULONGLONG errors;
    DWORD     elapsedSec;
    DWORD     remainingSec;
} BenchmarkStatus;

/**
 * Starts the RAM benchmark on a background thread.
 * Returns FALSE if already running or invalid parameters.
 */
BOOL Benchmark_Start(DWORD targetPercent, DWORD durationMin, int mode);

/**
 * Signals the benchmark thread to stop and waits for cleanup.
 */
void Benchmark_Stop(void);

/**
 * Copies the current live benchmark status into `out`.
 */
void Benchmark_GetStatus(BenchmarkStatus *out);

#endif /* BENCHMARK_H */

