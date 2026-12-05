#ifndef DIJKSTRA_H
#define DIJKSTRA_H

#include "graph.h"
#include "metrics.h"

// Chạy Dijkstra thuần túy (không ghi JSON) với 3 cấu trúc Heap
void dijkstra_binary_heap(const Graph *g, int src, double *dist, int *parent, HeapMetrics *m);
void dijkstra_fib_heap_ptr(const Graph *g, int src, double *dist, int *parent, HeapMetrics *m);
void dijkstra_fib_heap_pool(const Graph *g, int src, double *dist, int *parent, HeapMetrics *m);

// Kiểm chứng sai lệch giữa hai mảng khoảng cách ngắn nhất (< 1e-6)
int verify_distances(int V, const double *d1, const double *d2);

#endif // DIJKSTRA_H
