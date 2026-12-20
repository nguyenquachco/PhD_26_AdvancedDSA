/* ======================================================================================
 * tools/graphlib/graph_stats.h — Thống kê đặc tính đồ thị để hiển thị trên GUI và đưa vào báo cáo.
 * ====================================================================================== */
#ifndef GRAPH_STATS_H
#define GRAPH_STATS_H

#include <stddef.h>
#include "../../core/graph.h"

/* Bộ nhớ của phần CSR (offset + adj + w), tính bằng byte. KHÔNG tính tọa độ x, y. */
size_t graph_bytes(const graph_t *g);

/* In một dòng "GRAPH {...}" (JSON) chứa các đặc tính của đồ thị cho GUI/báo cáo:
 *   n, m, avg_deg, density, deg_min, deg_max, deg_median, w_min, w_max, w_mean,
 *   components, largest_comp, dup_removed, graph_mb, load_ms, proc_peak_mb,
 *   deg_hist + deg_hist_labels, w_hist + w_hist_labels (chia khoảng thích ứng theo dữ liệu, xem print_hist).
 *   load_ms     : thời gian đọc/sinh đồ thị (do nơi gọi đo), chỉ để hiển thị;
 *   dup_removed : số cạnh trùng đã loại (nếu nơi gọi có loại), chỉ để hiển thị. */
void graph_print_stats_json(const graph_t *g, double load_ms, int64_t dup_removed);

#endif /* GRAPH_STATS_H */
