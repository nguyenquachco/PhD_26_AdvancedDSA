/* ======================================================================================
 * tools/graphlib/graph_stats.c — Thống kê đặc tính đồ thị (xem graph_stats.h).
 * ====================================================================================== */
#include "graph_stats.h"
#include "graph_clean.h"
#include "util.h"

#include <stdio.h>
#include <stdlib.h>

size_t graph_bytes(const graph_t *g) {
    size_t arcs = (size_t)g->offset[g->n];
    return ((size_t)g->n + 1) * sizeof(int64_t) + arcs * (sizeof(int32_t) + sizeof(dist_t));
}

/* --------------------------------------------------------------------------------------
 * Thống kê
 * -------------------------------------------------------------------------------------- */

/* Biểu đồ phân bố (bậc đỉnh, trọng số cạnh) chia khoảng THÍCH ỨNG theo dữ liệu thực tế.
 *   HIST_MAX_BARS   : số cột tối đa sau Bước 1 (chia đều);
 *   HIST_MAX_SPLIT  : số cột tối đa sau Bước 2 (mổ xẻ các cột quá cao);
 *   HIST_SPARSE_PCT : một khoảng là "thưa" nếu chứa < HIST_SPARSE_PCT % tổng số phần tử;
 *   HIST_TAIL_PCT   : cột gộp ở mỗi đầu ("< X", "> X") chứa tối đa HIST_TAIL_PCT % tổng số;
 *   HIST_SPLIT_AVG  : cột cao hơn HIST_SPLIT_AVG / 10 lần chiều cao TRUNG BÌNH các cột (= tổng số / số cột)
 *                     thì được mổ xẻ thành các khoảng hẹp hơn (25 = 2,5 lần);
 *   HIST_SPLIT_REL  : cột cao hơn HIST_SPLIT_REL / 10 lần MỌI cột kề nó cũng được mổ xẻ (15 = gấp rưỡi:
 *                     cột "nhô" hẳn lên so với hai bên, ví dụ cột đầu của phân bố trọng số khi có rất
 *                     nhiều cạnh ngắn; phân bố trơn như hình chuông hay dốc đều thì không bị chia vụn);
 *   HIST_FINE_MAX   : số ô "mịn" tối đa khi đếm trọng số (xem graph_print_stats_json). */
#define HIST_MAX_BARS   16
#define HIST_MAX_SPLIT  20
#define HIST_SPARSE_PCT 2
#define HIST_TAIL_PCT   5
#define HIST_SPLIT_AVG  25
#define HIST_SPLIT_REL  15
#define HIST_FINE_MAX   65536

/* Số "tròn" kế tiếp trong dãy 1, 2, 5, 10, 20, 50, 100, ...
 * TẠI SAO dùng số tròn: nhãn như "3800-3819" dễ đọc hơn "3797-3816". */
static int64_t next_nice(int64_t w) {
    int64_t p = 1;
    while (p * 10 <= w) p *= 10;                        /* p = lũy thừa 10 lớn nhất <= w */
    if (w < 2 * p) return 2 * p;
    if (w < 5 * p) return 5 * p;
    return 10 * p;
}

/* Số "tròn" lớn nhất nhỏ hơn w và CHIA HẾT w (w là số tròn): 10 -> 5, 5 -> 1, 2 -> 1, 50 -> 10, 20 -> 10.
 * TẠI SAO phải chia hết: để chia một khoảng thành các mảnh bằng nhau, không có mảnh lẻ. */
static int64_t split_width(int64_t w) {
    int64_t p = 1;
    while (p * 10 <= w) p *= 10;                        /* w = d * p với d thuộc {1, 2, 5} */
    return (w == p) ? p / 2 : p;                        /* 10^k -> 5 * 10^(k-1); 2p, 5p -> p */
}

/* In một nhãn khoảng giá trị [lo, hi]: "lo" nếu chỉ một giá trị, ngược lại "lo-hi". */
static void print_range_label(const char *sep, int64_t lo, int64_t hi) {
    if (lo == hi) printf("%s\"%lld\"", sep, (long long)lo);
    else          printf("%s\"%lld-%lld\"", sep, (long long)lo, (long long)hi);
}

