// ======================================================================================
// core/algorithms/dijkstra.c — Ba phiên bản Dijkstra (mô tả ở dijkstra.h).
//
// MÃ GIẢ CHUNG (cả ba hàm viết y hệt nhau, chỉ khác tên các hàm heap):
//
//   với mọi đỉnh v: dist[v] = vô cùng, prev[v] = -1, state[v] = CHƯA GẶP
//   dist[nguồn] = 0; insert(heap, nguồn, 0)
//   khi heap còn phần tử:
//       u = extract-min(heap)                 // đỉnh có khoảng cách tạm thời nhỏ nhất
//       state[u] = ĐÃ CHỐT                     // dist[u] từ giờ là khoảng cách ngắn nhất thật
//       với mỗi cạnh (u, v) trọng số w:
//           nếu v đã chốt: bỏ qua
//           nếu dist[u] + w < dist[v]:         // tìm được đường tới v ngắn hơn ("nới lỏng" cạnh)
//               dist[v] = dist[u] + w; prev[v] = u
//               nếu v chưa gặp: insert(heap, v)      ngược lại: decrease-key(heap, v)
//
// TẠI SAO ĐÚNG: khi một đỉnh u được lấy ra, mọi đỉnh còn trong heap có dist >= dist[u] (vì u nhỏ
// nhất). Một đường khác tới u phải rời tập đã chốt qua một đỉnh nào đó trong heap, nên đã dài ít
// nhất dist[u] ngay tại đó; trọng số KHÔNG ÂM nên đi tiếp chỉ làm đường dài thêm. Vậy không
// đường nào ngắn hơn dist[u]. Nếu có cạnh âm, "đi tiếp chỉ dài thêm" sai, và Dijkstra có thể sai.
//
// TẠI SAO chỉ chèn đỉnh khi gặp lần đầu (thay vì chèn sẵn cả n đỉnh với khóa vô cùng): heap chỉ
// chứa các đỉnh "biên" nên nhỏ hơn nhiều; và mỗi lần nới lỏng thành công là đúng MỘT trong hai
// thao tác: insert (gặp lần đầu) hoặc decrease-key, nên các con số đếm có ý nghĩa rõ ràng.
//
// Phép cộng dist[u] + w không bị tràn số: u vừa được chốt nên dist[u] là số hữu hạn.
// ======================================================================================
#include "dijkstra.h"
#include "../data_structures/binary_heap.h"
#include "../data_structures/fib_heap.h"
#include "../data_structures/fib_heap_pool.h"

#include <stdlib.h>   // free

// sssp_alloc — "n > 0 ? n : 1": luôn cấp ít nhất một phần tử để tránh cấp 0 byte.
void sssp_alloc(sssp_result_t *r, int32_t n) {
    r->dist  = core_alloc((size_t)(n > 0 ? n : 1) * sizeof(dist_t), "sssp.dist");
    r->prev  = core_alloc((size_t)(n > 0 ? n : 1) * sizeof(int32_t), "sssp.prev");
    r->state = core_alloc((size_t)(n > 0 ? n : 1), "sssp.state");      // 1 byte mỗi đỉnh
    r->reached = 0;
}

void sssp_free(sssp_result_t *r) {
    free(r->dist);
    free(r->prev);
    free(r->state);
    r->dist = NULL;
    r->prev = NULL;
    r->state = NULL;
}

// --------------------------------------------------------------------------------------
// Dijkstra + Binary Heap (hai hàm sau là bản sao của hàm này, chỉ đổi tên heap)
// --------------------------------------------------------------------------------------
void dijkstra_bh(const graph_t *g, int32_t src, sssp_result_t *r, op_stats_t *st) {
    stats_reset(st);                          // số đếm chỉ tính riêng lần chạy này
    int32_t n = g->n;
    binary_heap_t h;
    // Tạo heap cho n đỉnh: một đỉnh nằm trong heap nhiều nhất một lần, nên sức chứa n là đủ.
    // Truyền st để heap đếm các phép so sánh / đổi chỗ vào cùng bộ đếm với Dijkstra.
    bh_init(&h, n, st);

    // Bước 1: khởi tạo mọi đỉnh là "chưa gặp", khoảng cách vô cùng.
    for (int32_t v = 0; v < n; v++) {
        r->dist[v] = DIST_INF;
        r->prev[v] = -1;
        r->state[v] = ST_UNSEEN;
    }
    r->reached = 0;

    // Bước 2: đỉnh nguồn có khoảng cách 0 và là đỉnh đầu tiên vào heap.
    r->dist[src] = 0;
    r->state[src] = ST_IN_HEAP;
    bh_insert(&h, src, 0);                    // khóa = khoảng cách tạm thời = 0

    // Bước 3: vòng lặp chính, mỗi vòng chốt một đỉnh.
    while (!bh_empty(&h)) {
        dist_t du;
        // Lấy đỉnh gần nguồn nhất trong số chưa chốt; khóa của nó (ghi vào du) chính là dist[u].
        int32_t u = bh_extract_min(&h, &du);
        r->state[u] = ST_DONE;                // chốt u: du là khoảng cách ngắn nhất (xem "TẠI SAO ĐÚNG")
        r->reached++;

        // Xét mọi cung u -> v: trong CSR là đoạn [offset[u], offset[u+1]) của adj[] và w[].
        for (int64_t a = g->offset[u]; a < g->offset[u + 1]; a++) {
            st->n_relax_scan++;               // đếm một cung được xét
            int32_t v = g->adj[a];
            if (r->state[v] == ST_DONE) continue;   // v đã chốt: không thể có đường ngắn hơn
            dist_t nd = du + g->w[a];         // độ dài đường tới v nếu đi qua u
            if (nd < r->dist[v]) {            // ngắn hơn đường đang biết: nới lỏng thành công
                r->dist[v] = nd;
                r->prev[v] = u;               // đường tốt nhất tới v hiện đi qua u
                if (r->state[v] == ST_UNSEEN) {
                    r->state[v] = ST_IN_HEAP;
                    bh_insert(&h, v, nd);     // gặp v lần đầu: đưa vào heap với khóa nd
                } else {
                    bh_decrease_key(&h, v, nd);   // v đã ở trong heap: hạ khóa xuống nd
                }
            }
        }
    }
    // Ghi bộ nhớ đỉnh của heap vào bộ đếm TRƯỚC khi giải phóng heap (sau đó không đọc được nữa).
    st->heap_bytes_peak = bh_peak_bytes(&h);
    bh_free(&h);
}

