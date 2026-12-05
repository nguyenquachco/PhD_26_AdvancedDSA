#include "tracer.h"
#include "binary_heap.h"
#include "fib_heap.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void json_write_escaped_str(FILE *f, const char *s) {
    fputc('"', f);
    for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
        if (*p == '"') {
            fputs("\\\"", f);
        } else if (*p == '\\') {
            fputs("\\\\", f);
        } else if (*p == '\n') {
            fputs("\\n", f);
        } else if (*p == '\r') {
            // bỏ qua CR
        } else {
            fputc((int)*p, f);
        }
    }
    fputc('"', f);
}

static void json_write_num(FILE *f, double val) {
    if (val >= DIST_INF * 0.5) {
        fprintf(f, "1e18");
    } else {
        fprintf(f, "%.6g", val);
    }
}

static void json_write_common_state(FILE *f, int step_idx, const char *op_type,
                                    const char *op_detail, int cur_u, int edge_u, int edge_v,
                                    int V, const double *dist, const int *parent,
                                    const uint8_t *settled) {
    fprintf(f, "    {\n");
    fprintf(f, "      \"step_index\": %d,\n", step_idx);
    fprintf(f, "      \"op_type\": ");
    json_write_escaped_str(f, op_type);
    fprintf(f, ",\n      \"op_detail\": ");
    json_write_escaped_str(f, op_detail);
    fprintf(f, ",\n      \"current_u\": %d,\n", cur_u);
    fprintf(f, "      \"active_edge\": [%d, %d],\n", edge_u, edge_v);

    fprintf(f, "      \"dist\": [");
    for (int i = 0; i < V; i++) {
        if (i > 0) fputs(", ", f);
        json_write_num(f, dist[i]);
    }
    fprintf(f, "],\n      \"parent\": [");
    for (int i = 0; i < V; i++) {
        if (i > 0) fputs(", ", f);
        fprintf(f, "%d", parent[i]);
    }
    fprintf(f, "],\n      \"settled\": [");
    for (int i = 0; i < V; i++) {
        if (i > 0) fputs(", ", f);
        fprintf(f, "%d", (int)settled[i]);
    }
    fprintf(f, "],\n");
}

static void json_write_bin_step(FILE *f, int *step_idx, int first,
                                const char *op_type, const char *op_detail,
                                int cur_u, int edge_u, int edge_v,
                                int V, const double *dist, const int *parent,
                                const uint8_t *settled, const BinaryHeap *h,
                                int hl_idx) {
    if (!first) fputs(",\n", f);
    json_write_common_state(f, *step_idx, op_type, op_detail, cur_u, edge_u, edge_v,
                            V, dist, parent, settled);
    (*step_idx)++;

    fprintf(f, "      \"bin_heap\": {\n");
    fprintf(f, "        \"nodes\": [");
    for (int i = 0; i < h->size; i++) {
        if (i > 0) fputs(", ", f);
        fprintf(f, "{\"v\": %d, \"key\": ", h->data[i].vertex);
        json_write_num(f, h->data[i].key);
        fputc('}', f);
    }
    fprintf(f, "],\n        \"pos\": [");
    for (int i = 0; i < V; i++) {
        if (i > 0) fputs(", ", f);
        fprintf(f, "%d", h->pos[i]);
    }
    fprintf(f, "],\n        \"highlight_indices\": [");
    if (hl_idx >= 0 && hl_idx < h->size) {
        fprintf(f, "%d", hl_idx);
    }
    fprintf(f, "]\n      }\n    }");
}

static void json_write_fib_node_rec(FILE *f, const FibNode *node) {
    fprintf(f, "{\"v\": %d, \"key\": ", node->vertex);
    json_write_num(f, node->key);
    fprintf(f, ", \"degree\": %d, \"mark\": %d, \"children\": [",
            (int)node->degree, (int)node->mark);
    if (node->child != NULL && node->degree > 0) {
        const FibNode *c = node->child;
        for (int i = 0; i < (int)node->degree; i++) {
            if (i > 0) fputs(", ", f);
            json_write_fib_node_rec(f, c);
            c = c->right;
        }
    }
    fputs("]}", f);
}

