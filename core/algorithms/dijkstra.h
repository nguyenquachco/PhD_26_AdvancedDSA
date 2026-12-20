// ======================================================================================
// core/algorithms/dijkstra.h — Thuật toán Dijkstra: đường đi ngắn nhất từ MỘT đỉnh nguồn tới
// MỌI đỉnh của đồ thị có trọng số KHÔNG ÂM.
//
// BA PHIÊN BẢN, cấu trúc GIỐNG HỆT nhau, chỉ khác loại hàng đợi ưu tiên:
//     dijkstra_bh   dùng Binary Heap
//     dijkstra_fh   dùng Fibonacci Heap (con trỏ)
//     dijkstra_fhp  dùng Fibonacci Heap (chỉ số 32 bit)
// TẠI SAO viết ba hàm riêng thay vì một hàm chung (dùng any_heap_t hoặc con trỏ hàm): mỗi lệnh gọi
// heap là lời gọi TRỰC TIẾP, không qua lệnh switch hay con trỏ hàm, nên thời gian đo được phản
// ánh đúng chi phí của heap. Đặt ba hàm cạnh nhau sẽ thấy chúng chỉ khác tên các hàm heap.
//
// Yêu cầu: mọi trọng số >= 0 (với cạnh âm, Dijkstra cho kết quả sai — xem dijkstra.c).
// Đo thời gian KHÔNG nằm ở đây: core/benchmark/benchmark.c bấm giờ quanh lời gọi hàm.
// ======================================================================================
#ifndef DIJKSTRA_H
#define DIJKSTRA_H

#include "../graph.h"

// Trạng thái của một đỉnh trong lúc chạy.
#define ST_UNSEEN  0   // chưa gặp: chưa có đường đi nào tới đỉnh này
#define ST_IN_HEAP 1   // đang ở trong heap: đã có khoảng cách tạm thời, còn có thể giảm
#define ST_DONE    2   // đã chốt: khoảng cách chắc chắn là ngắn nhất

// Kết quả của một lần chạy. Mọi trường đều có thể đọc trực tiếp.
typedef struct {
    dist_t  *dist;     // dist[v] = độ dài đường ngắn nhất từ nguồn tới v; DIST_INF nếu không tới được
    int32_t *prev;     // prev[v] = đỉnh đứng ngay trước v trên đường ngắn nhất; -1 nếu không có.
                       // Lần ngược prev từ v về nguồn sẽ được chính đường đi đó.
    uint8_t *state;    // state[v] = ST_UNSEEN / ST_IN_HEAP / ST_DONE (khi chạy xong: DONE hoặc UNSEEN)
    int32_t  reached;  // số đỉnh tới được từ nguồn (kể cả nguồn)
} sssp_result_t;       // SSSP = Single-Source Shortest Paths: đường ngắn nhất từ một nguồn

// sssp_alloc — cấp ba mảng của kết quả cho đồ thị n đỉnh.
// Cấp MỘT lần rồi dùng lại cho nhiều lần chạy (mỗi lần chạy tự ghi đè toàn bộ mảng).
void sssp_alloc(sssp_result_t *r, int32_t n);

// sssp_free — trả lại bộ nhớ của kết quả.
void sssp_free(sssp_result_t *r);

// dijkstra_bh / dijkstra_fh / dijkstra_fhp — chạy Dijkstra từ đỉnh nguồn src.
//   g   : đồ thị (không bị thay đổi);
//   src : đỉnh nguồn, 0 <= src < g->n;
//   r   : nơi ghi kết quả (đã sssp_alloc với n = g->n);
//   st  : bộ đếm thao tác; được đặt về 0 ở đầu hàm, khi kết thúc chứa số lần insert,
//         extract-min, decrease-key, số cung đã xét... và heap_bytes_peak của lần chạy này.
// Độ phức tạp: O((n + m) log n) với Binary Heap; O(m + n log n) với Fibonacci Heap.
void dijkstra_bh (const graph_t *g, int32_t src, sssp_result_t *r, op_stats_t *st);
void dijkstra_fh (const graph_t *g, int32_t src, sssp_result_t *r, op_stats_t *st);
void dijkstra_fhp(const graph_t *g, int32_t src, sssp_result_t *r, op_stats_t *st);

#endif // DIJKSTRA_H
