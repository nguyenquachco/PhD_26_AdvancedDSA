#ifndef FIB_HEAP_H
#define FIB_HEAP_H

#include "metrics.h"

// Nút Fibonacci Heap bản chuẩn dùng con trỏ 64-bit theo đúng CLRS / Bài giảng 9:
//   key (8B) + 4 con trỏ parent/child/left/right (32B) + vertex (4B) + degree (1B) + mark (1B) + 2B đệm
//   => sizeof(FibNode) == 48 byte trên kiến trúc 64-bit (chưa kể ~16B header của malloc).
typedef struct FibNode {
    double key;              // Nhãn khoảng cách tạm thời d[vertex]
    struct FibNode *parent;  // Con trỏ p[x] trỏ lên nút cha (NULL nếu là nút gốc)
    struct FibNode *child;   // Con trỏ child[x] trỏ tới một nút con bất kỳ trong danh sách con
    struct FibNode *left;    // Con trỏ anh em bên trái trong danh sách liên kết kép vòng tròn
    struct FibNode *right;   // Con trỏ anh em bên phải trong danh sách liên kết kép vòng tròn
    int32_t vertex;          // Chỉ số đỉnh đồ thị (0 .. V-1)
    uint8_t degree;          // Số con trực tiếp của nút x (bị chặn bởi D(n) <= log_phi(n) <= 64)
    uint8_t mark;            // Cờ đánh dấu: 1 (tô đen) nếu đã mất 1 con từ khi thành con nút khác
} FibNode;

// Cấu trúc quản lý toàn bộ Fibonacci Heap H
typedef struct {
    FibNode *min;            // Con trỏ min[H] trỏ tới nút gốc có khóa nhỏ nhất
    FibNode **nodes_by_v;    // Bảng con trỏ tra cứu trực tiếp nút của đỉnh v trong O(1)
    int n;                   // n(H): tổng số nút hiện có trong Heap
    int num_trees;           // t(H): số cây trong danh sách gốc
    int num_marked;          // m(H): số nút đang bị đánh dấu (mark == 1)
    int capacity;            // Sức chứa tối đa (số đỉnh V)
} FibHeap;

FibHeap *fib_heap_create(int capacity, HeapMetrics *m);
void fib_heap_free(FibHeap *h);
int fib_heap_is_empty(const FibHeap *h);
int fib_heap_potential(const FibHeap *h);
FibNode *fib_heap_insert(FibHeap *h, int vertex, double key, HeapMetrics *m);
FibNode *fib_heap_minimum(const FibHeap *h);
int fib_heap_extract_min(FibHeap *h, double *out_key, HeapMetrics *m);
void fib_heap_decrease_key(FibHeap *h, int vertex, double new_key, HeapMetrics *m);

#endif // FIB_HEAP_H