/* Số đếm của khoảng thứ j khi chia đều độ rộng w bắt đầu từ ô mịn s0: tổng các ô mịn
 * [s0 + j*w, s0 + (j+1)*w) giao với [k0, kend), tính bằng tổng tiền tố P trong O(1). */
static int64_t bin_count(const int64_t *P, int64_t k0, int64_t kend, int64_t s0, int64_t w, int64_t j) {
    int64_t a = s0 + j * w, b = s0 + (j + 1) * w;
    if (a < k0) a = k0;
    if (b > kend) b = kend;
    return P[b - k0] - P[a - k0];
}

/* In biểu đồ phân bố dạng JSON (không có dấu phẩy ở cuối): "<key>":[số đếm...],"<key>_labels":[nhãn...]
 * Đầu vào là mảng đếm "mịn" f[0..K-1]: f[i] = số phần tử thuộc ô mịn k = k0 + i, ô mịn k ứng với các
 * giá trị [k*u, (k+1)*u - 1] (u = 1 với bậc: đếm chính xác từng giá trị; u = 1, 10, 100, ... với trọng
 * số có dải rộng). vmin, vmax: giá trị nhỏ nhất, lớn nhất thực tế (để kẹp nhãn).
 *
 * Mục tiêu: không có đuôi dài gồm nhiều cột gần như rỗng, và phần dữ liệu tập trung được "mổ xẻ" thành
 * nhiều cột hẹp thay vì dồn vào một vài cột rất cao.
 *   Bước 1 (chia đều, gộp đuôi): thử độ rộng w = 1, 2, 5, 10, 20, ... ô mịn, các khoảng bắt đầu ở bội
 *           số của w. Ở mỗi đầu, dãy khoảng THƯA liên tiếp được gộp thành một cột "< X" / "> X" nhưng
 *           tổng cột gộp không quá HIST_TAIL_PCT %. Chọn w NHỎ NHẤT có số cột <= HIST_MAX_BARS.
 *   Bước 2 (mổ xẻ): lặp lại hai việc cho tới khi không còn cột "trội":
 *           2a. gộp các cột thưa nằm liền nhau (tổng vẫn thưa) thành một cột;
 *           2b. trong các cột "trội" (cao hơn 2,5 lần chiều cao trung bình các cột, hoặc cao hơn 1,5 lần
 *               mọi cột kề nó) còn
 *               chia được (cột thường, không thưa, rộng hơn 1 ô mịn), lấy cột cao nhất và chia thành các
 *               mảnh bằng nhau có độ rộng "tròn" nhỏ hơn (xem split_width), miễn tổng số cột không vượt
 *               HIST_MAX_SPLIT.
 *           Vì vậy các cột có thể có độ rộng khác nhau: hẹp ở vùng dày đặc, rộng hơn ở vùng thưa; nhãn
 *           mỗi cột ghi rõ khoảng của nó.
 *   Bước 3: in số đếm và nhãn; nhãn kẹp vào [vmin, vmax] để không ghi giá trị không tồn tại.
 * Ví dụ (bậc): đường bộ CAL -> 1, 2, 3, 4, "> 4"; openflights (bậc 1..248, đuôi dài) -> Bước 1 cho
 * w = 5 với cột "1-4" chiếm ~60 %, Bước 2 mổ xẻ thành 1, 2, 3, 4; geo d=64 -> các khoảng rộng 2. */
