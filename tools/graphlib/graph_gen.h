/* ======================================================================================
 * tools/graphlib/graph_gen.h — Bộ sinh đồ thị tự tạo.
 *
 * Bốn loại:
 *   gen_geo   ngẫu nhiên "mô phỏng thực tế": điểm trên mặt phẳng, nối láng giềng gần, thêm ít
 *             cạnh xa, rồi thêm cạnh ngẫu nhiên cho đủ số cạnh yêu cầu (thưa .. dày).
 *   gen_adv   đồ thị đầy đủ "đối kháng" theo đúng công thức trong đề bài: ép mọi cạnh đều gây
 *             decrease-key thật sự.
 *   gen_band  như gen_adv nhưng chỉ nối i với j <= i + k, để dùng được cho n lớn.
 *   gen_small đồ thị nhỏ (<= 30 đỉnh) ngẫu nhiên, dùng cho demo.
 * Mọi loại đều tất định theo seed (dùng SplitMix64 trong util.h): cùng tham số cho cùng đồ thị
 * trên mọi máy.
 * ====================================================================================== */
#ifndef GRAPH_GEN_H
#define GRAPH_GEN_H

#include "../../core/graph.h"

/* Đồ thị ngẫu nhiên mô phỏng mạng giao thông, N đỉnh, khoảng M cạnh (con số thật có thể lệch
 * nhẹ do cạnh trùng bị loại — hãy dùng g->m). long_frac: tỉ lệ cạnh "xa" so với N (ví dụ 0.01).
 * Tọa độ nằm trong hình vuông [0,1000)^2; trọng số = khoảng cách Euclid x 100 (làm tròn, >= 1).
 * verbose != 0: in LOG tiến độ từng bước. Trả về NULL (và in ERROR) nếu tham số không hợp lệ. */
graph_t *gen_geo(int32_t N, int64_t M, uint64_t seed, double long_frac, int verbose);

/* Đồ thị đầy đủ đối kháng: n đỉnh, n(n-1)/2 cạnh. Đỉnh nguồn nên là chỉ số 0. n >= 2. */
graph_t *gen_adv(int32_t n);

/* Đồ thị đối kháng dạng dải: cạnh (i, j) chỉ có khi j - i <= k. */
graph_t *gen_band(int32_t n, int32_t k);

/* Đồ thị nhỏ liên thông: n đỉnh (2..30), m cạnh (được giới hạn trong [n-1, n(n-1)/2]),
 * trọng số nguyên 1..wmax, tọa độ đặt trên vòng tròn có nhiễu. */
graph_t *gen_small(int32_t n, int64_t m, uint64_t seed, int wmax);

#endif /* GRAPH_GEN_H */
