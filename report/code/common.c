// ======================================================================================
// core/common.c — Cài đặt các tiện ích dùng chung của lõi (mô tả ở core/common.h).
// ======================================================================================
#include "common.h"

#include <stdarg.h>   // va_list: đọc danh sách tham số thay đổi của core_fail
#include <stdio.h>    // fprintf, vfprintf, fflush
#include <stdlib.h>   // malloc, calloc, exit
#include <string.h>   // memset

// Biến toàn cục "chuông báo" sự kiện heap. Ban đầu không gắn hàm nào (NULL).
heap_event_fn_t g_heap_event = NULL;

// stats_reset — đặt mọi bộ đếm về 0.
// memset ghi giá trị 0 vào từng byte của struct; với các trường số nguyên điều đó đúng bằng 0.
void stats_reset(op_stats_t *s) {
    memset(s, 0, sizeof(*s));
}

// core_alloc — malloc có kiểm tra (xem common.h).
void *core_alloc(size_t bytes, const char *what) {
    // Bước 1: xin bộ nhớ. "bytes ? bytes : 1": malloc(0) có thể trả về NULL, ta luôn xin >= 1 byte.
    void *p = malloc(bytes ? bytes : 1);
    // Bước 2: hết bộ nhớ thì báo rõ vùng nhớ nào và dừng (mã 2 = hết bộ nhớ).
    if (p == NULL) {
        fflush(stdout);   // in hết những gì đang chờ ở stdout trước, để thông báo lỗi xuất hiện sau cùng
        fprintf(stderr, "ERROR Khong du bo nho khi cap phat %s (%zu byte)\n", what, bytes);
        exit(2);
    }
    return p;
}

// core_calloc — calloc có kiểm tra (xem common.h).
void *core_calloc(size_t count, size_t size, const char *what) {
    void *p = calloc(count ? count : 1, size ? size : 1);
    if (p == NULL) {
        fflush(stdout);
        fprintf(stderr, "ERROR Khong du bo nho khi cap phat %s (%zu x %zu byte)\n", what, count, size);
        exit(2);
    }
    return p;
}

// core_fail — in thông báo lỗi lập trình rồi dừng với mã 3 (xem common.h).
void core_fail(const char *fmt, ...) {
    va_list ap;                 // "con trỏ" duyệt các tham số đứng sau fmt
    fflush(stdout);
    fprintf(stderr, "ERROR ");
    va_start(ap, fmt);          // bắt đầu đọc các tham số sau fmt
    vfprintf(stderr, fmt, ap);  // in như printf nhưng nhận danh sách tham số ap
    va_end(ap);
    fprintf(stderr, "\n");
    exit(3);
}
