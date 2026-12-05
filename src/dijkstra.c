#include "dijkstra.h"
#include "binary_heap.h"
#include "fib_heap.h"
#include "fib_heap_pool.h"
#include <stdlib.h>

// ============================================================================
// 1. Thuật toán Dijkstra sử dụng Binary Min-Heap - Độ phức tạp O((V + E) log V)
// ============================================================================
void dijkstra_binary_heap(const Graph *g, int src, double *dist, int *parent, HeapMetrics *m) {
    int V = g->num_vertices;                        // Lấy tổng số đỉnh của đồ thị
    uint8_t *settled = (uint8_t *)calloc((size_t)V, sizeof(uint8_t)); // Tập S các đỉnh đã tối ưu
    metrics_init(m);                                // Đặt lại toàn bộ bộ đếm hiệu năng về 0

    for (int i = 0; i < V; i++) {                   // Khởi tạo nhãn khoảng cách ban đầu
        dist[i] = DIST_INF;                         // Mọi đỉnh ban đầu cách nguồn là vô cực
        parent[i] = -1;                             // Chưa có đỉnh cha trên cây đường đi ngắn nhất
    }
    dist[src] = 0.0;                                // Đỉnh xuất phát src có khoảng cách bằng 0

    double t0 = now_ms();                           // Bắt đầu bấm giờ thực thi thuần thuật toán
    BinaryHeap *h = bin_heap_create(V, m);          // Cấp phát Binary Heap rỗng sức chứa V

    // Chèn toàn bộ V đỉnh vào hàng đợi ưu tiên Q theo đúng chuẩn CLRS / Bài giảng 12
    for (int v = 0; v < V; v++) {
        bin_heap_insert(h, v, dist[v], m);          // Chi phí O(log V) mỗi đỉnh
    }

    // Vòng lặp chính Dijkstra: mỗi bước chọn và chốt tối ưu 1 đỉnh gần nguồn nhất
    while (!bin_heap_is_empty(h)) {
        BinHeapNode min_node = bin_heap_extract_min(h, m); // Rút đỉnh u có d[u] nhỏ nhất - O(log V)
        int u = min_node.vertex;
        if (u < 0 || dist[u] >= DIST_INF * 0.5) break;     // Các đỉnh còn lại không liên thông -> dừng
        settled[u] = 1;                             // Đưa đỉnh u vào tập đã tối ưu S

        // Duyệt toàn bộ danh sách cạnh kề đi ra từ u để nới lỏng (Relaxation)
        for (int e = g->head[u]; e != -1; e = g->next[e]) {
            if (m) m->edge_checks++;                // Đếm 1 lần kiểm tra cạnh
            int v = g->edges[e].to;                 // Đỉnh đích v của cạnh (u, v)
            if (settled[v]) continue;               // Bỏ qua nếu v đã chốt tối ưu trong S
            double nd = dist[u] + g->edges[e].weight; // Tính khoảng cách mới nếu đi qua u
            if (nd + DIST_EPS < dist[v]) {          // Nếu đường đi qua u ngắn hơn nhãn hiện tại
                dist[v] = nd;                       // Cập nhật nhãn khoảng cách mới cho v
                parent[v] = u;                      // Lưu đỉnh cha trên đường đi ngắn nhất
                bin_heap_decrease_key(h, v, nd, m); // Giảm khóa v trong Binary Heap - O(log V)
            }
        }
    }

    double t1 = now_ms();                           // Kết thúc bấm giờ
    if (m) m->elapsed_ms = t1 - t0;                 // Lưu thời gian chạy (mili-giây)

    bin_heap_free(h);                               // Giải phóng Heap
    free(settled);                                  // Giải phóng mảng đánh dấu tập S
}

