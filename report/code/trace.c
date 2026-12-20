/* ======================================================================================
 * trace.c — Dijkstra có ghi vết (xem mô tả định dạng trong trace.h).
 *
 * Thuật toán GIỐNG HỆT dijkstra.c (cùng mã giả); khác là sau mỗi thao tác ta in sự kiện, và
 * dùng lớp bọc AnyHeap (anyheap.h) để một đoạn mã chạy được với cả 3 loại heap. Lệnh này
 * chỉ dành cho đồ thị nhỏ nên không cần tối ưu tốc độ.
 * ====================================================================================== */
#include "trace.h"

#include <stdio.h>
#include <string.h>

#include "anyheap.h"
#include "dijkstra.h"
#include "graph.h"
#include "graph_io.h"

#define TRACE_MAX_N 50

/* In mảng số nguyên 64-bit dạng JSON; DIST_INF in thành null (đỉnh chưa đến được). */
static void print_dist(const dist_t *d, int32_t n) {
    printf("[");
    for (int32_t v = 0; v < n; v++) {
        if (v) printf(",");
        if (d[v] == DIST_INF) printf("null"); else printf("%lld", (long long)d[v]);
    }
    printf("]");
}

/* Ảnh chụp: cấu trúc heap + mảng dist, prev, state. Mỗi ảnh chụp là một "bước" trên giao diện. */
static void print_snapshot(const AnyHeap *h, const SSSPResult *r, int32_t n) {
    printf("{\"ev\":\"snapshot\",\"heap\":");
    any_snapshot(h, stdout);
    printf(",\"dist\":");
    print_dist(r->dist, n);
    printf(",\"prev\":[");
    for (int32_t v = 0; v < n; v++) printf("%s%d", v ? "," : "", r->prev[v]);
    printf("],\"state\":[");
    for (int32_t v = 0; v < n; v++) printf("%s%d", v ? "," : "", r->state[v]);
    printf("]}\n");
}

int run_trace(int argc, char **argv) {
    const char *path = arg_str(argc, argv, "--input", NULL);
    const char *hname = arg_str(argc, argv, "--heap", "fh");
    long long source = arg_int(argc, argv, "--source", 0);
    long long target = arg_int(argc, argv, "--target", -1);
    if (!path) {
        emit("ERROR", "thieu tham so --input");
        return 1;
    }
    Kind kind;
    if (strcmp(hname, "bh") == 0) kind = KIND_BH;
    else if (strcmp(hname, "fh") == 0) kind = KIND_FH;
    else if (strcmp(hname, "fhp") == 0) kind = KIND_FHP;
    else {
        emit("ERROR", "--heap phai la bh, fh hoac fhp");
        return 1;
    }

    Graph *g = graph_load(path, 0);
    if (!g) return 1;
    int32_t n = g->n;
    if (n > TRACE_MAX_N) {
        emit("ERROR", "trace chi danh cho do thi nho (n <= %d), file nay co n = %d", TRACE_MAX_N, n);
        return 1;
    }
    if (source < 0 || source >= n || target >= n) {
        emit("ERROR", "--source/--target ngoai khoang [0, %d)", n);
        return 1;
    }

    OpStats st;
    stats_reset(&st);
    AnyHeap h;
    any_init(&h, kind, n, &st);
    SSSPResult r;
    sssp_alloc(&r, n);
    g_trace = 1;                                   /* bật ghi sự kiện bên trong heap */

    printf("{\"ev\":\"init\",\"n\":%d,\"heap\":\"%s\",\"source\":%lld}\n", n, hname, source);

    /* Khởi tạo như dijkstra.c */
    for (int32_t v = 0; v < n; v++) {
        r.dist[v] = DIST_INF;
        r.prev[v] = -1;
        r.state[v] = ST_UNSEEN;
    }
    r.reached = 0;
    r.dist[source] = 0;
    r.state[source] = ST_IN_HEAP;
    any_insert(&h, (int32_t)source, 0);
    printf("{\"ev\":\"insert\",\"v\":%lld,\"key\":0}\n", source);
    print_snapshot(&h, &r, n);

    while (!any_empty(&h)) {
        dist_t du;
        int32_t u = any_extract(&h, &du);          /* các sự kiện link/... in ra trong lúc này */
        r.state[u] = ST_DONE;
        r.reached++;
        printf("{\"ev\":\"extract\",\"v\":%d,\"key\":%lld}\n", u, (long long)du);
        print_snapshot(&h, &r, n);
        if (u == target) break;                    /* đã chốt đích: dừng sớm như trong slide */

        for (int64_t a = g->offset[u]; a < g->offset[u + 1]; a++) {
            int32_t v = g->adj[a];
            dist_t w = g->w[a];
            if (r.state[v] == ST_DONE) {           /* v đã chốt: bỏ qua */
                printf("{\"ev\":\"scan\",\"u\":%d,\"v\":%d,\"w\":%lld,\"old\":%lld,\"new\":%lld,\"result\":\"skip_done\"}\n",
                       u, v, (long long)w, (long long)r.dist[v], (long long)(du + w));
                continue;
            }
            dist_t nd = du + w;
            dist_t old = r.dist[v];
            if (nd >= old) {                       /* không cải thiện được */
                printf("{\"ev\":\"scan\",\"u\":%d,\"v\":%d,\"w\":%lld,\"old\":%lld,\"new\":%lld,\"result\":\"no_improve\"}\n",
                       u, v, (long long)w, (long long)old, (long long)nd);
                continue;
            }
            const char *result = (r.state[v] == ST_UNSEEN) ? "insert" : "decrease";
            if (old == DIST_INF)
                printf("{\"ev\":\"scan\",\"u\":%d,\"v\":%d,\"w\":%lld,\"old\":null,\"new\":%lld,\"result\":\"%s\"}\n",
                       u, v, (long long)w, (long long)nd, result);
            else
                printf("{\"ev\":\"scan\",\"u\":%d,\"v\":%d,\"w\":%lld,\"old\":%lld,\"new\":%lld,\"result\":\"%s\"}\n",
                       u, v, (long long)w, (long long)old, (long long)nd, result);
            r.dist[v] = nd;
            r.prev[v] = u;
            if (r.state[v] == ST_UNSEEN) {
                r.state[v] = ST_IN_HEAP;
                any_insert(&h, v, nd);
                printf("{\"ev\":\"insert\",\"v\":%d,\"key\":%lld}\n", v, (long long)nd);
            } else {
                any_decrease(&h, v, nd);
                printf("{\"ev\":\"decrease\",\"v\":%d,\"old\":%lld,\"new\":%lld}\n", v, (long long)old, (long long)nd);
            }
            print_snapshot(&h, &r, n);
        }
    }

    g_trace = 0;
    printf("{\"ev\":\"done\",\"dist\":");
    print_dist(r.dist, n);
    printf(",\"prev\":[");
    for (int32_t v = 0; v < n; v++) printf("%s%d", v ? "," : "", r.prev[v]);
    printf("],\"ops\":{\"insert\":%llu,\"extract\":%llu,\"decrease\":%llu,\"compare\":%llu,\"move\":%llu,"
           "\"link\":%llu,\"cut\":%llu,\"cascade\":%llu}}\n",
           (unsigned long long)st.n_insert, (unsigned long long)st.n_extract, (unsigned long long)st.n_decrease,
           (unsigned long long)st.n_compare, (unsigned long long)st.n_move, (unsigned long long)st.n_link,
           (unsigned long long)st.n_cut, (unsigned long long)st.n_cascade);
    fflush(stdout);

    sssp_free(&r);
    any_free(&h);
    graph_free(g);
    return 0;
}
