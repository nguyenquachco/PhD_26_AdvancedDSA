/* ======================================================================================
 * tools/graphlib/graph_gen.c — Cài đặt các bộ sinh đồ thị (xem mô tả trong graph_gen.h).
 * ====================================================================================== */
#include "graph_gen.h"
#include "graph_clean.h"
#include "util.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PI 3.14159265358979323846
#define SIDE 1000.0              /* cạnh hình vuông chứa các điểm của gen_geo */

/* Khoảng cách Euclid giữa hai điểm, đổi thành trọng số nguyên >= 1 (đơn vị: 0,01 đơn vị dài). */
static dist_t euclid_weight(const double *x, const double *y, int32_t a, int32_t b) {
    double dx = x[a] - x[b], dy = y[a] - y[b];
    dist_t w = (dist_t)llround(sqrt(dx * dx + dy * dy) * 100.0);
    return w < 1 ? 1 : w;
}

/* --------------------------------------------------------------------------------------
 * Union-Find (tập rời nhau) dùng để đảm bảo đồ thị liên thông.
 * find có "nén đường đi kiểu giảm một nửa": mỗi bước cho nút trỏ thẳng lên ông, nên cây rất thấp.
 * -------------------------------------------------------------------------------------- */
static int32_t uf_find(int32_t *parent, int32_t x) {
    while (parent[x] != x) {
        parent[x] = parent[parent[x]];
        x = parent[x];
    }
    return x;
}

/* Đặt tọa độ n đỉnh trên một vòng tròn (dùng cho gen_adv/gen_band/gen_small để vẽ được). */
static void place_on_circle(graph_t *g, double radius, uint64_t *rng, double jitter) {
    g->x = core_alloc((size_t)g->n * sizeof(double), "toa do x");
    g->y = core_alloc((size_t)g->n * sizeof(double), "toa do y");
    for (int32_t i = 0; i < g->n; i++) {
        double ang = 2.0 * PI * i / g->n;
        double r = radius * (1.0 + (jitter > 0 ? (rng_unit(rng) * 2.0 - 1.0) * jitter : 0.0));
        g->x[i] = r * cos(ang);
        g->y[i] = r * sin(ang);
    }
}

/* --------------------------------------------------------------------------------------
 * gen_geo
 * -------------------------------------------------------------------------------------- */
