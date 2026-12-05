#ifndef METRICS_H
#define METRICS_H

#include "common.h"

// Bộ đếm số phép toán và bộ nhớ tiêu thụ của từng cấu trúc Heap
typedef struct {
    uint64_t inserts;          // Số lần gọi Insert
    uint64_t extract_mins;     // Số lần gọi Extract-Min
    uint64_t decrease_keys;    // Số lần thực sự gọi Decrease-Key (d[u]+w < d[v])
    uint64_t edge_checks;      // Tổng số cạnh đã duyệt qua trong vòng lặp kề

    // Đếm số thao tác cơ bản bên trong cấu trúc dữ liệu để ước lượng hằng số ẩn C
    uint64_t key_comparisons;  // Số phép so sánh khóa giữa các nút trong Heap
    uint64_t swaps_or_links;   // Binary: số lần swap; Fib: số lần nối/FIB-HEAP-LINK
    uint64_t consolidates;     // Fib: số bước quét mảng bậc A[] trong CONSOLIDATE
    uint64_t cuts;             // Fib: tổng số lần gọi CUT
    uint64_t cascading_cuts;   // Fib: số lần cắt dây chuyền do mark[y] == 1

    size_t bytes_per_node;     // Kích thước lý thuyết/thực tế mỗi nút (byte)
    size_t peak_memory_bytes;  // Tổng bộ nhớ đỉnh cấp phát cho cấu trúc Heap (byte)
    double elapsed_ms;         // Thời gian chạy thuật toán Dijkstra (mili-giây)
} HeapMetrics;

void metrics_init(HeapMetrics *m);
void metrics_accumulate(HeapMetrics *dst, const HeapMetrics *src);
void metrics_average(HeapMetrics *m, int count);
uint64_t metrics_total_ops(const HeapMetrics *m);
double metrics_const_binary(const HeapMetrics *m, int V, int E);
double metrics_const_fib(const HeapMetrics *m, int V, int E);

#endif // METRICS_H
