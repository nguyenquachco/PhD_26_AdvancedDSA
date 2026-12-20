/* ======================================================================================
 * graph.c — Xây dựng đồ thị CSR, khử cạnh trùng, thành phần liên thông, thống kê.
 * (Mô tả cấu trúc CSR: xem graph.h.)
 * ====================================================================================== */
#include "graph.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* --------------------------------------------------------------------------------------
 * graph_from_edges — xây CSR bằng "sắp xếp đếm" (counting sort), độ phức tạp O(n + m).
 *
 * Ý tưởng: muốn biết cung của đỉnh u bắt đầu từ vị trí nào trong mảng adj thì phải biết
 * bậc của các đỉnh 0..u-1. Vì vậy: (1) đếm bậc, (2) cộng dồn để ra offset, (3) điền cung.
 * -------------------------------------------------------------------------------------- */
Graph *graph_from_edges(int32_t n, const Edge *e, int64_t m) {
    Graph *g = xcalloc(1, sizeof(Graph), "Graph");
    g->n = n;
    g->m = m;
    g->offset = xcalloc((size_t)n + 1, sizeof(int64_t), "graph.offset");

    /* Bước 1: đếm bậc. Mỗi cạnh u–v làm bậc của u và của v cùng tăng 1.
     * Ta cộng vào offset[u+1] (lệch 1 ô) để bước 2 chuyển thành "vị trí bắt đầu" dễ hơn. */
    for (int64_t i = 0; i < m; i++) {
        int32_t u = e[i].u, v = e[i].v;
        if (u < 0 || u >= n || v < 0 || v >= n) {
            emit("ERROR", "canh %lld co dinh ngoai khoang [0, %d): %d %d", (long long)i, n, u, v);
            graph_free(g);
            return NULL;
        }
        g->offset[u + 1]++;
        g->offset[v + 1]++;
    }

    /* Bước 2: cộng dồn. Sau bước này offset[u] = tổng bậc của các đỉnh 0..u-1
     * = vị trí bắt đầu của đoạn cung đỉnh u; offset[n] = 2m. */
    for (int32_t u = 0; u < n; u++)
        g->offset[u + 1] += g->offset[u];

    /* Bước 3: cấp phát 2 mảng cung và điền vào.
     * `pos[u]` là vị trí còn trống kế tiếp trong đoạn của đỉnh u. */
    size_t arcs = (size_t)g->offset[n];
    g->adj = xmalloc(arcs * sizeof(int32_t), "graph.adj");
    g->w   = xmalloc(arcs * sizeof(dist_t), "graph.w");
    int64_t *pos = xmalloc((size_t)(n > 0 ? n : 1) * sizeof(int64_t), "graph.pos");
    memcpy(pos, g->offset, (size_t)n * sizeof(int64_t));
    for (int64_t i = 0; i < m; i++) {
        int32_t u = e[i].u, v = e[i].v;
        int64_t pu = pos[u]++;               /* cung u -> v */
        g->adj[pu] = v;
        g->w[pu] = e[i].w;
        int64_t pv = pos[v]++;               /* cung v -> u (chiều ngược lại) */
        g->adj[pv] = u;
        g->w[pv] = e[i].w;
    }
    free(pos);
    return g;
}

/* --------------------------------------------------------------------------------------
 * graph_dedup — loại khuyên và cạnh trùng, giữ trọng số nhỏ nhất. Độ phức tạp O(n + m).
 *
 * Cách làm: duyệt đoạn kề của từng đỉnh u; dùng mảng stamp[v] ghi "v đã xuất hiện trong danh
 * sách kề của đỉnh u rồi" (stamp[v] == u) và slot[v] ghi ô đầu ra đang chứa cung u -> v.
 * Gặp v lần đầu: ghi cung ra. Gặp lại: chỉ cập nhật trọng số nếu nhỏ hơn.
 * TẠI SAO không sắp xếp (qsort): sắp xếp tốn O(m log d) và với đồ thị 10^8 cạnh phải sinh lại
 * 100 lần thì quá chậm; đánh dấu chỉ cần một lượt duyệt. Hệ quả: thứ tự đỉnh kề giữ nguyên
 * thứ tự xuất hiện lần đầu (không sắp xếp theo số hiệu đỉnh) — Dijkstra không cần thứ tự này.
 * TẠI SAO giữ trọng số nhỏ nhất: đường ngắn nhất chỉ bao giờ dùng cạnh nhẹ nhất trong các
 * cạnh song song.
 * TẠI SAO không mất đối xứng: cạnh trùng sinh ra 2 cung ở mỗi đầu mút với cùng trọng số nên
 * "giữ nhỏ nhất" ở đầu này cũng chính là giữ nhỏ nhất ở đầu kia.
 * TẠI SAO ghi đè tại chỗ an toàn: vị trí ghi `out` không bao giờ vượt quá vị trí đang đọc.
 * -------------------------------------------------------------------------------------- */