static void print_hist(const char *key, const int64_t *f, int64_t k0, int64_t K, int64_t u,
                       int64_t vmin, int64_t vmax) {
    /* Tổng tiền tố P[i] = f[0] + ... + f[i-1]: số đếm của ô mịn [a, b) là P[b - k0] - P[a - k0]. */
    int64_t *P = core_alloc((size_t)(K + 1) * sizeof(int64_t), "stats.hist");
    P[0] = 0;
    for (int64_t i = 0; i < K; i++) P[i + 1] = P[i] + f[i];
    int64_t N = P[K];
    int64_t kend = k0 + K;                              /* ô mịn ngay sau ô cuối */

    /* Danh sách cột: ô mịn [lo[i], hi[i]), độ rộng danh nghĩa wn[i], loại kind[i]
     * (0 = cột thường, 1 = cột gộp đầu "< X", 2 = cột gộp cuối "> X"). */
    int64_t lo[HIST_MAX_SPLIT + 4], hi[HIST_MAX_SPLIT + 4], wn[HIST_MAX_SPLIT + 4];
    int kind[HIST_MAX_SPLIT + 4];
    int nbar = 0;

    /* Bước 1: chọn w; hl, tl = số khoảng gộp ở đầu, ở cuối. */
    int64_t w = 1, s0 = 0, nb = 1, hl = 0, tl = 0;
    for (;; w = next_nice(w)) {
        s0 = (k0 / w) * w;                              /* khoảng đầu bắt đầu ở bội số của w */
        nb = (kend - 1) / w - k0 / w + 1;               /* số khoảng phủ [k0, kend) */
        int64_t hs = 0, ts = 0;                         /* tổng số đếm đã gộp ở đầu, ở cuối */
        hl = tl = 0;
        for (; hl < nb; hl++) {                         /* gộp đầu: khoảng thưa và tổng chưa vượt ngưỡng */
            int64_t c = bin_count(P, k0, kend, s0, w, hl);
            if (c * 100 >= HIST_SPARSE_PCT * N || (hs + c) * 100 > HIST_TAIL_PCT * N) break;
            hs += c;
        }
        for (; tl < nb - hl; tl++) {                    /* gộp cuối: tương tự, đi từ khoảng cuối về */
            int64_t c = bin_count(P, k0, kend, s0, w, nb - 1 - tl);
            if (c * 100 >= HIST_SPARSE_PCT * N || (ts + c) * 100 > HIST_TAIL_PCT * N) break;
            ts += c;
        }
        if (hl == 1) hl = 0;                            /* chỉ một khoảng thì không cần gộp */
        if (tl == 1) tl = 0;
        int64_t bars = nb - hl - tl + (hl > 0) + (tl > 0);
        if (bars <= HIST_MAX_BARS) break;               /* w đủ lớn thì nb <= 2 nên luôn dừng */
    }
    if (hl > 0) { lo[nbar] = k0; hi[nbar] = s0 + hl * w; wn[nbar] = w; kind[nbar++] = 1; }
    for (int64_t j = hl; j < nb - tl; j++) {
        int64_t a = s0 + j * w, b = s0 + (j + 1) * w;
        lo[nbar] = a > k0 ? a : k0;
        hi[nbar] = b < kend ? b : kend;
        wn[nbar] = w;
        kind[nbar++] = 0;
    }
    if (tl > 0) { lo[nbar] = s0 + (nb - tl) * w; hi[nbar] = kend; wn[nbar] = w; kind[nbar++] = 2; }

    /* Bước 2: lặp lại "gộp các cột thưa liền nhau" (2a) rồi "mổ xẻ cột trội" (2b).
     * TẠI SAO gộp ngay trong vòng lặp: mổ xẻ một cột rộng có thể sinh vài mảnh gần rỗng (ví dụ vùng
     * trống giữa hai đỉnh của phân bố); gộp chúng lại ngay để trả chỗ (số cột <= HIST_MAX_SPLIT) cho
     * các lần mổ xẻ sau. Chỉ mổ xẻ cột KHÔNG thưa nên mảnh của nó không thể gộp lại thành chính nó,
     * vòng lặp luôn dừng (thêm giới hạn 1000 vòng cho chắc chắn). */
    for (int iter = 0; iter < 1000; iter++) {
        /* 2a: gộp các cột thường THƯA nằm liền nhau thành một cột, miễn cột gộp vẫn thưa
         * (< HIST_SPARSE_PCT %), để bớt các cột gần như rỗng. */
        for (int i = 0; i + 1 < nbar; ) {
            int64_t c = P[hi[i + 1] - k0] - P[lo[i] - k0];  /* tổng hai cột i, i+1 */
            if (kind[i] == 0 && kind[i + 1] == 0 && c * 100 < HIST_SPARSE_PCT * N) {
                hi[i] = hi[i + 1];
                for (int j = i + 1; j + 1 < nbar; j++) {    /* xóa cột i+1 */
                    lo[j] = lo[j + 1]; hi[j] = hi[j + 1]; wn[j] = wn[j + 1]; kind[j] = kind[j + 1];
                }
                nbar--;
            } else {
                i++;
            }
        }

        /* 2b: trong các cột còn chia được (cột thường, rộng hơn 1 ô mịn, không thưa) và "trội" (chứa
         * cao hơn HIST_SPLIT_AVG / 10 lần trung bình N / nbar, hoặc cao hơn HIST_SPLIT_REL / 10 lần mọi
         * cột kề), chọn cột cao nhất. */
        int best = -1;
        int64_t cbest = 0;
        for (int i = 0; i < nbar; i++) {
            int64_t c = P[hi[i] - k0] - P[lo[i] - k0];
            if (kind[i] != 0 || hi[i] - lo[i] <= 1 || c * 100 < HIST_SPARSE_PCT * N) continue;
            int64_t nbmax = 0;                          /* cột kề cao hơn trong hai cột kề */
            if (i > 0)        { int64_t l = P[hi[i - 1] - k0] - P[lo[i - 1] - k0]; if (l > nbmax) nbmax = l; }
            if (i + 1 < nbar) { int64_t r = P[hi[i + 1] - k0] - P[lo[i + 1] - k0]; if (r > nbmax) nbmax = r; }
            int dominant = c * nbar * 10 > HIST_SPLIT_AVG * N || c * 10 > HIST_SPLIT_REL * nbmax;
            int64_t sw = split_width(wn[i]);
            int fits = nbar - 1 + (int)((hi[i] - 1) / sw - lo[i] / sw + 1) <= HIST_MAX_SPLIT;  /* còn chỗ cho các mảnh */
            if (dominant && fits && (best < 0 || c > cbest)) { best = i; cbest = c; }
        }
        if (best < 0) break;

        /* Chia cột best thành các mảnh bằng nhau độ rộng sub (bắt đầu ở bội số của sub). */
        int64_t sub = split_width(wn[best]);
        int64_t a = lo[best], b = hi[best];
        int pieces = (int)((b - 1) / sub - a / sub + 1);  /* số khoảng độ rộng sub phủ [a, b) (đã kiểm tra vừa chỗ) */
        for (int i = nbar - 1; i > best; i--) {         /* dời các cột sau sang phải (pieces - 1) chỗ */
            lo[i + pieces - 1] = lo[i]; hi[i + pieces - 1] = hi[i];
            wn[i + pieces - 1] = wn[i]; kind[i + pieces - 1] = kind[i];
        }
        for (int p = 0; p < pieces; p++) {
            int64_t x = (a / sub + p) * sub, y = x + sub;
            lo[best + p] = x > a ? x : a;
            hi[best + p] = y < b ? y : b;
            wn[best + p] = sub;
            kind[best + p] = 0;
        }
        nbar += pieces - 1;
    }

    /* Bước 3: in. Ô mịn k ứng với giá trị đầu k*u; ô [a, b) ứng với các giá trị [a*u, b*u - 1]. */
    printf("\"%s\":[", key);
    for (int i = 0; i < nbar; i++) printf("%s%lld", i ? "," : "", (long long)(P[hi[i] - k0] - P[lo[i] - k0]));
    printf("],\"%s_labels\":[", key);
    for (int i = 0; i < nbar; i++) {
        const char *sep = i ? "," : "";
        int64_t vlo = lo[i] * u, vhi = hi[i] * u - 1;
        if (vlo < vmin) vlo = vmin;
        if (vhi > vmax) vhi = vmax;
        if (kind[i] == 1)      printf("%s\"<%lld\"", sep, (long long)(vhi + 1));
        else if (kind[i] == 2) printf("%s\">%lld\"", sep, (long long)(vlo - 1));
        else                   print_range_label(sep, vlo, vhi);
    }
    printf("]");
    free(P);
}

