/* ======================================================================================
 * tools/graphlib/util.c — Cài đặt các tiện ích (mô tả ở util.h).
 * ====================================================================================== */
#include "util.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
  #include <windows.h>
  #include <psapi.h>
#else
  #include <time.h>
  #include <sys/resource.h>
#endif

/* In "<prefix> <nội dung>" trên một dòng rồi fflush. */
void emit(const char *prefix, const char *fmt, ...) {
    va_list ap;
    printf("%s ", prefix);
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
    printf("\n");
    fflush(stdout);
}

/* Duyệt argv từ vị trí 1 (vị trí 0 là tên chương trình); "i + 1 < argc" để luôn có giá trị đứng sau. */
const char *arg_str(int argc, char **argv, const char *name, const char *def) {
    for (int i = 1; i + 1 < argc; i++)
        if (strcmp(argv[i], name) == 0)
            return argv[i + 1];
    return def;
}

long long arg_int(int argc, char **argv, const char *name, long long def) {
    const char *s = arg_str(argc, argv, name, NULL);
    return s ? strtoll(s, NULL, 10) : def;
}

/* Thời gian tăng đơn điệu (không bị ảnh hưởng khi người dùng chỉnh đồng hồ hệ thống). */
double now_ms(void) {
#ifdef _WIN32
    static LARGE_INTEGER freq;               /* tần số bộ đếm, chỉ cần hỏi một lần */
    LARGE_INTEGER t;
    if (freq.QuadPart == 0) QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&t);
    return (double)t.QuadPart * 1000.0 / (double)freq.QuadPart;
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1.0e6;
#endif
}

/* Bộ nhớ vật lý đỉnh (peak working set / max RSS) của tiến trình, đơn vị MB. */
double peak_rss_mb(void) {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc)))
        return (double)pmc.PeakWorkingSetSize / (1024.0 * 1024.0);
    return 0.0;
#else
    struct rusage ru;
    getrusage(RUSAGE_SELF, &ru);
    return (double)ru.ru_maxrss / 1024.0;     /* Linux: ru_maxrss tính bằng KB */
#endif
}

/* SplitMix64 (Steele, Lea, Flood 2014): cộng một hằng số "vàng" rồi trộn bit. */
uint64_t rng_next(uint64_t *state) {
    uint64_t z = (*state += 0x9E3779B97F4A7C15ULL);   /* Bước 1: cộng hằng số vàng */
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;      /* Bước 2: trộn bit lần 1 */
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;      /* Bước 3: trộn bit lần 2 */
    return z ^ (z >> 31);                             /* Bước 4: trộn lần cuối */
}

/* Số nguyên trong [0, n) bằng phép chia lấy dư; sai lệch không đáng kể vì n << 2^64. */
uint64_t rng_below(uint64_t *state, uint64_t n) {
    return rng_next(state) % n;
}

/* Số thực trong [0, 1): lấy 53 bit cao (đúng độ chính xác của double). */
double rng_unit(uint64_t *state) {
    return (double)(rng_next(state) >> 11) * 0x1.0p-53;
}