int64_t graph_dedup(Graph *g) {
    int32_t n = g->n;
    int32_t *stamp = xmalloc((size_t)(n > 0 ? n : 1) * sizeof(int32_t), "dedup.stamp");
    int64_t *slot = xmalloc((size_t)(n > 0 ? n : 1) * sizeof(int64_t), "dedup.slot");
    for (int32_t v = 0; v < n; v++) stamp[v] = -1;

    int64_t out = 0;                                      /* vị trí ghi kế tiếp trong adj[]/w[] */
    for (int32_t u = 0; u < n; u++) {
        int64_t s = g->offset[u], e = g->offset[u + 1];   /* còn là giá trị CŨ của đỉnh u */
        g->offset[u] = out;                               /* đoạn mới của u bắt đầu ở đây */
        for (int64_t a = s; a < e; a++) {
            int32_t v = g->adj[a];
            if (v == u) continue;                         /* bỏ khuyên u–u */
            if (stamp[v] == u) {                          /* cung u -> v đã có: giữ trọng số nhỏ hơn */
                if (g->w[a] < g->w[slot[v]]) g->w[slot[v]] = g->w[a];
            } else {                                      /* gặp v lần đầu trong danh sách của u */
                stamp[v] = u;
                slot[v] = out;
                g->adj[out] = v;
                g->w[out] = g->w[a];
                out++;
            }
        }
    }
    g->offset[n] = out;
    free(stamp);
    free(slot);

    /* Mỗi cạnh = 2 cung nên số cạnh = số cung / 2. */
    int64_t removed = g->m - out / 2;
    g->m = out / 2;
    return removed;
}

size_t graph_bytes(const Graph *g) {
    size_t arcs = (size_t)g->offset[g->n];
    return ((size_t)g->n + 1) * sizeof(int64_t) + arcs * (sizeof(int32_t) + sizeof(dist_t));
}

void graph_free(Graph *g) {
    if (!g) return;
    free(g->offset);
    free(g->adj);
    free(g->w);
    free(g->x);
    free(g->y);
    free(g);
}

/* --------------------------------------------------------------------------------------
 * graph_components — BFS từ từng đỉnh chưa thăm; mỗi lần BFS tìm ra một thành phần.
 * Hàng đợi BFS là một mảng n phần tử (mỗi đỉnh vào hàng đợi đúng 1 lần).
 * -------------------------------------------------------------------------------------- */
int32_t graph_components(const Graph *g, int32_t *comp_id, int32_t *largest_id, int32_t *largest_size) {
    int32_t n = g->n;
    int32_t *queue = xmalloc((size_t)(n > 0 ? n : 1) * sizeof(int32_t), "components.queue");
    for (int32_t v = 0; v < n; v++) comp_id[v] = -1;

    int32_t count = 0, best_id = -1, best_size = 0;
    for (int32_t s = 0; s < n; s++) {
        if (comp_id[s] != -1) continue;             /* đã thuộc một thành phần trước đó */
        int32_t head = 0, tail = 0;
        queue[tail++] = s;
        comp_id[s] = count;
        while (head < tail) {                       /* BFS */
            int32_t u = queue[head++];
            for (int64_t a = g->offset[u]; a < g->offset[u + 1]; a++) {
                int32_t v = g->adj[a];
                if (comp_id[v] == -1) {
                    comp_id[v] = count;
                    queue[tail++] = v;
                }
            }
        }
        if (tail > best_size) { best_size = tail; best_id = count; }  /* tail = kích thước thành phần */
        count++;
    }
    free(queue);
    if (largest_id) *largest_id = best_id;
    if (largest_size) *largest_size = best_size;
    return count;
}

/* --------------------------------------------------------------------------------------
 * Thống kê
 * -------------------------------------------------------------------------------------- */

/* Chỉ số khoảng của bậc d trong biểu đồ lũy thừa 2: 0 -> khoảng 0; 1 -> [1]; 2 -> [2-3]; 3 -> [4-7]... */
static int deg_bin(int64_t d) {
    int b = 0;
    while (d > 0) { b++; d >>= 1; }
    return b;
}