graph_t *gen_geo(int32_t N, int64_t M, uint64_t seed, double long_frac, int verbose) {
    if (N < 3) {
        emit("ERROR", "gen_geo: can N >= 3");
        return NULL;
    }
    double P = (double)N * (double)(N - 1) / 2.0;        /* số cặp đỉnh có thể có */
    if ((double)M > 0.5 * P) {
        emit("ERROR", "gen_geo: mat do qua cao (M > N(N-1)/4); dung gen_adv/gen_band cho do thi day dac");
        return NULL;
    }
    double t0 = now_ms();
    uint64_t rng = seed;

    /* Bước 1: đặt N điểm ngẫu nhiên đều trong hình vuông. */
    double *x = core_alloc((size_t)N * sizeof(double), "geo: x");
    double *y = core_alloc((size_t)N * sizeof(double), "geo: y");
    for (int32_t i = 0; i < N; i++) {
        x[i] = rng_unit(&rng) * SIDE;
        y[i] = rng_unit(&rng) * SIDE;
    }

    /* Bước 2: chia mặt phẳng thành lưới G x G ô (trung bình ~2 điểm/ô) và xếp các điểm vào ô
     * bằng sắp xếp đếm: cell_start[c]..cell_start[c+1] là đoạn các điểm của ô c trong cell_pts.
     * TẠI SAO lưới: tìm láng giềng gần chỉ cần xét 3x3 ô quanh một điểm thay vì cả N điểm,
     * nên cả bước này là O(N) thay vì O(N^2). */
    int32_t G = (int32_t)ceil(sqrt((double)N / 2.0));
    if (G < 1) G = 1;
    int32_t *cell_of = core_alloc((size_t)N * sizeof(int32_t), "geo: cell_of");
    int32_t *cell_start = core_calloc((size_t)G * G + 1, sizeof(int32_t), "geo: cell_start");
    for (int32_t i = 0; i < N; i++) {
        int32_t cx = (int32_t)(x[i] / SIDE * G), cy = (int32_t)(y[i] / SIDE * G);
        if (cx >= G) cx = G - 1;
        if (cy >= G) cy = G - 1;
        cell_of[i] = cy * G + cx;
        cell_start[cell_of[i] + 1]++;
    }
    for (int32_t c = 0; c < G * G; c++) cell_start[c + 1] += cell_start[c];
    int32_t *cell_pts = core_alloc((size_t)N * sizeof(int32_t), "geo: cell_pts");
    int32_t *fill = core_alloc((size_t)G * G * sizeof(int32_t), "geo: fill");
    memcpy(fill, cell_start, (size_t)G * G * sizeof(int32_t));
    for (int32_t i = 0; i < N; i++) cell_pts[fill[cell_of[i]]++] = i;
    free(fill);
    if (verbose) emit("LOG", "Sinh do thi geo (1/5): da dat %d diem, luoi %dx%d (%.1f s)", N, G, G, (now_ms() - t0) / 1000);

    /* Dự trù chỗ cho mảng cạnh: cạnh gần (<= 2N) + cạnh nối liên thông (< N) + cạnh xa + cạnh bù. */
    int64_t n_long = (int64_t)(long_frac * (double)N);
    int64_t cap_base = 3 * (int64_t)N + n_long;
    int64_t n_edges = 0;
    edge_t *edges = NULL;        /* cấp phát sau khi biết số cạnh bù k (ở Bước 5) */

    /* Bước 3: mỗi điểm tìm 2 láng giềng gần nhất trong 3x3 ô quanh nó (cạnh "đường phố").
     * nn[2i], nn[2i+1] là hai láng giềng (-1 nếu không tìm thấy; hiếm khi xảy ra). */
    int32_t *nn = core_alloc((size_t)N * 2 * sizeof(int32_t), "geo: nn");
    for (int32_t i = 0; i < N; i++) {
        int32_t cx = cell_of[i] % G, cy = cell_of[i] / G;
        double d1 = 1e300, d2 = 1e300;                   /* khoảng cách^2 gần nhất và gần nhì */
        int32_t b1 = -1, b2 = -1;
        for (int32_t oy = -1; oy <= 1; oy++)
            for (int32_t ox = -1; ox <= 1; ox++) {
                int32_t qx = cx + ox, qy = cy + oy;
                if (qx < 0 || qx >= G || qy < 0 || qy >= G) continue;
                int32_t c = qy * G + qx;
                for (int32_t t = cell_start[c]; t < cell_start[c + 1]; t++) {
                    int32_t j = cell_pts[t];
                    if (j == i) continue;
                    double dx = x[i] - x[j], dy = y[i] - y[j], d = dx * dx + dy * dy;
                    if (d < d1) { d2 = d1; b2 = b1; d1 = d; b1 = j; }
                    else if (d < d2) { d2 = d; b2 = j; }
                }
            }
        nn[2 * i] = b1;
        nn[2 * i + 1] = b2;
    }
    /* Danh sách cạnh gần: nếu i và j là láng giềng của nhau thì chỉ thêm một lần (từ đỉnh nhỏ hơn),
     * để số cạnh đếm được là số cạnh PHÂN BIỆT. */
    int64_t cap_edges = cap_base;                        /* sẽ nới thêm k ở Bước 5 */
    edges = core_alloc((size_t)(cap_edges) * sizeof(edge_t), "geo: canh (tam)");
    for (int32_t i = 0; i < N; i++)
        for (int t = 0; t < 2; t++) {
            int32_t j = nn[2 * i + t];
            if (j < 0) continue;
            if (j < i && (nn[2 * j] == i || nn[2 * j + 1] == i)) continue;   /* j đã thêm cạnh này */
            edges[n_edges].u = i;
            edges[n_edges].v = j;
            edges[n_edges].w = euclid_weight(x, y, i, j);
            n_edges++;
        }
    free(nn);
    int64_t n_local = n_edges;
    if (verbose) emit("LOG", "Sinh do thi geo (2/5): %lld canh gan (%.1f s)", (long long)n_local, (now_ms() - t0) / 1000);

    /* Bước 4: đảm bảo liên thông bằng Union-Find.
     * Duyệt các điểm theo thứ tự "rắn bò" qua các ô (hàng chẵn trái->phải, hàng lẻ phải->trái);
     * với hai điểm liên tiếp thuộc hai thành phần khác nhau thì nối chúng bằng một cạnh.
     * TẠI SAO rắn bò: hai điểm liên tiếp luôn ở cùng ô hoặc hai ô kề nhau nên cạnh nối ngắn,
     * giống thực tế (đường nối các khu dân cư gần nhau). TẠI SAO đủ liên thông: dãy rắn bò đi
     * qua MỌI điểm, và mỗi lần hai điểm kề nhau trong dãy chưa cùng thành phần ta đều nối. */
    int32_t *parent = core_alloc((size_t)N * sizeof(int32_t), "geo: union-find");
    for (int32_t i = 0; i < N; i++) parent[i] = i;
    for (int64_t e = 0; e < n_edges; e++) {
        int32_t ra = uf_find(parent, edges[e].u), rb = uf_find(parent, edges[e].v);
        if (ra != rb) parent[ra] = rb;
    }
    int32_t prev = -1;
    for (int32_t cy = 0; cy < G; cy++)
        for (int32_t k = 0; k < G; k++) {
            int32_t cx = (cy % 2 == 0) ? k : G - 1 - k;
            int32_t c = cy * G + cx;
            for (int32_t t = cell_start[c]; t < cell_start[c + 1]; t++) {
                int32_t p = cell_pts[t];
                if (prev >= 0) {
                    int32_t ra = uf_find(parent, prev), rb = uf_find(parent, p);
                    if (ra != rb) {
                        parent[ra] = rb;
                        edges[n_edges].u = prev;
                        edges[n_edges].v = p;
                        edges[n_edges].w = euclid_weight(x, y, prev, p);
                        n_edges++;
                    }
                }
                prev = p;
            }
        }
    free(parent);
    free(cell_of);
    free(cell_start);
    free(cell_pts);
    if (verbose) emit("LOG", "Sinh do thi geo (3/5): them %lld canh noi lien thong (%.1f s)", (long long)(n_edges - n_local), (now_ms() - t0) / 1000);

    /* Bước 5: thêm cạnh "xa" (như đường cao tốc/đường bay) giữa hai đỉnh ngẫu nhiên. */
    for (int64_t i = 0; i < n_long; i++) {
        int32_t u = (int32_t)rng_below(&rng, (uint64_t)N), v = (int32_t)rng_below(&rng, (uint64_t)N);
        if (u == v) { i--; continue; }
        edges[n_edges].u = u;
        edges[n_edges].v = v;
        edges[n_edges].w = euclid_weight(x, y, u, v);
        n_edges++;
    }

    /* Bước 6: bù thêm cạnh ngẫu nhiên cho đủ M.
     * Cần thêm r cạnh PHÂN BIỆT nhưng rút ngẫu nhiên thì có cặp bị trùng (sẽ bị loại ở bước dedup),
     * nên phải rút nhiều hơn r. Rút k cặp ngẫu nhiên từ P cặp thì kỳ vọng số cặp phân biệt là
     * P * (1 - e^(-k/P)); đặt bằng r ta được k = -P * ln(1 - r/P). */
    int64_t r = M - n_edges;
    int64_t k_fill = 0;
    if (r <= 0) {
        if (verbose) emit("LOG", "Canh bao: M qua nho, dung so canh toi thieu %lld thay cho M = %lld", (long long)n_edges, (long long)M);
    } else {
        k_fill = (int64_t)ceil(-P * log1p(-(double)r / P));
    }
    int64_t cap_total = n_edges + k_fill;
    if (cap_total > cap_edges) {
        edges = realloc(edges, (size_t)cap_total * sizeof(edge_t));
        if (!edges) { emit("ERROR", "Khong du bo nho cho %lld canh", (long long)cap_total); exit(2); }
    }
    for (int64_t i = 0; i < k_fill; i++) {
        int32_t u = (int32_t)rng_below(&rng, (uint64_t)N), v = (int32_t)rng_below(&rng, (uint64_t)N);
        if (u == v) { i--; continue; }
        edges[n_edges].u = u;
        edges[n_edges].v = v;
        edges[n_edges].w = euclid_weight(x, y, u, v);
        n_edges++;
    }
    if (verbose) emit("LOG", "Sinh do thi geo (4/5): da rut %lld canh (gom %lld canh bu), dang xay CSR (%.1f s)", (long long)n_edges, (long long)k_fill, (now_ms() - t0) / 1000);

    /* Bước 7: xây CSR rồi loại cạnh trùng. */
    graph_t *g = graph_from_edges(N, edges, n_edges);
    free(edges);
    int64_t removed = graph_dedup(g);
    g->x = x;                                            /* giao quyền sở hữu mảng tọa độ cho đồ thị */
    g->y = y;
    if (verbose) emit("LOG", "Sinh do thi geo (5/5): xong, m = %lld (yeu cau M = %lld, loai %lld canh trung) (%.1f s)", (long long)g->m, (long long)M, (long long)removed, (now_ms() - t0) / 1000);
    return g;
}

