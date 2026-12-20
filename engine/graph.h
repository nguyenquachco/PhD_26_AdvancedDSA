/* ======================================================================================
 * graph.h — Đồ thị vô hướng có trọng số, lưu dạng CSR (Compressed Sparse Row).
 *
 * CSR là gì? Thay vì giữ một danh sách kề riêng cho từng đỉnh (nhiều lần malloc, bộ nhớ
 * rời rạc), ta dồn TẤT CẢ các cung vào 2 mảng liên tục `adj` và `w`; mảng `offset` cho
 * biết các cung của đỉnh u nằm ở đoạn [offset[u], offset[u+1]).
 *
 *     đỉnh:    0        1      2        ...
 *     offset:  0   3   5   9  ...                  (n+1 phần tử)
 *     adj:     [1 4 7 | 0 2 | 1 3 5 8 | ...]       (2m phần tử, mỗi cạnh có 2 cung)
 *     w:       [5 2 9 | 5 1 | 1 4 7 2 | ...]
 *
 * TẠI SAO CSR: duyệt các đỉnh kề của u là duyệt một đoạn mảng liên tục (rất thân thiện với
 * cache), bộ nhớ gọn (chỉ 12 byte mỗi cung), không có con trỏ -> phù hợp đồ thị 24 triệu đỉnh.
 *
 * File này khai báo cấu trúc Graph và các hàm xây dựng / thống kê. Việc đọc-ghi file nằm
 * ở graph_io.h, việc sinh đồ thị nằm ở graph_gen.h.
 * ====================================================================================== */
#ifndef GRAPH_H
#define GRAPH_H

#include "common.h"

/* Một cạnh vô hướng u–v trọng số w (chỉ số đỉnh từ 0). 16 byte. */
typedef struct {
    int32_t u, v;
    dist_t  w;
} Edge;

typedef struct {
    int32_t  n;        /* số đỉnh */
    int64_t  m;        /* số cạnh VÔ HƯỚNG (mỗi cạnh được lưu bằng 2 cung trong CSR) */
    int64_t *offset;   /* n+1 phần tử: cung của đỉnh u nằm ở [offset[u], offset[u+1]) */
    int32_t *adj;      /* 2m phần tử: đỉnh đích của từng cung */
    dist_t  *w;        /* 2m phần tử: trọng số của từng cung */
    double  *x, *y;    /* tọa độ đỉnh (NULL nếu không có) — chỉ dùng để vẽ/sinh, Dijkstra không dùng */
} Graph;

/* Xây CSR từ danh sách m cạnh (chỉ số từ 0). Trả về NULL (và in ERROR) nếu có đỉnh ngoài [0, n). */
Graph *graph_from_edges(int32_t n, const Edge *e, int64_t m);

/* Loại khuyên (cung u–u) và cạnh trùng (giữ trọng số nhỏ nhất); cập nhật m. O(n + m).
 * Thứ tự đỉnh kề giữ theo lần xuất hiện đầu tiên (không sắp xếp). Trả về số cạnh bị loại. */
int64_t graph_dedup(Graph *g);

/* Bộ nhớ của phần CSR (offset + adj + w), tính bằng byte. KHÔNG tính tọa độ x, y. */
size_t graph_bytes(const Graph *g);

void graph_free(Graph *g);

/* Đếm thành phần liên thông bằng BFS.
 *   comp_id (n phần tử, do người gọi cấp): comp_id[v] = số hiệu thành phần của v;
 *   *largest_id: số hiệu thành phần lớn nhất; *largest_size: kích thước của nó (có thể NULL).
 * Trả về số thành phần liên thông. Độ phức tạp O(n + m). */
int32_t graph_components(const Graph *g, int32_t *comp_id, int32_t *largest_id, int32_t *largest_size);

/* In một dòng "GRAPH {...}" (JSON) chứa các đặc tính của đồ thị cho GUI/báo cáo:
 *   n, m, avg_deg, density, deg_min, deg_max, deg_median, w_min, w_max, w_mean,
 *   components, largest_comp, dup_removed, graph_mb, load_ms, proc_peak_mb,
 *   deg_hist + deg_hist_labels (khoảng lũy thừa 2), w_hist (10 khoảng đều từ w_min..w_max). */
void graph_print_stats_json(const Graph *g, double load_ms, int64_t dup_removed);

#endif /* GRAPH_H */