void graph_print_stats_json(const Graph *g, double load_ms, int64_t dup_removed) {
    int32_t n = g->n;
    int64_t m = g->m;

    /* Bước 1: thống kê bậc (min, max, trung vị, biểu đồ lũy thừa 2). */
    int64_t deg_min = INT64_MAX, deg_max = 0;
    for (int32_t u = 0; u < n; u++) {
        int64_t d = g->offset[u + 1] - g->offset[u];
        if (d < deg_min) deg_min = d;
        if (d > deg_max) deg_max = d;
    }
    if (n == 0) deg_min = 0;
    int64_t *cnt = xcalloc((size_t)deg_max + 1, sizeof(int64_t), "stats.degcount");
    int64_t bins[66] = {0};
    for (int32_t u = 0; u < n; u++) {
        int64_t d = g->offset[u + 1] - g->offset[u];
        cnt[d]++;
        bins[deg_bin(d)]++;
    }
    int64_t acc = 0, deg_median = 0;                    /* trung vị: bậc mà tại đó tích lũy vượt n/2 */
    for (int64_t d = 0; d <= deg_max; d++) {
        acc += cnt[d];
        if (acc * 2 >= n) { deg_median = d; break; }
    }
    free(cnt);

    /* Bước 2: thống kê trọng số (chỉ tính cạnh một lần: cung u -> v với v > u). */
    dist_t w_min = DIST_INF, w_max = 0;
    double w_sum = 0.0;
    for (int32_t u = 0; u < n; u++)
        for (int64_t a = g->offset[u]; a < g->offset[u + 1]; a++)
            if (g->adj[a] > u) {
                dist_t w = g->w[a];
                if (w < w_min) w_min = w;
                if (w > w_max) w_max = w;
                w_sum += (double)w;
            }
    if (w_min == DIST_INF) w_min = 0;
    int64_t whist[10] = {0};
    for (int32_t u = 0; u < n; u++)
        for (int64_t a = g->offset[u]; a < g->offset[u + 1]; a++)
            if (g->adj[a] > u) {
                int b = (int)(((g->w[a] - w_min) * 10) / (w_max - w_min + 1));  /* 0..9 */
                whist[b]++;
            }

    /* Bước 3: thành phần liên thông. */
    int32_t *comp = xmalloc((size_t)(n > 0 ? n : 1) * sizeof(int32_t), "stats.comp");
    int32_t largest_id = -1, largest_size = 0;
    int32_t comps = graph_components(g, comp, &largest_id, &largest_size);
    free(comp);

    /* Bước 4: in JSON một dòng. */
    double nn = (double)n;
    double density = n > 1 ? 2.0 * (double)m / (nn * (nn - 1.0)) : 0.0;
    printf("GRAPH {\"n\":%d,\"m\":%lld,\"avg_deg\":%.4f,\"density\":%.6g,"
           "\"deg_min\":%lld,\"deg_max\":%lld,\"deg_median\":%lld,"
           "\"w_min\":%lld,\"w_max\":%lld,\"w_mean\":%.3f,"
           "\"components\":%d,\"largest_comp\":%d,\"dup_removed\":%lld,"
           "\"graph_mb\":%.2f,\"load_ms\":%.1f,\"proc_peak_mb\":%.1f,",
           n, (long long)m, n > 0 ? 2.0 * (double)m / nn : 0.0, density,
           (long long)deg_min, (long long)deg_max, (long long)deg_median,
           (long long)w_min, (long long)w_max, m > 0 ? w_sum / (double)m : 0.0,
           comps, largest_size, (long long)dup_removed,
           (double)graph_bytes(g) / (1024.0 * 1024.0), load_ms, peak_rss_mb());

    int last = 0;                                       /* chỉ in tới khoảng cuối có phần tử */
    for (int b = 0; b < 66; b++) if (bins[b] > 0) last = b;
    printf("\"deg_hist\":[");
    for (int b = 0; b <= last; b++) printf("%s%lld", b ? "," : "", (long long)bins[b]);
    printf("],\"deg_hist_labels\":[");
    for (int b = 0; b <= last; b++) {
        if (b == 0)      printf("\"0\"");
        else if (b == 1) printf(",\"1\"");
        else {
            long long lo = 1LL << (b - 1), hi = (1LL << b) - 1;
            printf(",\"%lld-%lld\"", lo, hi);
        }
    }
    printf("],\"w_hist\":[");
    for (int b = 0; b < 10; b++) printf("%s%lld", b ? "," : "", (long long)whist[b]);
    printf("]}\n");
    fflush(stdout);
}