void graph_print_stats_json(const graph_t *g, double load_ms, int64_t dup_removed) {
    int32_t n = g->n;
    int64_t m = g->m;

    /* Bước 1: thống kê bậc (min, max, trung vị; mảng đếm cnt[d] = số đỉnh có bậc d giữ lại
     * tới Bước 4 để in biểu đồ phân bố bậc). */
    int64_t deg_min = INT64_MAX, deg_max = 0;
    for (int32_t u = 0; u < n; u++) {
        int64_t d = g->offset[u + 1] - g->offset[u];
        if (d < deg_min) deg_min = d;
        if (d > deg_max) deg_max = d;
    }
    if (n == 0) deg_min = 0;
    int64_t *cnt = core_calloc((size_t)deg_max + 1, sizeof(int64_t), "stats.degcount");
    for (int32_t u = 0; u < n; u++) cnt[g->offset[u + 1] - g->offset[u]]++;
    int64_t acc = 0, deg_median = 0;                    /* trung vị: bậc mà tại đó tích lũy vượt n/2 */
    for (int64_t d = 0; d <= deg_max; d++) {
        acc += cnt[d];
        if (acc * 2 >= n) { deg_median = d; break; }
    }

    /* Bước 2: thống kê trọng số (chỉ tính cạnh một lần: cung u -> v với v > u). */
    dist_t w_min = DIST_INF, w_max = 0;
    double w_sum = 0.0;
    for (int32_t u = 0; u < n; u++)
        for (int64_t a = g->offset[u]; a < g->offset[u + 1]; a++)
            if (g->adj[a] > u) {
                dist_t w = g->w[a];
                if (w < w_min) w_min = w;
                if (w > w_max) w_max = w;
                w_sum += (double)w;
            }
    if (w_min == DIST_INF) w_min = 0;
    /* Mảng đếm "mịn" cho biểu đồ trọng số: ô k chứa các trọng số [k*wu, (k+1)*wu - 1].
     * wu = 1, 10, 100, ... nhỏ nhất sao cho số ô <= HIST_FINE_MAX (đủ mịn, tốn <= 512 KB). */
    int64_t wu = 1;
    while (w_max / wu - w_min / wu + 1 > HIST_FINE_MAX) wu *= 10;
    int64_t wk0 = w_min / wu, wK = w_max / wu - wk0 + 1;
    int64_t *wcnt = core_calloc((size_t)wK, sizeof(int64_t), "stats.wcount");
    for (int32_t u = 0; u < n; u++)
        for (int64_t a = g->offset[u]; a < g->offset[u + 1]; a++)
            if (g->adj[a] > u) wcnt[g->w[a] / wu - wk0]++;

    /* Bước 3: thành phần liên thông. */
    int32_t *comp = core_alloc((size_t)(n > 0 ? n : 1) * sizeof(int32_t), "stats.comp");
    int32_t largest_id = -1, largest_size = 0;
    int32_t comps = graph_components(g, comp, &largest_id, &largest_size);
    free(comp);

    /* Bước 4: in JSON một dòng. */
    double nn = (double)n;
    double density = n > 1 ? 2.0 * (double)m / (nn * (nn - 1.0)) : 0.0;
    printf("GRAPH {\"n\":%d,\"m\":%lld,\"avg_deg\":%.4f,\"density\":%.6g,"
           "\"deg_min\":%lld,\"deg_max\":%lld,\"deg_median\":%lld,"
           "\"w_min\":%lld,\"w_max\":%lld,\"w_mean\":%.3f,"
           "\"components\":%d,\"largest_comp\":%d,\"dup_removed\":%lld,"
           "\"graph_mb\":%.2f,\"load_ms\":%.1f,\"proc_peak_mb\":%.1f,",
           n, (long long)m, n > 0 ? 2.0 * (double)m / nn : 0.0, density,
           (long long)deg_min, (long long)deg_max, (long long)deg_median,
           (long long)w_min, (long long)w_max, m > 0 ? w_sum / (double)m : 0.0,
           comps, largest_size, (long long)dup_removed,
           (double)graph_bytes(g) / (1024.0 * 1024.0), load_ms, peak_rss_mb());

    print_hist("deg_hist", cnt + deg_min, deg_min, deg_max - deg_min + 1, 1, deg_min, deg_max);
    printf(",");
    print_hist("w_hist", wcnt, wk0, wK, wu, w_min, w_max);
    printf("}\n");
    free(cnt);
    free(wcnt);
    fflush(stdout);
}
