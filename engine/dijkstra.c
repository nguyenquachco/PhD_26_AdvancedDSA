/* ======================================================================================
 * dijkstra.c — Ba phiên bản Dijkstra (Binary Heap / Fibonacci Heap / Fibonacci Heap pool)
 * và bản ngây thơ O(n^2) dùng để đối chiếu.
 *
 * Mã giả chung (cả 3 hàm viết y hệt, chỉ khác tên heap):
 *
 *   khởi tạo: dist[v] = vô cùng, mọi đỉnh ở trạng thái CHƯA GẶP; dist[nguồn] = 0, chèn nguồn vào heap
 *   lặp khi heap còn phần tử:
 *       u = extract-min(heap)          // đỉnh có khoảng cách tạm thời nhỏ nhất
 *       chốt u (ĐÃ CHỐT)
 *       với mỗi cạnh (u, v, w):
 *           bỏ qua nếu v đã chốt
 *           nếu dist[u] + w < dist[v]:     // tìm được đường ngắn hơn tới v: "nới lỏng" (relax)
 *               cập nhật dist[v], prev[v]
 *               nếu v chưa gặp: insert(heap, v)   ngược lại: decrease-key(heap, v)
 *
 * TẠI SAO đúng (bất biến): mỗi khi một đỉnh u được chốt, dist[u] bằng khoảng cách ngắn nhất
 * thật sự. Lý do: mọi đỉnh chưa chốt có dist >= dist[u] (vì u là nhỏ nhất trong heap), và vì
 * trọng số KHÔNG ÂM nên đi vòng qua các đỉnh đó chỉ làm đường dài thêm, không ngắn hơn.
 * Nếu có cạnh âm thì lập luận này sập (đi vòng có thể ngắn hơn) và Dijkstra cho kết quả sai.
 *
 * TẠI SAO chèn đỉnh khi gặp lần đầu (thay vì chèn sẵn cả n đỉnh với khóa vô cùng): heap chỉ
 * chứa các đỉnh "biên" nên nhỏ hơn nhiều, và mỗi lần nới lỏng thành công rõ ràng là MỘT trong
 * hai: insert (gặp lần đầu) hoặc decrease-key -> các con số đếm có ý nghĩa rõ ràng.
 *
 * Phép cộng dist[u] + w không tràn: ta chỉ cộng với đỉnh u vừa chốt, khoảng cách của nó hữu hạn.
 * ====================================================================================== */
#include "dijkstra.h"
#include "binary_heap.h"
#include "fib_heap.h"
#include "fib_heap_pool.h"

#include <stdlib.h>

void sssp_alloc(SSSPResult *r, int32_t n) {
    r->dist  = xmalloc((size_t)(n > 0 ? n : 1) * sizeof(dist_t), "sssp.dist");
    r->prev  = xmalloc((size_t)(n > 0 ? n : 1) * sizeof(int32_t), "sssp.prev");
    r->state = xmalloc((size_t)(n > 0 ? n : 1), "sssp.state");
    r->reached = 0;
}

void sssp_free(SSSPResult *r) {
    free(r->dist);
    free(r->prev);
    free(r->state);
    r->dist = NULL; r->prev = NULL; r->state = NULL;
}

/* Băm kiểu FNV-1a trên (dist của từng đỉnh, hoặc "không đến được"), theo thứ tự đỉnh.
 * TẠI SAO không chỉ cộng dồn: băm theo thứ tự phát hiện được cả trường hợp hai đỉnh bị
 * hoán đổi khoảng cách mà tổng vẫn như cũ. */
uint64_t sssp_checksum(const SSSPResult *r, int32_t n) {
    uint64_t h = 1469598103934665603ULL;
    for (int32_t v = 0; v < n; v++) {
        uint64_t x = (r->state[v] == ST_DONE) ? (uint64_t)r->dist[v] : ~0ULL;
        h = (h ^ x) * 1099511628211ULL;
    }
    return h ^ (uint64_t)r->reached;
}

/* --------------------------------------------------------------------------------------
 * Dijkstra + Binary Heap
 * -------------------------------------------------------------------------------------- */
