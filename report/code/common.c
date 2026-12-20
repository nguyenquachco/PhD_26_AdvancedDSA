/* ======================================================================================
 * common.c — Cài đặt các tiện ích dùng chung (xem mô tả trong common.h).
 * ====================================================================================== */
#include "common.h"

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>

#ifdef _WIN32
  #include <windows.h>
  #include <psapi.h>
#else
  #include <time.h>
  #include <sys/resource.h>
#endif

/* --------------------------------------------------------------------------------------
 * Bộ đếm
 * -------------------------------------------------------------------------------------- */

/* Đặt mọi bộ đếm về 0 (kể cả bộ nhớ heap). Gọi trước mỗi lần chạy Dijkstra. */
void stats_reset(OpStats *s) {
    memset(s, 0, sizeof(*s));
}

/* Heap vừa cấp phát thêm `bytes` byte: tăng mức đang dùng và cập nhật mức đỉnh. */
void stats_alloc(OpStats *s, size_t bytes) {
    s->heap_bytes_cur += bytes;
    if (s->heap_bytes_cur > s->heap_bytes_peak)
        s->heap_bytes_peak = s->heap_bytes_cur;
}

/* Heap vừa giải phóng `bytes` byte: chỉ giảm mức đang dùng (mức đỉnh giữ nguyên). */
void stats_free(OpStats *s, size_t bytes) {
    s->heap_bytes_cur -= bytes;
}

/* --------------------------------------------------------------------------------------
 * SplitMix64 (Steele, Lea, Flood 2014)
 *
 * Trạng thái là một số 64-bit duy nhất. Mỗi lần gọi: cộng một hằng số "vàng" rồi trộn bit.
 * TẠI SAO tự viết thay vì dùng rand(): rand() của các trình biên dịch/hệ điều hành khác
 * nhau cho dãy số khác nhau, còn SplitMix64 cho kết quả GIỐNG HỆT trên mọi máy -> mọi đồ
 * thị sinh ngẫu nhiên (theo seed) đều tái lập được.
 * -------------------------------------------------------------------------------------- */
uint64_t rng_next(uint64_t *state) {
    uint64_t z = (*state += 0x9E3779B97F4A7C15ULL);   /* Bước 1: cộng hằng số vàng */
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;      /* Bước 2: trộn bit (lần 1) */
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;      /* Bước 3: trộn bit (lần 2) */
    return z ^ (z >> 31);                             /* Bước 4: trộn lần cuối */
}

/* Số nguyên ngẫu nhiên trong [0, n). Dùng phép chia lấy dư.
 * Sai lệch (modulo bias) không đáng kể vì n << 2^64 trong mọi trường hợp của dự án. */
uint64_t rng_below(uint64_t *state, uint64_t n) {
    return rng_next(state) % n;
}

/* Số thực ngẫu nhiên trong [0, 1): lấy 53 bit cao (đúng độ chính xác của double). */
double rng_unit(uint64_t *state) {
    return (double)(rng_next(state) >> 11) * 0x1.0p-53;
}

/* --------------------------------------------------------------------------------------
 * Đồng hồ và bộ nhớ
 * -------------------------------------------------------------------------------------- */

/* Thời gian tăng đơn điệu (không bị ảnh hưởng khi người dùng chỉnh đồng hồ hệ thống). */
double now_ms(void) {
#ifdef _WIN32
    static LARGE_INTEGER freq;               /* tần số đếm, chỉ cần hỏi 1 lần */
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

/* --------------------------------------------------------------------------------------
 * Cấp phát có kiểm tra
 * -------------------------------------------------------------------------------------- */

/* malloc; nếu hết bộ nhớ thì báo lỗi rõ ràng (GUI sẽ hiện) rồi thoát với mã 2. */
void *xmalloc(size_t bytes, const char *what) {
    void *p = malloc(bytes ? bytes : 1);
    if (!p) {
        emit("ERROR", "Khong du bo nho khi cap phat %s (%zu byte)", what, bytes);
        exit(2);
    }
    return p;
}

/* calloc (bộ nhớ được xóa về 0) có kiểm tra tương tự. */
void *xcalloc(size_t count, size_t size, const char *what) {
    void *p = calloc(count ? count : 1, size ? size : 1);
    if (!p) {
        emit("ERROR", "Khong du bo nho khi cap phat %s (%zu x %zu byte)", what, count, size);
        exit(2);
    }
    return p;
}

/* --------------------------------------------------------------------------------------
 * Giao thức với GUI
 * -------------------------------------------------------------------------------------- */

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

/* --------------------------------------------------------------------------------------
 * Ghi vết từng bước
 * -------------------------------------------------------------------------------------- */

int g_trace = 0;

/* In một dòng JSON mô tả một sự kiện (chỉ được gọi khi g_trace != 0). */
void trace_event(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
    printf("\n");
}

/* --------------------------------------------------------------------------------------
 * Đọc tham số dòng lệnh
 * -------------------------------------------------------------------------------------- */

/* Tìm "--name" trong argv, trả về giá trị đứng ngay sau nó; không thấy thì trả về def. */
const char *arg_str(int argc, char **argv, const char *name, const char *def) {
    for (int i = 1; i + 1 < argc; i++)
        if (strcmp(argv[i], name) == 0)
            return argv[i + 1];
    return def;
}

/* Như arg_str nhưng đổi sang số nguyên. */
long long arg_int(int argc, char **argv, const char *name, long long def) {
    const char *s = arg_str(argc, argv, name, NULL);
    return s ? strtoll(s, NULL, 10) : def;
}
