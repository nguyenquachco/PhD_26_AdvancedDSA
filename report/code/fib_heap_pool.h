#ifndef FIB_HEAP_POOL_H
#define FIB_HEAP_POOL_H

#include "metrics.h"

// Nút Fibonacci Heap cải tiến theo ý tưởng nghiên cứu thêm trong Problems.md:
//   Thay 4 con trỏ 8-byte bằng 4 chỉ số nguyên int32_t 4-byte (-1 biểu diễn NIL)
//   nằm trên 1 mảng liên tục cấp phát 1 lần duy nhất (Arena/Pool).
//   key (8B) + parent/child/left/right (16B) + vertex (4B) + degree/mark/in_heap/pad (4B)
//   => sizeof(FibNodePool) == ĐÚNG 32 BYTE (giảm 1/3 struct so với 48B và nạp gọn 2 nút/dòng cache 64B).
typedef struct {
    double key;        // 8 byte: khóa khoảng cách d[v]
    int32_t parent;    // 4 byte: chỉ số nút cha (-1 = NIL)
    int32_t child;     // 4 byte: chỉ số một nút con bất kỳ (-1 = NIL)
    int32_t left;      // 4 byte: chỉ số anh em trái trong vòng tròn
    int32_t right;     // 4 byte: chỉ số anh em phải trong vòng tròn
    int32_t vertex;    // 4 byte: chỉ số đỉnh (trùng vị trí trong mảng pool[])
    uint8_t degree;    // 1 byte: bậc của nút
    uint8_t mark;      // 1 byte: cờ đánh dấu (0 hoặc 1)
    uint8_t in_heap;   // 1 byte: cờ xác nhận nút đang nằm trong Heap
    uint8_t _pad;      // 1 byte: đệm căn lề cho tròn 32 byte
} FibNodePool;

typedef struct {
    FibNodePool *pool; // Mảng liên tục kích thước V, đỉnh v nằm trực tiếp tại pool[v]
    int32_t min_idx;   // Chỉ số gốc có khóa nhỏ nhất (-1 nếu rỗng)
    int n;             // Tổng số nút hiện có
    int num_trees;     // Số cây trong danh sách gốc t(H)
    int num_marked;    // Số nút bị đánh dấu m(H)
    int capacity;      // Sức chứa tối đa V
} FibHeapPool;

FibHeapPool *fib_pool_create(int capacity, HeapMetrics *m);
void fib_pool_free(FibHeapPool *h);
int fib_pool_is_empty(const FibHeapPool *h);
void fib_pool_insert(FibHeapPool *h, int vertex, double key, HeapMetrics *m);
int fib_pool_extract_min(FibHeapPool *h, double *out_key, HeapMetrics *m);
void fib_pool_decrease_key(FibHeapPool *h, int vertex, double new_key, HeapMetrics *m);

#endif // FIB_HEAP_POOL_H