static void json_write_fib_step(FILE *f, int *step_idx, int first,
                                const char *op_type, const char *op_detail,
                                int cur_u, int edge_u, int edge_v,
                                int V, const double *dist, const int *parent,
                                const uint8_t *settled, const FibHeap *h,
                                int hl_v) {
    if (!first) fputs(",\n", f);
    json_write_common_state(f, *step_idx, op_type, op_detail, cur_u, edge_u, edge_v,
                            V, dist, parent, settled);
    (*step_idx)++;

    fprintf(f, "      \"fib_heap\": {\n");
    fprintf(f, "        \"n\": %d,\n", h->n);
    fprintf(f, "        \"min_v\": %d,\n", h->min ? h->min->vertex : -1);
    fprintf(f, "        \"t_trees\": %d,\n", h->num_trees);
    fprintf(f, "        \"m_marked\": %d,\n", h->num_marked);
    fprintf(f, "        \"potential_phi\": %d,\n", fib_heap_potential(h));
    fprintf(f, "        \"highlight_v\": [");
    if (hl_v >= 0) fprintf(f, "%d", hl_v);
    fprintf(f, "],\n        \"roots\": [");
    if (h->min != NULL && h->num_trees > 0) {
        const FibNode *r = h->min;
        for (int i = 0; i < h->num_trees; i++) {
            if (i > 0) fputs(", ", f);
            json_write_fib_node_rec(f, r);
            r = r->right;
        }
    }
    fprintf(f, "]\n      }\n    }");
}

// Đảo ngược thứ tự danh sách kề tạm thời để duyệt các cạnh theo đúng thứ tự nhập vào
static void collect_adj_ordered(const Graph *g, int u, Edge *out_edges, int *out_cnt) {
    int cnt = 0;
    for (int e = g->head[u]; e != -1; e = g->next[e]) {
        out_edges[cnt++] = g->edges[e];
    }
    for (int i = 0; i < cnt / 2; i++) {
        Edge tmp = out_edges[i];
        out_edges[i] = out_edges[cnt - 1 - i];
        out_edges[cnt - 1 - i] = tmp;
    }
    *out_cnt = cnt;
}

