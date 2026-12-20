// ======================================================================================
// core/graph.c — Xây dựng và giải phóng đồ thị CSR (mô tả cấu trúc ở core/graph.h).
// ======================================================================================
#include "graph.h"

#include <stdlib.h>   // free
#include <string.h>   // memcpy

// --------------------------------------------------------------------------------------
// graph_from_edges — xây CSR bằng "sắp xếp đếm" (counting sort). Độ phức tạp O(n + m).
//
// Ý TƯỞNG: muốn biết các cung của đỉnh u bắt đầu từ vị trí nào trong mảng adj thì phải biết
// TỔNG BẬC của các đỉnh 0, 1, ..., u-1 (vì các đoạn của chúng đứng trước). Vì vậy:
//   Bước 1: đếm bậc của từng đỉnh;
//   Bước 2: cộng dồn bậc để được vị trí bắt đầu offset[u];
//   Bước 3: điền từng cung vào ô trống kế tiếp trong đoạn của đỉnh xuất phát.
// Ví dụ với 3 cạnh 0–1, 0–2, 1–3 (xem graph.h): bậc = [2, 2, 1, 1] -> offset = [0, 2, 4, 5, 6].
// --------------------------------------------------------------------------------------
graph_t *graph_from_edges(int32_t n, const edge_t *e, int64_t m) {
    // Tạo struct graph_t với mọi trường bằng 0/NULL (core_calloc xóa về 0), nên x = y = NULL.
    graph_t *g = core_calloc(1, sizeof(graph_t), "graph_t");
    g->n = n;
    g->m = m;
    // offset có n+1 phần tử, ban đầu đều bằng 0 (sẽ dùng làm bộ đếm ở bước 1).
    g->offset = core_calloc((size_t)n + 1, sizeof(int64_t), "graph.offset");

    // Bước 1: đếm bậc. Mỗi cạnh u–v làm bậc của u tăng 1 và bậc của v tăng 1.
    // Mẹo: cộng vào offset[u+1] (lệch sang phải một ô) thay vì offset[u]; sau bước 2, nhờ lệch
    // một ô mà offset[u] chính là tổng bậc của các đỉnh ĐỨNG TRƯỚC u, tức vị trí bắt đầu của u.
    for (int64_t i = 0; i < m; i++) {
        int32_t u = e[i].u, v = e[i].v;
        if (u < 0 || u >= n || v < 0 || v >= n)    // đầu mút sai: lỗi của nơi gọi, dừng ngay
            core_fail("graph_from_edges: canh %lld co dinh ngoai khoang [0, %d): %d %d", (long long)i, n, u, v);
        g->offset[u + 1]++;
        g->offset[v + 1]++;
    }

    // Bước 2: cộng dồn. Sau vòng lặp: offset[u] = bậc(0) + ... + bậc(u-1); offset[n] = 2m.
    for (int32_t u = 0; u < n; u++)
        g->offset[u + 1] += g->offset[u];

    // Bước 3: cấp hai mảng cung rồi điền.
    // pos[u] = ô trống kế tiếp trong đoạn của đỉnh u; ban đầu là ô đầu đoạn (bằng offset[u]).
    size_t arcs = (size_t)g->offset[n];                       // tổng số cung = 2m
    g->adj = core_alloc(arcs * sizeof(int32_t), "graph.adj");
    g->w   = core_alloc(arcs * sizeof(dist_t), "graph.w");
    int64_t *pos = core_alloc((size_t)(n > 0 ? n : 1) * sizeof(int64_t), "graph.pos");
    memcpy(pos, g->offset, (size_t)n * sizeof(int64_t));      // chép n giá trị đầu của offset sang pos
    for (int64_t i = 0; i < m; i++) {
        int32_t u = e[i].u, v = e[i].v;
        int64_t pu = pos[u]++;           // lấy ô trống của u rồi dịch con trỏ ô trống sang phải
        g->adj[pu] = v;                  // cung u -> v
        g->w[pu] = e[i].w;
        int64_t pv = pos[v]++;           // cung chiều ngược lại v -> u, cùng trọng số
        g->adj[pv] = u;
        g->w[pv] = e[i].w;
    }
    free(pos);                           // pos chỉ là mảng tạm
    return g;
}

// graph_free — giải phóng từng mảng rồi đến struct. free(NULL) là hợp lệ nên không cần kiểm tra x, y.
void graph_free(graph_t *g) {
    if (g == NULL) return;
    free(g->offset);
    free(g->adj);
    free(g->w);
    free(g->x);
    free(g->y);
    free(g);
}