/* --------------------------------------------------------------------------------------
 * gen_adv / gen_band — đồ thị đối kháng
 *
 * Công thức trong đề (đỉnh đánh số i = 1..n, xét i < j):
 *   j = i + 1                 : d = 1
 *   j > i + 1, i lẻ           : d = 2(n+1-i)n^2 + (j-i)n
 *   j > i + 1, i chẵn         : d = 2(n+1-i)n^2 + (n+1-j)n
 * Vì sao đồ thị này ép MỌI cạnh gây decrease-key:
 *   1. Đường 1-2-...-n có trọng số 1 nên dist(j) = j-1; mọi cạnh khác nặng hơn rất nhiều
 *      => các đỉnh được chốt theo đúng thứ tự 1, 2, ..., n.
 *   2. Thành phần chính 2(n+1-i)n^2 GIẢM dần theo i, mỗi bước giảm 2n^2, lớn hơn mọi thành phần
 *      phụ (< n^2). Nên khi chốt đỉnh i, khoảng cách tạm qua i tới MỌI đỉnh j chưa chốt đều NHỎ
 *      HƠN giá trị cũ => mỗi cạnh (i, j) với j > i+1 gây đúng một decrease-key.
 *   3. Thành phần phụ (j-i)n / (n+1-j)n đảo ngược thứ tự các khóa giữa hai bước liên tiếp nên
 *      phần tử vừa giảm khóa phải đi lên nhiều tầng trong Binary Heap.
 * Tổng số decrease-key = m - (n - 1).
 * -------------------------------------------------------------------------------------- */