int run_dijkstra_trace_json(const Graph *g, int src, int target, const char *json_path) {
    if (!g || g->num_vertices <= 0 || src < 0 || src >= g->num_vertices) return 1;
    FILE *f = fopen(json_path, "w");
    if (!f) return 1;

    int V = g->num_vertices;
    double *dist = (double *)malloc((size_t)V * sizeof(double));
    int *parent = (int *)malloc((size_t)V * sizeof(int));
    uint8_t *settled = (uint8_t *)calloc((size_t)V, sizeof(uint8_t));
    Edge *adj_buf = (Edge *)malloc((size_t)(g->edge_count + 4) * sizeof(Edge));
    char msg[512];

    fprintf(f, "{\n");
    fprintf(f, "  \"num_vertices\": %d,\n", V);
    fprintf(f, "  \"is_directed\": %d,\n", g->is_directed);
    fprintf(f, "  \"source\": %d,\n", src);
    fprintf(f, "  \"target\": %d,\n", target);

    // ==================== 1. TRACE BINARY HEAP ====================
    fprintf(f, "  \"binary_trace\": [\n");
    {
        HeapMetrics m;
        metrics_init(&m);
        BinaryHeap *h = bin_heap_create(V, &m);
        for (int i = 0; i < V; i++) {
            dist[i] = DIST_INF;
            parent[i] = -1;
            settled[i] = 0;
        }
        dist[src] = 0.0;
        for (int v = 0; v < V; v++) {
            bin_heap_insert(h, v, dist[v], &m);
        }

        int step_idx = 0;
        snprintf(msg, sizeof(msg),
                 "Khởi tạo: Chèn %d đỉnh vào Binary Heap (đỉnh nguồn %d có d = 0, các đỉnh khác d = ∞).",
                 V, src + 1);
        json_write_bin_step(f, &step_idx, 1, "INIT", msg, -1, -1, -1, V, dist, parent, settled, h, 0);

        while (!bin_heap_is_empty(h)) {
            uint64_t sw_before = m.swaps_or_links;
            BinHeapNode mn = bin_heap_extract_min(h, &m);
            int u = mn.vertex;
            if (u < 0 || dist[u] >= DIST_INF * 0.5) break;
            settled[u] = 1;

            snprintf(msg, sizeof(msg),
                     "EXTRACT-MIN: Rút đỉnh %d (d = %.6g), chốt tối ưu S. Đưa nút cuối lên gốc và Sift-Down (%llu lần đổi chỗ).",
                     u + 1, dist[u], (unsigned long long)(m.swaps_or_links - sw_before));
            json_write_bin_step(f, &step_idx, 0, "EXTRACT_MIN", msg, u, -1, -1, V, dist, parent, settled, h, 0);

            if (target >= 0 && u == target) break;

            int adj_cnt = 0;
            collect_adj_ordered(g, u, adj_buf, &adj_cnt);
            for (int i = 0; i < adj_cnt; i++) {
                int v = adj_buf[i].to;
                double w = adj_buf[i].weight;
                if (settled[v]) continue;
                double nd = dist[u] + w;
                if (nd + DIST_EPS < dist[v]) {
                    double old_d = dist[v];
                    dist[v] = nd;
                    parent[v] = u;
                    uint64_t s0 = m.swaps_or_links;
                    bin_heap_decrease_key(h, v, nd, &m);
                    if (old_d >= DIST_INF * 0.5) {
                        snprintf(msg, sizeof(msg),
                                 "DECREASE-KEY (cạnh %d→%d, w=%.6g): Cập nhật d[%d]: ∞ → %.6g, Sift-Up (%llu lần swap, vị trí mới pos=%d).",
                                 u + 1, v + 1, w, v + 1, nd, (unsigned long long)(m.swaps_or_links - s0), h->pos[v]);
                    } else {
                        snprintf(msg, sizeof(msg),
                                 "DECREASE-KEY (cạnh %d→%d, w=%.6g): Giảm d[%d]: %.6g → %.6g, Sift-Up (%llu lần swap, vị trí mới pos=%d).",
                                 u + 1, v + 1, w, v + 1, old_d, nd, (unsigned long long)(m.swaps_or_links - s0), h->pos[v]);
                    }
                    json_write_bin_step(f, &step_idx, 0, "DECREASE_KEY", msg, u, u, v, V, dist, parent, settled, h, h->pos[v]);
                } else {
                    snprintf(msg, sizeof(msg),
                             "Xét cạnh %d→%d (w=%.6g): d[%d]+w = %.6g ≥ d[%d] = %.6g ⇒ Không cập nhật.",
                             u + 1, v + 1, w, u + 1, nd, v + 1, dist[v]);
                    json_write_bin_step(f, &step_idx, 0, "RELAX_SKIP", msg, u, u, v, V, dist, parent, settled, h, -1);
                }
            }
        }

        snprintf(msg, sizeof(msg),
                 "Hoàn tất Dijkstra với Binary Heap! (Tổng: %llu Extract-Min, %llu Decrease-Key, %llu phép so sánh, %llu lần swap).",
                 (unsigned long long)m.extract_mins, (unsigned long long)m.decrease_keys,
                 (unsigned long long)m.key_comparisons, (unsigned long long)m.swaps_or_links);
        json_write_bin_step(f, &step_idx, 0, "FINISH", msg, -1, -1, -1, V, dist, parent, settled, h, -1);
        bin_heap_free(h);
    }
    fprintf(f, "\n  ],\n");

    // ==================== 2. TRACE FIBONACCI HEAP ====================
    fprintf(f, "  \"fib_trace\": [\n");
    {
        HeapMetrics m;
        metrics_init(&m);
        FibHeap *h = fib_heap_create(V, &m);
        for (int i = 0; i < V; i++) {
            dist[i] = DIST_INF;
            parent[i] = -1;
            settled[i] = 0;
        }
        dist[src] = 0.0;
        for (int v = 0; v < V; v++) {
            fib_heap_insert(h, v, dist[v], &m);
        }

        int step_idx = 0;
        snprintf(msg, sizeof(msg),
                 "Khởi tạo: FIB-HEAP-INSERT %d đỉnh vào danh sách gốc O(1)/đỉnh. t(H)=%d, m(H)=0, Φ(H)=%d.",
                 V, h->num_trees, fib_heap_potential(h));
        json_write_fib_step(f, &step_idx, 1, "INIT", msg, -1, -1, -1, V, dist, parent, settled, h, src);

        while (!fib_heap_is_empty(h)) {
            uint64_t cons_before = m.consolidates;
            double u_key = DIST_INF;
            int u = fib_heap_extract_min(h, &u_key, &m);
            if (u < 0 || u_key >= DIST_INF * 0.5) break;
            settled[u] = 1;

            snprintf(msg, sizeof(msg),
                     "EXTRACT-MIN & CONSOLIDATE: Rút đỉnh %d (d = %.6g), hợp nhất các cây cùng bậc (%llu bước quét). Còn t(H)=%d, m(H)=%d, Φ(H)=%d.",
                     u + 1, dist[u], (unsigned long long)(m.consolidates - cons_before),
                     h->num_trees, h->num_marked, fib_heap_potential(h));
            json_write_fib_step(f, &step_idx, 0, "EXTRACT_MIN", msg, u, -1, -1, V, dist, parent, settled, h,
                                h->min ? h->min->vertex : -1);

            if (target >= 0 && u == target) break;

            int adj_cnt = 0;
            collect_adj_ordered(g, u, adj_buf, &adj_cnt);
            for (int i = 0; i < adj_cnt; i++) {
                int v = adj_buf[i].to;
                double w = adj_buf[i].weight;
                if (settled[v]) continue;
                double nd = dist[u] + w;
                if (nd + DIST_EPS < dist[v]) {
                    double old_d = dist[v];
                    int m_before = h->num_marked;
                    uint64_t cuts_before = m.cuts;
                    uint64_t casc_before = m.cascading_cuts;

                    dist[v] = nd;
                    parent[v] = u;
                    fib_heap_decrease_key(h, v, nd, &m);

                    uint64_t d_cuts = m.cuts - cuts_before;
                    uint64_t d_casc = m.cascading_cuts - casc_before;
                    const char *op_name = "DECREASE_KEY";
                    if (d_casc > 0) {
                        op_name = "CASCADING_CUT";
                        snprintf(msg, sizeof(msg),
                                 "DECREASE-KEY + CASCADING-CUT (cạnh %d→%d): d[%d]→%.6g, cắt %llu lần (gồm %llu cắt dây chuyền vì nút cha đã mark=TRUE)! Φ(H)=%d.",
                                 u + 1, v + 1, v + 1, nd, (unsigned long long)d_cuts, (unsigned long long)d_casc, fib_heap_potential(h));
                    } else if (d_cuts > 0) {
                        op_name = "CUT";
                        if (h->num_marked > m_before) {
                            snprintf(msg, sizeof(msg),
                                     "DECREASE-KEY + CUT (cạnh %d→%d): d[%d]→%.6g, cắt đỉnh %d lên danh sách gốc và đánh dấu nút cha mark=TRUE! Φ(H)=%d.",
                                     u + 1, v + 1, v + 1, nd, v + 1, fib_heap_potential(h));
                        } else {
                            snprintf(msg, sizeof(msg),
                                     "DECREASE-KEY + CUT (cạnh %d→%d): d[%d]→%.6g, cắt đỉnh %d khỏi nút gốc cha đưa lên danh sách gốc. Φ(H)=%d.",
                                     u + 1, v + 1, v + 1, nd, v + 1, fib_heap_potential(h));
                        }
                    } else {
                        if (old_d >= DIST_INF * 0.5) {
                            snprintf(msg, sizeof(msg),
                                     "DECREASE-KEY O(1) (cạnh %d→%d, w=%.6g): Cập nhật d[%d]: ∞ → %.6g (không vi phạm thứ tự heap).",
                                     u + 1, v + 1, w, v + 1, nd);
                        } else {
                            snprintf(msg, sizeof(msg),
                                     "DECREASE-KEY O(1) (cạnh %d→%d, w=%.6g): Giảm d[%d]: %.6g → %.6g (không cần cắt cây).",
                                     u + 1, v + 1, w, v + 1, old_d, nd);
                        }
                    }
                    json_write_fib_step(f, &step_idx, 0, op_name, msg, u, u, v, V, dist, parent, settled, h, v);
                } else {
                    snprintf(msg, sizeof(msg),
                             "Xét cạnh %d→%d (w=%.6g): d[%d]+w = %.6g ≥ d[%d] = %.6g ⇒ Không cập nhật.",
                             u + 1, v + 1, w, u + 1, nd, v + 1, dist[v]);
                    json_write_fib_step(f, &step_idx, 0, "RELAX_SKIP", msg, u, u, v, V, dist, parent, settled, h, -1);
                }
            }
        }

        snprintf(msg, sizeof(msg),
                 "Hoàn tất Dijkstra với Fibonacci Heap! (Tổng: %llu Extract-Min, %llu Decrease-Key, %llu Cut, %llu Cascading-Cut).",
                 (unsigned long long)m.extract_mins, (unsigned long long)m.decrease_keys,
                 (unsigned long long)m.cuts, (unsigned long long)m.cascading_cuts);
        json_write_fib_step(f, &step_idx, 0, "FINISH", msg, -1, -1, -1, V, dist, parent, settled, h, -1);
        fib_heap_free(h);
    }
    fprintf(f, "\n  ]\n}\n");

    fclose(f);
    free(dist);
    free(parent);
    free(settled);
    free(adj_buf);
    return 0;
}
