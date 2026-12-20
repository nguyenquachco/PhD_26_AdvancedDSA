/* ======================================================================================
 * tools/graphlib/graph_io.h — Đọc và ghi file đồ thị theo ĐỊNH DẠNG CHUẨN của dự án.
 *
 *   dòng 1        : n m
 *   m dòng tiếp   : u v d      cạnh vô hướng u–v (đỉnh đánh số từ 0), trọng số nguyên d >= 0
 *   n dòng tiếp   : i name x y chỉ số đỉnh, tên (không chứa dấu cách), tọa độ
 *
 * Mọi đồ thị của dự án (dữ liệu thực, đồ thị nhỏ, đồ thị sinh ra) đều dùng đúng một định
 * dạng này nên chỉ cần một bộ đọc duy nhất.
 * ====================================================================================== */
#ifndef GRAPH_IO_H
#define GRAPH_IO_H

#include "../../core/graph.h"

/* Đọc file định dạng chuẩn. Trả về NULL (và in ERROR kèm số dòng) nếu file sai.
 *   want_coords = 0: dừng ngay sau m dòng cạnh, KHÔNG đọc n dòng đỉnh.
 *     TẠI SAO: Dijkstra không cần tên/tọa độ; bỏ qua giúp đọc nhanh hơn và tiết kiệm
 *     16 byte/đỉnh (với đồ thị 24 triệu đỉnh là ~380 MB). Tên đỉnh do GUI tự đọc.
 *   want_coords = 1: đọc thêm tọa độ vào g->x, g->y (bỏ qua cột tên).
 * Với file lớn, in tiến độ "PROGRESS" và "LOG" mỗi 5 triệu dòng. */
graph_t *graph_load(const char *path, int want_coords);

/* Ghi đồ thị ra file định dạng chuẩn. names: mảng n tên đỉnh, hoặc NULL để dùng tên "1".."n"
 * (đỉnh i có tên i+1, giống cách đánh số của giáo trình). Tọa độ lấy từ g->x, g->y
 * (nếu NULL thì ghi 0). Trả về 0 nếu thành công, khác 0 nếu lỗi. */
int graph_save(const graph_t *g, const char *path, char **names);

#endif /* GRAPH_IO_H */
