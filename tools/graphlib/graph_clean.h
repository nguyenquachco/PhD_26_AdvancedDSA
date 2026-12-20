/* ======================================================================================
 * tools/graphlib/graph_clean.h — Làm sạch và phân tích cấu trúc đồ thị CSR (không thuộc lõi).
 *   graph_dedup       : loại khuyên (cạnh u–u) và cạnh trùng, giữ trọng số nhỏ nhất;
 *   graph_components  : đếm thành phần liên thông bằng BFS.
 * Dùng bởi bộ sinh đồ thị (graph_gen.c), benchmark (chọn đỉnh nguồn) và thống kê (graph_stats.c).
 * ====================================================================================== */
#ifndef GRAPH_CLEAN_H
#define GRAPH_CLEAN_H

#include "../../core/graph.h"

/* Loại khuyên và cạnh trùng (giữ trọng số nhỏ nhất); cập nhật g->m. O(n + m).
 * Thứ tự đỉnh kề giữ theo lần xuất hiện đầu tiên (không sắp xếp). Trả về số cạnh bị loại. */
int64_t graph_dedup(graph_t *g);

/* Đếm thành phần liên thông bằng BFS.
 *   comp_id (n phần tử, do nơi gọi cấp): comp_id[v] = số hiệu thành phần của v;
 *   *largest_id: số hiệu thành phần lớn nhất; *largest_size: kích thước của nó (có thể NULL).
 * Trả về số thành phần liên thông. O(n + m). */
int32_t graph_components(const graph_t *g, int32_t *comp_id, int32_t *largest_id, int32_t *largest_size);

#endif /* GRAPH_CLEAN_H */
