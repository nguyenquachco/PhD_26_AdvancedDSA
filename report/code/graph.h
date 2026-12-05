#ifndef GRAPH_H
#define GRAPH_H

#include "common.h"

// Biểu diễn đồ thị bằng Forward Star (mảng danh sách kề nén tiết kiệm bộ nhớ)
typedef struct {
    int to;
    double weight;
} Edge;

typedef struct {
    int num_vertices;     // V (đánh số 0..V-1)
    int num_edges;        // E (số cạnh logic của đồ thị)
    int is_directed;      // 1 = có hướng, 0 = vô hướng
    int *head;            // Mảng kích thước V, khởi tạo -1
    int *next;            // Mảng liên kết cung tiếp theo
    Edge *edges;          // Mảng lưu các cung
    int edge_count;       // Tổng số cung vật lý (vô hướng = 2*E)
    int edge_capacity;    // Sức chứa hiện tại của mảng edges/next
} Graph;

typedef struct {
    int num_vertices;
    int num_edges;
    int is_directed;
    double density;       // E / (V*(V-1)) với có hướng, 2E / (V*(V-1)) với vô hướng
    int min_degree;
    int max_degree;
    double avg_degree;
    double min_weight;
    double max_weight;
    double avg_weight;
} GraphStats;

Graph *graph_create(int V, int initial_edge_cap, int is_directed);
void graph_free(Graph *g);
void graph_add_edge(Graph *g, int u, int v, double w);

// Đọc đồ thị từ file text: dòng đầu "V E is_directed", các dòng sau "u v w"
Graph *graph_load_from_file(const char *path);

// Tính thống kê đặc trưng đầu vào của đồ thị
GraphStats graph_compute_stats(const Graph *g);

// 4 bộ sinh đồ thị theo đúng đặc tả 03_dac_ta_ky_thuat_c_va_json.md
Graph *graph_gen_sparse_road(int V, double avg_deg, uint64_t seed);
Graph *graph_gen_medium_random(int V, double avg_deg, uint64_t seed);
Graph *graph_gen_dense_random(int V, double density, uint64_t seed);
Graph *graph_gen_dense_adversarial(int V, double density, uint64_t seed);

// Hàm tiện ích chọn bộ sinh theo tên chuỗi
Graph *graph_generate_by_name(const char *type_name, int V, double param, uint64_t seed);

#endif // GRAPH_H
