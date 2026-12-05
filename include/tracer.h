#ifndef TRACER_H
#define TRACER_H

#include "graph.h"

/*
 * Chạy mô phỏng từng bước Dijkstra trên đồ thị nhỏ (V <= 25) cho cả
 * Binary Heap và Fibonacci Heap, xuất toàn bộ ảnh chụp trạng thái ra file JSON.
 * Trả về 0 nếu thành công, khác 0 nếu lỗi.
 */
int run_dijkstra_trace_json(const Graph *g, int src, int target, const char *json_path);

#endif // TRACER_H