double dijkstra_bh(const Graph *g, int32_t src, SSSPResult *r, OpStats *st) {
    double t0 = now_ms();                         /* tính cả chi phí khởi tạo heap */
    stats_reset(st);
    int32_t n = g->n;
    BinaryHeap h;
    bh_init(&h, n, st);

    /* Bước 1: khởi tạo mọi đỉnh. */
    for (int32_t v = 0; v < n; v++) {
        r->dist[v] = DIST_INF;
        r->prev[v] = -1;
        r->state[v] = ST_UNSEEN;
    }
    r->reached = 0;

    /* Bước 2: đưa đỉnh nguồn vào heap với khoảng cách 0. */
    r->dist[src] = 0;
    r->state[src] = ST_IN_HEAP;
    bh_insert(&h, src, 0);

    /* Bước 3: vòng lặp chính. */
    while (!bh_empty(&h)) {
        dist_t du;
        int32_t u = bh_extract_min(&h, &du);      /* đỉnh gần nguồn nhất trong số chưa chốt */
        r->state[u] = ST_DONE;                    /* chốt u: du là khoảng cách ngắn nhất */
        r->reached++;

        for (int64_t a = g->offset[u]; a < g->offset[u + 1]; a++) {
            st->n_relax_scan++;
            int32_t v = g->adj[a];
            if (r->state[v] == ST_DONE) continue; /* v đã tối ưu, không thể cải thiện */
            dist_t nd = du + g->w[a];             /* độ dài đường đi tới v qua u */
            if (nd < r->dist[v]) {                /* nới lỏng thành công */
                r->dist[v] = nd;
                r->prev[v] = u;
                if (r->state[v] == ST_UNSEEN) {
                    r->state[v] = ST_IN_HEAP;
                    bh_insert(&h, v, nd);
                } else {
                    bh_decrease_key(&h, v, nd);
                }
            }
        }
    }
    bh_free(&h);
    return now_ms() - t0;
}

/* --------------------------------------------------------------------------------------
 * Dijkstra + Fibonacci Heap (con trỏ)
 * -------------------------------------------------------------------------------------- */
double dijkstra_fh(const Graph *g, int32_t src, SSSPResult *r, OpStats *st) {
    double t0 = now_ms();
    stats_reset(st);
    int32_t n = g->n;
    FibHeap h;
    fh_init(&h, n, st);

    for (int32_t v = 0; v < n; v++) {
        r->dist[v] = DIST_INF;
        r->prev[v] = -1;
        r->state[v] = ST_UNSEEN;
    }
    r->reached = 0;

    r->dist[src] = 0;
    r->state[src] = ST_IN_HEAP;
    fh_insert(&h, src, 0);

    while (!fh_empty(&h)) {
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
    fh_free(&h);
    return now_ms() - t0;
}

/* --------------------------------------------------------------------------------------
 * Dijkstra + Fibonacci Heap (pool)
 * -------------------------------------------------------------------------------------- */
double dijkstra_fhp(const Graph *g, int32_t src, SSSPResult *r, OpStats *st) {
    double t0 = now_ms();
    stats_reset(st);
    int32_t n = g->n;
    FibHeapPool h;
    fhp_init(&h, n, st);

    for (int32_t v = 0; v < n; v++) {
        r->dist[v] = DIST_INF;
        r->prev[v] = -1;
        r->state[v] = ST_UNSEEN;
    }
    r->reached = 0;

    r->dist[src] = 0;
    r->state[src] = ST_IN_HEAP;
    fhp_insert(&h, src, 0);

    while (!fhp_empty(&h)) {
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
    fhp_free(&h);
    return now_ms() - t0;
}

/* --------------------------------------------------------------------------------------
 * Dijkstra ngây thơ O(n^2) — chỉ để đối chiếu khi kiểm thử
 * -------------------------------------------------------------------------------------- */
void dijkstra_naive(const Graph *g, int32_t src, dist_t *dist_out) {
    int32_t n = g->n;
    char *done = xcalloc((size_t)n, 1, "naive.done");
    for (int32_t v = 0; v < n; v++) dist_out[v] = DIST_INF;
    dist_out[src] = 0;
    for (int32_t round = 0; round < n; round++) {
        int32_t u = -1;                                     /* tìm đỉnh chưa chốt có dist nhỏ nhất */
        for (int32_t v = 0; v < n; v++)
            if (!done[v] && dist_out[v] != DIST_INF && (u < 0 || dist_out[v] < dist_out[u])) u = v;
        if (u < 0) break;                                   /* không còn đỉnh nào đến được */
        done[u] = 1;
        for (int64_t a = g->offset[u]; a < g->offset[u + 1]; a++) {
            int32_t v = g->adj[a];
            if (dist_out[u] + g->w[a] < dist_out[v]) dist_out[v] = dist_out[u] + g->w[a];
        }
    }
    free(done);
}