// --------------------------------------------------------------------------------------
// Dijkstra + Fibonacci Heap (con trỏ): giống hệt dijkstra_bh, chỉ đổi bh_ thành fh_
// --------------------------------------------------------------------------------------
void dijkstra_fh(const graph_t *g, int32_t src, sssp_result_t *r, op_stats_t *st) {
    stats_reset(st);
    int32_t n = g->n;
    fib_heap_t h;
    fh_init(&h, n, st);                       // như bh_init: n đỉnh, đếm vào st

    for (int32_t v = 0; v < n; v++) {         // Bước 1: khởi tạo
        r->dist[v] = DIST_INF;
        r->prev[v] = -1;
        r->state[v] = ST_UNSEEN;
    }
    r->reached = 0;

    r->dist[src] = 0;                         // Bước 2: đưa nguồn vào heap
    r->state[src] = ST_IN_HEAP;
    fh_insert(&h, src, 0);

    while (!fh_empty(&h)) {                   // Bước 3: vòng lặp chính
        dist_t du;
        int32_t u = fh_extract_min(&h, &du);
        r->state[u] = ST_DONE;
        r->reached++;

        for (int64_t a = g->offset[u]; a < g->offset[u + 1]; a++) {
            st->n_relax_scan++;
            int32_t v = g->adj[a];
            if (r->state[v] == ST_DONE) continue;
            dist_t nd = du + g->w[a];
            if (nd < r->dist[v]) {
                r->dist[v] = nd;
                r->prev[v] = u;
                if (r->state[v] == ST_UNSEEN) {
                    r->state[v] = ST_IN_HEAP;
                    fh_insert(&h, v, nd);
                } else {
                    fh_decrease_key(&h, v, nd);
                }
            }
        }
    }
    st->heap_bytes_peak = fh_peak_bytes(&h);
    fh_free(&h);
}

// --------------------------------------------------------------------------------------
// Dijkstra + Fibonacci Heap (chỉ số 32 bit): giống hệt dijkstra_bh, chỉ đổi bh_ thành fhp_
// --------------------------------------------------------------------------------------
void dijkstra_fhp(const graph_t *g, int32_t src, sssp_result_t *r, op_stats_t *st) {
    stats_reset(st);
    int32_t n = g->n;
    fib_heap_pool_t h;
    fhp_init(&h, n, st);                      // như bh_init: n đỉnh, đếm vào st

    for (int32_t v = 0; v < n; v++) {         // Bước 1: khởi tạo
        r->dist[v] = DIST_INF;
        r->prev[v] = -1;
        r->state[v] = ST_UNSEEN;
    }
    r->reached = 0;

    r->dist[src] = 0;                         // Bước 2: đưa nguồn vào heap
    r->state[src] = ST_IN_HEAP;
    fhp_insert(&h, src, 0);

    while (!fhp_empty(&h)) {                  // Bước 3: vòng lặp chính
        dist_t du;
        int32_t u = fhp_extract_min(&h, &du);
        r->state[u] = ST_DONE;
        r->reached++;

        for (int64_t a = g->offset[u]; a < g->offset[u + 1]; a++) {
            st->n_relax_scan++;
            int32_t v = g->adj[a];
            if (r->state[v] == ST_DONE) continue;
            dist_t nd = du + g->w[a];
            if (nd < r->dist[v]) {
                r->dist[v] = nd;
                r->prev[v] = u;
                if (r->state[v] == ST_UNSEEN) {
                    r->state[v] = ST_IN_HEAP;
                    fhp_insert(&h, v, nd);
                } else {
                    fhp_decrease_key(&h, v, nd);
                }
            }
        }
    }
    st->heap_bytes_peak = fhp_peak_bytes(&h);
    fhp_free(&h);
}
