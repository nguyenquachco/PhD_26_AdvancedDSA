#include "graph.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Graph *graph_create(int V, int initial_edge_cap, int is_directed) {
    Graph *g = (Graph *)calloc(1, sizeof(Graph));
    if (!g) return NULL;
    if (initial_edge_cap < 16) initial_edge_cap = 16;

    g->num_vertices = V;
    g->num_edges = 0;
    g->is_directed = is_directed ? 1 : 0;
    g->edge_count = 0;
    g->edge_capacity = initial_edge_cap;

    g->head = (int *)malloc((size_t)V * sizeof(int));
    g->next = (int *)malloc((size_t)initial_edge_cap * sizeof(int));
    g->edges = (Edge *)malloc((size_t)initial_edge_cap * sizeof(Edge));
    if (!g->head || !g->next || !g->edges) {
        graph_free(g);
        return NULL;
    }
    for (int i = 0; i < V; i++) {
        g->head[i] = -1;
    }
    return g;
}

void graph_free(Graph *g) {
    if (!g) return;
    free(g->head);
    free(g->next);
    free(g->edges);
    free(g);
}

static void graph_add_directed_arc(Graph *g, int u, int v, double w) {
    if (g->edge_count >= g->edge_capacity) {
        int new_cap = g->edge_capacity * 2;
        int *new_next = (int *)realloc(g->next, (size_t)new_cap * sizeof(int));
        Edge *new_edges = (Edge *)realloc(g->edges, (size_t)new_cap * sizeof(Edge));
        if (!new_next || !new_edges) {
            fprintf(stderr, "Loi cap phat bo nho khi mo rong do thi!\n");
            exit(1);
        }
        g->next = new_next;
        g->edges = new_edges;
        g->edge_capacity = new_cap;
    }
    int idx = g->edge_count++;
    g->edges[idx].to = v;
    g->edges[idx].weight = w;
    g->next[idx] = g->head[u];
    g->head[u] = idx;
}

void graph_add_edge(Graph *g, int u, int v, double w) {
    if (!g || u < 0 || u >= g->num_vertices || v < 0 || v >= g->num_vertices) return;
    graph_add_directed_arc(g, u, v, w);
    if (!g->is_directed) {
        graph_add_directed_arc(g, v, u, w);
    }
    g->num_edges++;
}

Graph *graph_load_from_file(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) return NULL;
    int V = 0, E = 0, directed = 1;
    if (fscanf(f, "%d %d %d", &V, &E, &directed) != 3 || V <= 0) {
        fclose(f);
        return NULL;
    }
    int cap = directed ? (E + 4) : (2 * E + 4);
    Graph *g = graph_create(V, cap, directed);
    if (!g) {
        fclose(f);
        return NULL;
    }
    for (int i = 0; i < E; i++) {
        int u, v;
        double w;
        if (fscanf(f, "%d %d %lf", &u, &v, &w) != 3) break;
        graph_add_edge(g, u, v, w);
    }
    fclose(f);
    return g;
}

GraphStats graph_compute_stats(const Graph *g) {
    GraphStats s;
    memset(&s, 0, sizeof(GraphStats));
    if (!g || g->num_vertices <= 0) return s;

    s.num_vertices = g->num_vertices;
    s.num_edges = g->num_edges;
    s.is_directed = g->is_directed;

    double max_possible = (double)g->num_vertices * (double)(g->num_vertices - 1);
    if (!g->is_directed) max_possible /= 2.0;
    s.density = (max_possible > 0.0) ? ((double)g->num_edges / max_possible) : 0.0;

    int min_d = 1000000000;
    int max_d = 0;
    double sum_d = 0.0;
    double min_w = DIST_INF;
    double max_w = 0.0;
    double sum_w = 0.0;
    int arc_cnt = 0;

    for (int u = 0; u < g->num_vertices; u++) {
        int deg = 0;
        for (int e = g->head[u]; e != -1; e = g->next[e]) {
            deg++;
            double w = g->edges[e].weight;
            if (w < min_w) min_w = w;
            if (w > max_w) max_w = w;
            sum_w += w;
            arc_cnt++;
        }
        if (deg < min_d) min_d = deg;
        if (deg > max_d) max_d = deg;
        sum_d += (double)deg;
    }

    s.min_degree = (g->num_vertices > 0) ? min_d : 0;
    s.max_degree = max_d;
    s.avg_degree = (g->num_vertices > 0) ? (sum_d / (double)g->num_vertices) : 0.0;
    s.min_weight = (arc_cnt > 0) ? min_w : 0.0;
    s.max_weight = (arc_cnt > 0) ? max_w : 0.0;
    s.avg_weight = (arc_cnt > 0) ? (sum_w / (double)arc_cnt) : 0.0;
    return s;
}

