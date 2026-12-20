/* ======================================================================================
 * tools/graphlib/util.h — Tiện ích cho các CHƯƠNG TRÌNH (không thuộc phần lõi):
 *   - emit()           : in một dòng theo giao thức với giao diện (GUI);
 *   - arg_str/arg_int  : đọc tham số dòng lệnh dạng "--ten gia_tri";
 *   - now_ms, peak_rss_mb : đồng hồ và bộ nhớ đỉnh của tiến trình;
 *   - rng_*            : bộ sinh số ngẫu nhiên SplitMix64 (tất định, giống nhau trên mọi máy).
 * Dùng bởi tools/, benchmark/ và gui/trace/.
 * ====================================================================================== */
#ifndef TOOLS_UTIL_H
#define TOOLS_UTIL_H

#include <stdint.h>

/* ---- Giao thức với GUI ----
 * In "<prefix> <nội dung>\n" ra stdout rồi fflush ngay. prefix: LOG, PROGRESS, GRAPH, RUN, DONE, ERROR.
 * TẠI SAO fflush: khi stdout là đường ống (pipe) tới GUI, hệ điều hành gom nhiều dòng rồi mới gửi;
 * không fflush thì GUI chỉ thấy nhật ký một lần ở cuối chương trình. */
void emit(const char *prefix, const char *fmt, ...);

/* ---- Tham số dòng lệnh ---- */
/* Tìm "--name" trong argv, trả về chuỗi đứng ngay sau nó; không có thì trả về def. */
const char *arg_str(int argc, char **argv, const char *name, const char *def);
/* Như arg_str nhưng đổi sang số nguyên. */
long long   arg_int(int argc, char **argv, const char *name, long long def);

/* ---- Đồng hồ và bộ nhớ ---- */
double now_ms(void);        /* thời gian tăng đơn điệu, đơn vị mili-giây */
double peak_rss_mb(void);   /* bộ nhớ vật lý đỉnh của tiến trình, đơn vị MB */

/* ---- Bộ sinh số ngẫu nhiên SplitMix64 ----
 * Trạng thái là một số 64 bit do nơi gọi giữ; cùng trạng thái ban đầu (seed) cho cùng dãy số.
 * TẠI SAO không dùng rand(): rand() của mỗi trình biên dịch cho dãy khác nhau, còn SplitMix64 cho
 * kết quả giống hệt trên mọi máy, nên đồ thị sinh theo seed tái lập được. */
uint64_t rng_next(uint64_t *state);                 /* số 64 bit ngẫu nhiên kế tiếp */
uint64_t rng_below(uint64_t *state, uint64_t n);    /* số nguyên ngẫu nhiên trong [0, n) */
double   rng_unit(uint64_t *state);                 /* số thực ngẫu nhiên trong [0, 1) */

#endif /* TOOLS_UTIL_H */