// ============================================================================
// 2. Thuật toán Dijkstra sử dụng Fibonacci Heap Con trỏ (48B) - O(V log V + E)
// ============================================================================
void dijkstra_fib_heap_ptr(const Graph *g, int src, double *dist, int *parent, HeapMetrics *m) {
    int V = g->num_vertices;
    uint8_t *settled = (uint8_t *)calloc((size_t)V, sizeof(uint8_t));
    metrics_init(m);

    for (int i = 0; i < V; i++) {                   // Khởi tạo khoảng cách vô cực và cha -1
        dist[i] = DIST_INF;
        parent[i] = -1;
    }
    dist[src] = 0.0;                                // Đỉnh nguồn có khoảng cách 0

    double t0 = now_ms();                           // Bắt đầu đo thời gian
    FibHeap *h = fib_heap_create(V, m);             // Tạo Fibonacci Heap rỗng (con trỏ 48B)

    for (int v = 0; v < V; v++) {                   // Chèn lười V đỉnh vào danh sách gốc - O(1)/đỉnh
        fib_heap_insert(h, v, dist[v], m);
    }

    while (!fib_heap_is_empty(h)) {
        double u_key = DIST_INF;
        int u = fib_heap_extract_min(h, &u_key, m); // Rút đỉnh min và CONSOLIDATE - O(log V) khấu hao
        if (u < 0 || u_key >= DIST_INF * 0.5) break;
        settled[u] = 1;                             // Chốt tối ưu đỉnh u

        for (int e = g->head[u]; e != -1; e = g->next[e]) {
            if (m) m->edge_checks++;
            int v = g->edges[e].to;
            if (settled[v]) continue;
            double nd = dist[u] + g->edges[e].weight;
            if (nd + DIST_EPS < dist[v]) {          // Điều kiện nới lỏng cạnh thành công
                dist[v] = nd;                       // Cập nhật khoảng cách mới
                parent[v] = u;                      // Cập nhật đỉnh cha
                fib_heap_decrease_key(h, v, nd, m); // Giảm khóa (CUT/CASCADING-CUT) - O(1) khấu hao
            }
        }
    }

    double t1 = now_ms();
    if (m) m->elapsed_ms = t1 - t0;

    fib_heap_free(h);
    free(settled);
}

// ============================================================================
// 3. Thuật toán Dijkstra sử dụng Fibonacci Heap Mảng chỉ số (32B) - O(V log V + E)
// ============================================================================
void dijkstra_fib_heap_pool(const Graph *g, int src, double *dist, int *parent, HeapMetrics *m) {
    int V = g->num_vertices;
    uint8_t *settled = (uint8_t *)calloc((size_t)V, sizeof(uint8_t));
    metrics_init(m);

    for (int i = 0; i < V; i++) {                   // Khởi tạo khoảng cách và mảng cha
        dist[i] = DIST_INF;
        parent[i] = -1;
    }
    dist[src] = 0.0;

    double t0 = now_ms();                           // Bắt đầu đo thời gian
    FibHeapPool *h = fib_pool_create(V, m);         // Cấp phát 1 khối mảng liên tục V * 32 byte

    for (int v = 0; v < V; v++) {                   // Chèn V đỉnh trực tiếp vào pool[v] - O(1)
        fib_pool_insert(h, v, dist[v], m);
    }

    while (!fib_pool_is_empty(h)) {
        double u_key = DIST_INF;
        int u = fib_pool_extract_min(h, &u_key, m); // Rút min và hợp nhất bằng chỉ số int32_t
        if (u < 0 || u_key >= DIST_INF * 0.5) break;
        settled[u] = 1;

        for (int e = g->head[u]; e != -1; e = g->next[e]) {
            if (m) m->edge_checks++;
            int v = g->edges[e].to;
            if (settled[v]) continue;
            double nd = dist[u] + g->edges[e].weight;
            if (nd + DIST_EPS < dist[v]) {
                dist[v] = nd;
                parent[v] = u;
                fib_pool_decrease_key(h, v, nd, m); // Giảm khóa tại chỗ trên pool[v] - O(1) khấu hao
            }
        }
    }

    double t1 = now_ms();
    if (m) m->elapsed_ms = t1 - t0;

    fib_pool_free(h);
    free(settled);
}

// So sánh sai lệch giữa hai mảng khoảng cách ngắn nhất để đảm bảo 3 cấu trúc cho kết quả đồng nhất 100%
int verify_distances(int V, const double *d1, const double *d2) {
    for (int i = 0; i < V; i++) {
        if (d1[i] >= DIST_INF * 0.5 && d2[i] >= DIST_INF * 0.5) continue; // Đều không tới được
        if (fabs(d1[i] - d2[i]) > 1e-6) {
            return 0;                               // Phát hiện sai lệch -> báo lỗi ngay
        }
    }
    return 1;                                       // Khớp hoàn toàn mọi đỉnh
}
