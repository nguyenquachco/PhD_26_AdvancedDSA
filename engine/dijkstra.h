/* ======================================================================================
 * dijkstra.h — Thuật toán Dijkstra tìm đường đi ngắn nhất từ một đỉnh nguồn tới mọi đỉnh.
 *
 * Có BA phiên bản viết riêng, cấu trúc GIỐNG HỆT nhau, chỉ khác loại heap:
 *     dijkstra_bh   dùng Binary Heap
 *     dijkstra_fh   dùng Fibonacci Heap (con trỏ)
 *     dijkstra_fhp  dùng Fibonacci Heap (pool, chỉ số 32-bit)
 * TẠI SAO viết riêng 3 hàm thay vì dùng con trỏ hàm hay macro: mỗi lệnh gọi heap là gọi
 * trực tiếp (không qua gián tiếp) nên phép đo thời gian không bị lệch, và người đọc đặt 3
 * hàm cạnh nhau chỉ thấy khác tên heap.
 * Thêm một bản "ngây thơ" O(n^2) không dùng heap, chỉ để làm đáp án đối chiếu khi kiểm thử.
 *
 * Yêu cầu: trọng số không âm (Dijkstra sai nếu có cạnh âm).
 * ====================================================================================== */
#ifndef DIJKSTRA_H
#define DIJKSTRA_H

#include "graph.h"

/* Trạng thái của một đỉnh trong lúc chạy. */
#define ST_UNSEEN  0   /* chưa gặp lần nào */
#define ST_IN_HEAP 1   /* đã được chèn vào heap, khoảng cách tạm thời còn có thể giảm */
#define ST_DONE    2   /* đã chốt: khoảng cách chắc chắn là ngắn nhất */

typedef struct {
    dist_t  *dist;     /* dist[v]: khoảng cách ngắn nhất từ nguồn; DIST_INF nếu không đến được */
    int32_t *prev;     /* prev[v]: đỉnh liền trước v trên đường ngắn nhất; -1 nếu không có */
    uint8_t *state;    /* ST_UNSEEN / ST_IN_HEAP / ST_DONE */
    int32_t  reached;  /* số đỉnh đến được (kể cả nguồn) */
} SSSPResult;

/* Cấp phát bộ chứa kết quả cho đồ thị n đỉnh (làm 1 lần, dùng lại cho nhiều lần chạy). */
void sssp_alloc(SSSPResult *r, int32_t n);
void sssp_free(SSSPResult *r);

/* "Dấu vân tay" 64-bit của mảng dist và tập đỉnh đến được: hai lần chạy cho cùng
 * checksum <=> (gần như chắc chắn) cùng kết quả. Không phụ thuộc prev (vì prev có thể khác
 * nhau khi có nhiều đường ngắn bằng nhau). */
uint64_t sssp_checksum(const SSSPResult *r, int32_t n);

/* Chạy Dijkstra từ đỉnh src. Ghi kết quả vào r, các bộ đếm vào st (được reset đầu hàm).
 * Trả về thời gian chạy (ms), TÍNH CẢ khởi tạo/giải phóng heap và mảng kết quả. */
double dijkstra_bh (const Graph *g, int32_t src, SSSPResult *r, OpStats *st);
double dijkstra_fh (const Graph *g, int32_t src, SSSPResult *r, OpStats *st);
double dijkstra_fhp(const Graph *g, int32_t src, SSSPResult *r, OpStats *st);

/* Dijkstra O(n^2) không dùng heap: mỗi vòng tìm đỉnh chưa chốt có dist nhỏ nhất bằng duyệt
 * tuyến tính. Chỉ dùng kiểm thử trên đồ thị nhỏ. dist_out có n phần tử. */
void dijkstra_naive(const Graph *g, int32_t src, dist_t *dist_out);

#endif /* DIJKSTRA_H */