/* Trọng số cạnh (i, j) theo công thức; i < j, đều là số thứ tự 1-based; n là số đỉnh. */
static dist_t adv_weight(int64_t n, int64_t i, int64_t j) {
    if (j == i + 1) return 1;
    if (i % 2 == 1) return 2 * (n + 1 - i) * n * n + (j - i) * n;
    return 2 * (n + 1 - i) * n * n + (n + 1 - j) * n;
}

/* Xây đồ thị đối kháng với dải rộng k (k >= n-1 nghĩa là đồ thị đầy đủ). Xây CSR TRỰC TIẾP
 * (không qua mảng edge_t) vì bậc mỗi đỉnh biết trước: tiết kiệm bộ nhớ khi m ~ 10^8. */
static graph_t *gen_adv_band(int32_t n, int64_t k) {
    graph_t *g = core_calloc(1, sizeof(graph_t), "graph_t");
    g->n = n;
    g->offset = core_alloc(((size_t)n + 1) * sizeof(int64_t), "adv.offset");
    g->offset[0] = 0;
    for (int32_t u = 0; u < n; u++) {                    /* bậc của u = số đỉnh v != u với |u - v| <= k */
        int64_t lo = u - k < 0 ? 0 : u - k;
        int64_t hi = u + k > n - 1 ? n - 1 : u + k;
        g->offset[u + 1] = g->offset[u] + (hi - lo);     /* (hi - lo + 1) đỉnh trừ chính u */
    }
    int64_t arcs = g->offset[n];
    g->m = arcs / 2;
    g->adj = core_alloc((size_t)arcs * sizeof(int32_t), "adv.adj");
    g->w = core_alloc((size_t)arcs * sizeof(dist_t), "adv.w");
    for (int32_t u = 0; u < n; u++) {
        int64_t lo = u - k < 0 ? 0 : u - k;
        int64_t hi = u + k > n - 1 ? n - 1 : u + k;
        int64_t pos = g->offset[u];
        for (int64_t v = lo; v <= hi; v++) {
            if (v == u) continue;
            int64_t a = u < v ? u : v, b = u < v ? v : u;           /* a < b, 0-based */
            g->adj[pos] = (int32_t)v;
            g->w[pos] = adv_weight(n, a + 1, b + 1);                /* công thức dùng số thứ tự 1-based */
            pos++;
        }
    }
    return g;
}

