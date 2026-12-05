#ifndef BINARY_HEAP_H
#define BINARY_HEAP_H

#include "metrics.h"

// Mỗi phần tử trong mảng Binary Heap lưu một cặp (chỉ số đỉnh, khóa khoảng cách hiện tại)
typedef struct {
    int vertex;   // Chỉ số đỉnh đồ thị (0 .. V-1)
    double key;   // Nhãn khoảng cách tạm thời d[vertex]
} BinHeapNode;

// Cấu trúc Binary Min-Heap biểu diễn trên mảng 0-indexed:
//   parent(i) = (i - 1) / 2
//   left(i)   = 2 * i + 1
//   right(i)  = 2 * i + 2
// Mảng pos[v] lưu vị trí hiện tại của đỉnh v trong data[] (-1 nếu v không còn trong Heap)
// giúp hàm Decrease-Key tìm ngay ô nhớ của đỉnh v trong O(1) thay vì duyệt tuyến tính O(V).
typedef struct {
    BinHeapNode *data;  // Mảng liên tục chứa các nút của cây nhị phân gần đầy đủ
    int *pos;           // Bảng ánh xạ ngược: đỉnh v -> chỉ số i trong data[]
    int size;           // Số phần tử hiện đang có trong Heap
    int capacity;       // Sức chứa tối đa (bằng số đỉnh V của đồ thị)
} BinaryHeap;

BinaryHeap *bin_heap_create(int capacity, HeapMetrics *m);
void bin_heap_free(BinaryHeap *h);
int bin_heap_is_empty(const BinaryHeap *h);
int bin_heap_contains(const BinaryHeap *h, int vertex);
void bin_heap_insert(BinaryHeap *h, int vertex, double key, HeapMetrics *m);
BinHeapNode bin_heap_extract_min(BinaryHeap *h, HeapMetrics *m);
void bin_heap_decrease_key(BinaryHeap *h, int vertex, double new_key, HeapMetrics *m);

#endif // BINARY_HEAP_H
