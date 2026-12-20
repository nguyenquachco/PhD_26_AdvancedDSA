/* ======================================================================================
 * common.h — Kiểu dữ liệu và tiện ích dùng chung cho toàn bộ lõi C.
 *
 * File này chứa:
 *   - kiểu khoảng cách dist_t (int64) và giá trị "vô cùng" DIST_INF;
 *   - struct OpStats: bộ đếm các phép toán (mọi heap và Dijkstra cùng ghi vào đây);
 *   - bộ sinh số ngẫu nhiên SplitMix64 (tất định, tái lập được trên mọi máy);
 *   - đồng hồ now_ms(), đo bộ nhớ đỉnh peak_rss_mb();
 *   - xmalloc/xcalloc: cấp phát có kiểm tra lỗi;
 *   - emit(): in một dòng theo giao thức với giao diện (GUI);
 *   - arg_str/arg_int: đọc tham số dòng lệnh dạng "--ten gia_tri".
 *
 * Được dùng bởi: tất cả các file trong engine/.
 * ====================================================================================== */
#ifndef COMMON_H
#define COMMON_H

#include <stdint.h>
#include <stddef.h>

/* Khóa / khoảng cách / trọng số: 64-bit.
 * TẠI SAO 64-bit: trọng số đồ thị đối kháng lên tới ~2n^3 (n = 14 000 -> 5,5e12),
 * vượt xa phạm vi int32 (~2,1e9). Dùng chung một kiểu cho đơn giản. */
typedef int64_t dist_t;
#define DIST_INF INT64_MAX   /* "vô cùng": đỉnh chưa đến được */

/* Bộ đếm phép toán — mọi heap và Dijkstra cùng ghi vào 1 struct này.
 * Các bộ đếm luôn bật (chỉ là tăng một biến uint64_t, chi phí rất nhỏ, và áp dụng
 * như nhau cho cả 3 heap nên không làm lệch phép so sánh). */
typedef struct {
    uint64_t n_insert, n_extract, n_decrease;  /* số lần gọi thao tác heap */
    uint64_t n_relax_scan;   /* số cạnh (cung) được xét trong Dijkstra */
    uint64_t n_compare;      /* số phép so sánh hai khóa bên trong heap */
    uint64_t n_move;         /* BH: số lần đổi chỗ 2 phần tử */
    uint64_t n_link;         /* FH: số lần ghép 2 cây cùng bậc (consolidate) */
    uint64_t n_cut;          /* FH: số lần cắt do chính decrease-key gây ra (cắt trực tiếp) */
    uint64_t n_cascade;      /* FH: số lần cắt DÂY CHUYỀN (cascading cut). Tổng số lần cắt = n_cut + n_cascade */
    uint64_t n_root_scan;    /* FH: số gốc phải duyệt trong consolidate */
    size_t   heap_bytes_cur, heap_bytes_peak;  /* bộ nhớ heap đang dùng / đỉnh (byte) */
} OpStats;

/* Đặt mọi bộ đếm về 0. */
void stats_reset(OpStats *s);
/* Ghi nhận heap vừa cấp phát / giải phóng `bytes` byte (cập nhật cur và peak). */
void stats_alloc(OpStats *s, size_t bytes);
void stats_free(OpStats *s, size_t bytes);

/* ---- Bộ sinh số ngẫu nhiên SplitMix64 ---- */
uint64_t rng_next(uint64_t *state);                 /* số 64-bit ngẫu nhiên kế tiếp */
uint64_t rng_below(uint64_t *state, uint64_t n);    /* số nguyên ngẫu nhiên trong [0, n) */
double   rng_unit(uint64_t *state);                 /* số thực ngẫu nhiên trong [0, 1) */

/* ---- Đồng hồ và bộ nhớ ---- */
double now_ms(void);        /* thời gian tăng đơn điệu, đơn vị mili-giây */
double peak_rss_mb(void);   /* bộ nhớ vật lý đỉnh của tiến trình, đơn vị MB */

/* ---- Cấp phát có kiểm tra ---- */
void *xmalloc(size_t bytes, const char *what);
void *xcalloc(size_t count, size_t size, const char *what);

/* ---- Giao thức với GUI ----
 * In "<prefix> <nội dung>\n" rồi fflush ngay. prefix: LOG, PROGRESS, GRAPH, RUN, DONE, ERROR.
 * TẠI SAO fflush: khi stdout là đường ống (pipe) hệ điều hành đệm toàn phần; không fflush
 * thì GUI chỉ thấy log một lần ở cuối chương trình. */
void emit(const char *prefix, const char *fmt, ...);

/* ---- Ghi vết từng bước (cho lệnh `trace`, bước 07) ----
 * g_trace là biến toàn cục DUY NHẤT của dự án: =1 thì các heap ghi mỗi sự kiện bên trong
 * (đổi chỗ, ghép cây, cắt...) bằng trace_event(); =0 (mặc định) thì không tốn gì ngoài một
 * phép kiểm tra. trace_event in một dòng JSON ra stdout. */
extern int g_trace;
void trace_event(const char *fmt, ...);

/* ---- Đọc tham số dòng lệnh dạng "--ten gia_tri" ---- */
const char *arg_str(int argc, char **argv, const char *name, const char *def);
long long   arg_int(int argc, char **argv, const char *name, long long def);

#endif /* COMMON_H */
