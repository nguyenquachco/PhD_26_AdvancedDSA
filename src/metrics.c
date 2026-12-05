#include "metrics.h"
#include <string.h>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

double now_ms(void) {
    static LARGE_INTEGER freq;
    static int initialized = 0;
    LARGE_INTEGER counter;
    if (!initialized) {
        QueryPerformanceFrequency(&freq);
        initialized = 1;
    }
    QueryPerformanceCounter(&counter);
    return (double)counter.QuadPart * 1000.0 / (double)freq.QuadPart;
}
#else
#include <time.h>

double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
}
#endif

void rng_seed(RngState *rng, uint64_t seed) {
    rng->state = (seed == 0) ? 0x9E3779B97F4A7C15ULL : seed;
}

uint64_t rng_next_u64(RngState *rng) {
    uint64_t x = rng->state;
    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    rng->state = x;
    return x * 0x2545F4914F6CDD1DULL;
}

double rng_next_double(RngState *rng) {
    return (double)(rng_next_u64(rng) >> 11) * (1.0 / 9007199254740992.0);
}

int rng_next_int(RngState *rng, int min_v, int max_v) {
    if (max_v <= min_v) return min_v;
    uint64_t span = (uint64_t)(max_v - min_v + 1);
    return min_v + (int)(rng_next_u64(rng) % span);
}

void metrics_init(HeapMetrics *m) {
    if (m) {
        memset(m, 0, sizeof(HeapMetrics));
    }
}

void metrics_accumulate(HeapMetrics *dst, const HeapMetrics *src) {
    if (!dst || !src) return;
    dst->inserts += src->inserts;
    dst->extract_mins += src->extract_mins;
    dst->decrease_keys += src->decrease_keys;
    dst->edge_checks += src->edge_checks;
    dst->key_comparisons += src->key_comparisons;
    dst->swaps_or_links += src->swaps_or_links;
    dst->consolidates += src->consolidates;
    dst->cuts += src->cuts;
    dst->cascading_cuts += src->cascading_cuts;
    dst->bytes_per_node = src->bytes_per_node;
    if (src->peak_memory_bytes > dst->peak_memory_bytes) {
        dst->peak_memory_bytes = src->peak_memory_bytes;
    }
    dst->elapsed_ms += src->elapsed_ms;
}

void metrics_average(HeapMetrics *m, int count) {
    if (!m || count <= 1) return;
    m->inserts /= (uint64_t)count;
    m->extract_mins /= (uint64_t)count;
    m->decrease_keys /= (uint64_t)count;
    m->edge_checks /= (uint64_t)count;
    m->key_comparisons /= (uint64_t)count;
    m->swaps_or_links /= (uint64_t)count;
    m->consolidates /= (uint64_t)count;
    m->cuts /= (uint64_t)count;
    m->cascading_cuts /= (uint64_t)count;
    m->elapsed_ms /= (double)count;
}

uint64_t metrics_total_ops(const HeapMetrics *m) {
    if (!m) return 0;
    return m->key_comparisons + m->swaps_or_links + m->consolidates + m->cuts;
}

double metrics_const_binary(const HeapMetrics *m, int V, int E) {
    double logv = log2((V > 2) ? (double)V : 2.0);
    double denom = ((double)V + (double)E) * logv;
    if (denom <= 0.0) return 0.0;
    return (double)metrics_total_ops(m) / denom;
}

double metrics_const_fib(const HeapMetrics *m, int V, int E) {
    double logv = log2((V > 2) ? (double)V : 2.0);
    double denom = (double)E + (double)V * logv;
    if (denom <= 0.0) return 0.0;
    return (double)metrics_total_ops(m) / denom;
}
