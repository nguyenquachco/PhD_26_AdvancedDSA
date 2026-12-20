// ======================================================================================
// core/graph.h — Đồ thị VÔ HƯỚNG có trọng số, lưu theo dạng CSR (Compressed Sparse Row).
//
// CSR LÀ GÌ
//   Mỗi cạnh vô hướng u–v được lưu thành HAI CUNG có hướng: u -> v và v -> u (để từ đỉnh nào
//   cũng duyệt được sang đỉnh kia). Tất cả các cung được dồn vào hai mảng liền nhau:
//       adj[a] = đỉnh đích của cung thứ a,      w[a] = trọng số của cung thứ a,
//   trong đó các cung xuất phát từ CÙNG một đỉnh nằm cạnh nhau. Mảng offset cho biết đoạn đó:
//       các cung xuất phát từ đỉnh u nằm ở các vị trí a = offset[u], offset[u]+1, ..., offset[u+1]-1.
//
//   Ví dụ: 4 đỉnh, 3 cạnh  0–1 (trọng số 5), 0–2 (trọng số 2), 1–3 (trọng số 7):
//       đỉnh u  :   0        1        2     3
//       offset  :   0        2        4     5     6        (n+1 phần tử; offset[n] = tổng số cung = 2m)
//       adj     : [ 1  2  |  0  3  |  0  |  1 ]
//       w       : [ 5  2  |  5  7  |  2  |  7 ]
//   Duyệt các đỉnh kề của u:  for (a = offset[u]; a < offset[u+1]; a++) { v = adj[a]; trọng số = w[a]; }
//
// TẠI SAO DÙNG CSR (thay vì mỗi đỉnh một danh sách liên kết)
//   - Duyệt kề là duyệt một đoạn mảng liên tục: rất nhanh vì bộ nhớ đệm (cache) đọc trước được.
//   - Gọn: 12 byte mỗi cung (4 byte đỉnh + 8 byte trọng số), không có con trỏ, không có hàng
//     triệu lần malloc. Quan trọng khi đồ thị có tới 24 triệu đỉnh hoặc 10^8 cạnh.
//
// Phần lõi chỉ cần xây đồ thị từ danh sách cạnh. Đọc/ghi file, sinh đồ thị, khử cạnh trùng,
// thống kê... nằm ở tools/graphlib/.
// ======================================================================================
#ifndef CORE_GRAPH_H
#define CORE_GRAPH_H

#include "common.h"

// Một cạnh vô hướng u–v có trọng số w. Đỉnh đánh số từ 0. Dùng làm dữ liệu vào để xây CSR.
typedef struct {
    int32_t u, v;   // hai đầu mút
    dist_t  w;      // trọng số (phải >= 0 vì Dijkstra chỉ đúng với trọng số không âm)
} edge_t;

// Đồ thị dạng CSR. Mọi trường đều có thể đọc trực tiếp (đây là "giao diện đọc trạng thái đồ thị").
typedef struct {
    int32_t  n;        // số đỉnh; các đỉnh là 0, 1, ..., n-1
    int64_t  m;        // số cạnh VÔ HƯỚNG (số cung = 2m)
    int64_t *offset;   // n+1 phần tử: cung của đỉnh u nằm ở [offset[u], offset[u+1])
    int32_t *adj;      // offset[n] phần tử: đỉnh đích của từng cung
    dist_t  *w;        // offset[n] phần tử: trọng số của từng cung
    double  *x, *y;    // tọa độ để VẼ đồ thị (NULL nếu không có). Dijkstra không dùng tới.
} graph_t;

// graph_from_edges — xây đồ thị CSR từ danh sách cạnh.
//   n : số đỉnh (các đỉnh 0..n-1);
//   e : mảng m cạnh; mọi đầu mút phải nằm trong [0, n), nếu sai thì báo lỗi và dừng;
//   m : số cạnh trong mảng e.
// Trả về đồ thị mới (cấp phát động; giải phóng bằng graph_free). x, y được đặt NULL.
// Ý tưởng: "sắp xếp đếm" (counting sort) theo đỉnh xuất phát — đếm bậc, cộng dồn ra offset,
// rồi điền từng cung vào đúng đoạn của nó. Độ phức tạp O(n + m).
graph_t *graph_from_edges(int32_t n, const edge_t *e, int64_t m);

// graph_free — giải phóng đồ thị g và mọi mảng của nó (kể cả x, y nếu có). g có thể là NULL.
void graph_free(graph_t *g);

#endif // CORE_GRAPH_H