// 1. Đồ thị thưa dạng lưới/đường bộ ngoại ô (E ~ 3V..4V)
Graph *graph_gen_sparse_road(int V, double avg_deg, uint64_t seed) {
    if (avg_deg < 2.0) avg_deg = 3.5;
    int est_edges = (int)((double)V * avg_deg) + V;
    Graph *g = graph_create(V, est_edges, 1);
    RngState rng;
    rng_seed(&rng, seed);

    // Tạo mạch liên thông chính đảm bảo mọi đỉnh đều tới được
    for (int i = 0; i < V - 1; i++) {
        graph_add_edge(g, i, i + 1, (double)rng_next_int(&rng, 1, 100));
    }
    if (V > 2) {
        graph_add_edge(g, V - 1, 0, (double)rng_next_int(&rng, 1, 100));
    }

    // Thêm cạnh lân cận kiểu lưới 2D (giao thông đường bộ)
    int cols = (int)sqrt((double)V);
    if (cols < 2) cols = 2;
    for (int i = 0; i < V; i++) {
        if (i + cols < V) {
            graph_add_edge(g, i, i + cols, (double)rng_next_int(&rng, 1, 100));
            graph_add_edge(g, i + cols, i, (double)rng_next_int(&rng, 1, 100));
        }
        if (i - 1 >= 0 && (i % cols != 0)) {
            graph_add_edge(g, i, i - 1, (double)rng_next_int(&rng, 1, 100));
        }
    }

    // Bổ sung thêm các cạnh cục bộ ngẫu nhiên nếu avg_deg yêu cầu cao hơn
    int target_edges = (int)((double)V * avg_deg);
    while (g->num_edges < target_edges && V > 2) {
        int u = rng_next_int(&rng, 0, V - 1);
        int delta = rng_next_int(&rng, -6, 6);
        int v = u + delta;
        if (v < 0) v += V;
        if (v >= V) v -= V;
        if (u != v) {
            graph_add_edge(g, u, v, (double)rng_next_int(&rng, 1, 100));
        }
    }
    return g;
}

// 2. Đồ thị mật độ trung bình (E ~ V * avg_deg, mặc định ~ 2*V*log2(V))
Graph *graph_gen_medium_random(int V, double avg_deg, uint64_t seed) {
    if (avg_deg <= 0.0) {
        avg_deg = 2.0 * log2((V > 2) ? (double)V : 2.0);
    }
    int target_edges = (int)((double)V * avg_deg);
    if (target_edges < V) target_edges = V;
    Graph *g = graph_create(V, target_edges + V, 1);
    RngState rng;
    rng_seed(&rng, seed);

    for (int i = 0; i < V - 1; i++) {
        graph_add_edge(g, i, i + 1, (double)rng_next_int(&rng, 1, 1000));
    }
    if (V > 2) {
        graph_add_edge(g, V - 1, 0, (double)rng_next_int(&rng, 1, 1000));
    }
    while (g->num_edges < target_edges && V > 1) {
        int u = rng_next_int(&rng, 0, V - 1);
        int v = rng_next_int(&rng, 0, V - 1);
        if (u != v) {
            graph_add_edge(g, u, v, (double)rng_next_int(&rng, 1, 1000));
        }
    }
    return g;
}

// 3. Đồ thị dày ngẫu nhiên (mật độ density trong (0, 1])
Graph *graph_gen_dense_random(int V, double density, uint64_t seed) {
    if (density <= 0.0 || density > 1.0) density = 0.5;
    int est_edges = (int)(density * (double)V * (double)(V - 1)) + V + 16;
    Graph *g = graph_create(V, est_edges, 1);
    RngState rng;
    rng_seed(&rng, seed);

    // Đảm bảo liên thông cơ bản
    for (int i = 0; i < V - 1; i++) {
        graph_add_edge(g, i, i + 1, (double)rng_next_int(&rng, 1, 100000));
    }
    for (int u = 0; u < V; u++) {
        for (int v = 0; v < V; v++) {
            if (u == v || (v == u + 1)) continue;
            if (rng_next_double(&rng) < density) {
                graph_add_edge(g, u, v, (double)rng_next_int(&rng, 1, 100000));
            }
        }
    }
    return g;
}

/*
 * 4. Đồ thị dày bất lợi ép tối đa Decrease-Key (Theta(E) lần Decrease-Key!)
 * Cạnh trục (i, i+1) có trọng số 2 -> d*[i] = 2*i.
 * Với mọi cặp (i, j) mà j > i + 1: trọng số w(i, j) = 2*j + (V - i) * 3.
 * Khi duyệt đỉnh i: d[i] + w(i, j) = 2*j + 3*V - i (giảm nghiêm ngặt khi i tăng),
 * nên 100% các cạnh (i, j) được sinh ra đều kích hoạt lệnh Decrease-Key!
 */
Graph *graph_gen_dense_adversarial(int V, double density, uint64_t seed) {
    if (density <= 0.0 || density > 1.0) density = 1.0;
    int max_upper = (V * (V - 1)) / 2;
    int est_edges = (int)(density * (double)max_upper) + V + 16;
    Graph *g = graph_create(V, est_edges, 1);
    RngState rng;
    rng_seed(&rng, seed);

    // Cạnh trục chính đảm bảo thứ tự rút đỉnh 0, 1, 2, ..., V-1
    for (int i = 0; i < V - 1; i++) {
        graph_add_edge(g, i, i + 1, 2.0);
    }

    // Các cạnh ép giảm khóa từ i tới j > i + 1
    for (int i = 0; i < V - 2; i++) {
        for (int j = i + 2; j < V; j++) {
            if (density >= 0.999 || rng_next_double(&rng) < density) {
                double w = 2.0 * (double)j + (double)(V - i) * 3.0;
                graph_add_edge(g, i, j, w);
            }
        }
    }
    return g;
}

Graph *graph_generate_by_name(const char *type_name, int V, double param, uint64_t seed) {
    if (strcmp(type_name, "sparse_road") == 0) {
        return graph_gen_sparse_road(V, param, seed);
    } else if (strcmp(type_name, "medium_random") == 0) {
        return graph_gen_medium_random(V, param, seed);
    } else if (strcmp(type_name, "dense_random") == 0) {
        return graph_gen_dense_random(V, param, seed);
    } else if (strcmp(type_name, "dense_adversarial") == 0) {
        return graph_gen_dense_adversarial(V, param, seed);
    }
    return NULL;
}