graph_t *gen_adv(int32_t n) {
    if (n < 2) {
        emit("ERROR", "gen_adv: can n >= 2");
        return NULL;
    }
    graph_t *g = gen_adv_band(n, (int64_t)n);            /* dải rộng n: đầy đủ */
    if (n <= 1000) { uint64_t unused = 1; place_on_circle(g, 3.0, &unused, 0.0); }
    return g;
}

graph_t *gen_band(int32_t n, int32_t k) {
    if (n < 2 || k < 1) {
        emit("ERROR", "gen_band: can n >= 2 va k >= 1");
        return NULL;
    }
    graph_t *g = gen_adv_band(n, k);
    if (n <= 1000) { uint64_t unused = 1; place_on_circle(g, 3.0, &unused, 0.0); }
    return g;
}

/* --------------------------------------------------------------------------------------
 * gen_small — đồ thị nhỏ liên thông cho demo
 * -------------------------------------------------------------------------------------- */
graph_t *gen_small(int32_t n, int64_t m, uint64_t seed, int wmax) {
    if (n < 2 || n > 30 || wmax < 1) {
        emit("ERROR", "gen_small: can 2 <= n <= 30 va wmax >= 1");
        return NULL;
    }
    int64_t max_m = (int64_t)n * (n - 1) / 2;
    if (m < n - 1) m = n - 1;                            /* cần ít nhất n-1 cạnh để liên thông */
    if (m > max_m) m = max_m;
    uint64_t rng = seed;
    edge_t *edges = core_alloc((size_t)m * sizeof(edge_t), "small: canh");
    char *used = core_calloc((size_t)n * n, 1, "small: used");
    int64_t cnt = 0;

    /* Bước 1: cây khung ngẫu nhiên (đỉnh i nối với một đỉnh ngẫu nhiên trong 0..i-1) => liên thông. */
    for (int32_t i = 1; i < n; i++) {
        int32_t j = (int32_t)rng_below(&rng, (uint64_t)i);
        edges[cnt].u = j; edges[cnt].v = i;
        edges[cnt].w = 1 + (dist_t)rng_below(&rng, (uint64_t)wmax);
        used[j * n + i] = used[i * n + j] = 1;
        cnt++;
    }
    /* Bước 2: thêm cạnh ngẫu nhiên không trùng cho đủ m. */
    while (cnt < m) {
        int32_t u = (int32_t)rng_below(&rng, (uint64_t)n), v = (int32_t)rng_below(&rng, (uint64_t)n);
        if (u == v || used[u * n + v]) continue;
        edges[cnt].u = u < v ? u : v; edges[cnt].v = u < v ? v : u;
        edges[cnt].w = 1 + (dist_t)rng_below(&rng, (uint64_t)wmax);
        used[u * n + v] = used[v * n + u] = 1;
        cnt++;
    }
    graph_t *g = graph_from_edges(n, edges, m);
    place_on_circle(g, 3.0, &rng, 0.12);
    free(edges);
    free(used);
    return g;
}
