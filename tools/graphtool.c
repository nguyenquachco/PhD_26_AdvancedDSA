/* ======================================================================================
 * tools/graphtool.c — Chương trình công cụ đồ thị (bin/graphtool.exe).
 *
 *   graphtool gen --type geo|adv|band|small --n N [--m M] [--k K] [--seed S] [--wmax W] --out F
 *                       sinh đồ thị ra file F theo định dạng chuẩn
 *   graphtool stats --input F
 *                       đọc file đồ thị, in dòng "GRAPH {...}" chứa các đặc tính
 *   graphtool selftest  kiểm thử bộ sinh đồ thị và hàm khử cạnh trùng
 *
 * Đầu ra theo giao thức với GUI (LOG / GRAPH / DONE / ERROR, xem tools/graphlib/util.h).
 * Các bộ sinh đồ thị nằm ở tools/graphlib/graph_gen.c; chương trình này chỉ đọc tham số và gọi chúng.
 * ====================================================================================== */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../core/algorithms/dijkstra.h"
#include "graphlib/graph_clean.h"
#include "graphlib/graph_gen.h"
#include "graphlib/graph_io.h"
#include "graphlib/graph_stats.h"
#include "graphlib/util.h"

/* --------------------------------------------------------------------------------------
 * Lệnh stats
 * -------------------------------------------------------------------------------------- */
static int cmd_stats(int argc, char **argv) {
    /* Bước 1: đọc tham số. */
    const char *path = arg_str(argc, argv, "--input", NULL);
    if (!path) {
        emit("ERROR", "thieu tham so --input");
        return 1;
    }
    /* Bước 2: đọc đồ thị (không cần tọa độ để thống kê) và đo thời gian đọc. */
    emit("LOG", "Dang doc do thi %s ...", path);
    double t0 = now_ms();
    graph_t *g = graph_load(path, 0);
    if (!g) return 1;
    double load_ms = now_ms() - t0;
    emit("LOG", "Da doc xong: n=%d, m=%lld (%.1f ms)", g->n, (long long)g->m, load_ms);
    /* Bước 3: in đặc tính rồi giải phóng. */
    graph_print_stats_json(g, load_ms, 0);
    emit("DONE", "stats");
    graph_free(g);
    return 0;
}

/* --------------------------------------------------------------------------------------
 * Lệnh gen — dùng cho đồ thị nhỏ/vừa (demo, báo cáo); thực nghiệm lớn sinh đồ thị ngay trong
 * benchmark để khỏi ghi file hàng GB.
 * -------------------------------------------------------------------------------------- */
static int cmd_gen(int argc, char **argv) {
    /* Bước 1: đọc tham số (giá trị mặc định ghi ở tham số cuối của arg_int). */
    const char *type = arg_str(argc, argv, "--type", NULL);
    const char *out = arg_str(argc, argv, "--out", NULL);
    long long n = arg_int(argc, argv, "--n", 0);
    long long m = arg_int(argc, argv, "--m", -1);          /* -1 = chưa cho: dùng 2n */
    long long k = arg_int(argc, argv, "--k", 10);
    long long seed = arg_int(argc, argv, "--seed", 1);
    long long wmax = arg_int(argc, argv, "--wmax", 20);
    if (!type || !out || n < 2 || n > INT32_MAX) {
        emit("ERROR", "can --type geo|adv|band|small, --n N (>=2) va --out FILE");
        return 1;
    }
    /* Bước 2: gọi bộ sinh tương ứng. Với geo: tỉ lệ cạnh xa 0.01 (như thực nghiệm), verbose = 1. */
    graph_t *g = NULL;
    if (strcmp(type, "geo") == 0)        g = gen_geo((int32_t)n, m < 0 ? 2 * n : m, (uint64_t)seed, 0.01, 1);
    else if (strcmp(type, "adv") == 0)   g = gen_adv((int32_t)n);
    else if (strcmp(type, "band") == 0)  g = gen_band((int32_t)n, (int32_t)k);
    else if (strcmp(type, "small") == 0) g = gen_small((int32_t)n, m < 0 ? 2 * n : m, (uint64_t)seed, (int)wmax);
    else {
        emit("ERROR", "--type khong hop le: %s", type);
        return 1;
    }
    if (!g) return 1;
    /* Bước 3: ghi file (tên đỉnh mặc định "1".."n"), in đặc tính. */
    emit("LOG", "Dang ghi file %s ...", out);
    if (graph_save(g, out, NULL) != 0) return 1;
    graph_print_stats_json(g, 0.0, 0);
    emit("DONE", "gen: n=%d m=%lld -> %s", g->n, (long long)g->m, out);
    graph_free(g);
    return 0;
}

/* --------------------------------------------------------------------------------------
 * Lệnh selftest — kiểm thử bộ sinh đồ thị và graph_dedup
 * -------------------------------------------------------------------------------------- */

/* Dấu vân tay (băm FNV-1a) của cả đồ thị (offset, adj, w) để kiểm tra tính tất định. */
static uint64_t graph_fingerprint(const graph_t *g) {
    uint64_t h = 1469598103934665603ULL;
    for (int32_t u = 0; u <= g->n; u++) h = (h ^ (uint64_t)g->offset[u]) * 1099511628211ULL;
    for (int64_t a = 0; a < g->offset[g->n]; a++) {
        h = (h ^ (uint64_t)g->adj[a]) * 1099511628211ULL;
        h = (h ^ (uint64_t)g->w[a]) * 1099511628211ULL;
    }
    return h;
}

/* Mỗi cung u->v (trọng số w) phải có cung ngược v->u cùng trọng số. */
static int graph_is_symmetric(const graph_t *g) {
    for (int32_t u = 0; u < g->n; u++)
        for (int64_t a = g->offset[u]; a < g->offset[u + 1]; a++) {
            int32_t v = g->adj[a];
            int found = 0;
            for (int64_t b = g->offset[v]; b < g->offset[v + 1]; b++)
                if (g->adj[b] == u && g->w[b] == g->w[a]) { found = 1; break; }
            if (!found) return 0;
        }
    return 1;
}

/* Đồ thị đối kháng: từ đỉnh 0, dist[k] = k, mỗi đỉnh được chèn đúng 1 lần và số decrease-key
 * = m - (n-1) với CẢ BA heap (mọi cạnh trừ n-1 cạnh dùng để chèn đều gây decrease-key). */
static int adversarial_check(const graph_t *g) {
    int32_t n = g->n;
    int64_t want_dec = g->m - (n - 1);
    sssp_result_t r;
    sssp_alloc(&r, n);
    op_stats_t st;
    int fail = 0;
    for (int k = 0; k < 3; k++) {
        if (k == 0) dijkstra_bh(g, 0, &r, &st);
        else if (k == 1) dijkstra_fh(g, 0, &r, &st);
        else dijkstra_fhp(g, 0, &r, &st);
        for (int32_t v = 0; v < n; v++)
            if (r.dist[v] != v) fail = 1;
        if (st.n_insert != (uint64_t)n || (int64_t)st.n_decrease != want_dec) {
            emit("LOG", "  heap %d: n_insert=%llu n_decrease=%llu (mong doi %d va %lld)", k,
                 (unsigned long long)st.n_insert, (unsigned long long)st.n_decrease, n, (long long)want_dec);
            fail = 1;
        }
    }
    sssp_free(&r);
    return fail;
}

static int gen_adv_test(void) {
    graph_t *g = gen_adv(50);
    int fail = (g->m != 1225) || !graph_is_symmetric(g);
    fail |= adversarial_check(g);
    graph_free(g);
    return fail;
}

static int gen_band_test(void) {
    graph_t *g = gen_band(2000, 50);
    int fail = (g->m != 98725) || !graph_is_symmetric(g);
    fail |= adversarial_check(g);
    graph_free(g);
    return fail;
}

static int gen_geo_test(void) {
    int fail = 0;
    graph_t *a = gen_geo(20000, 80000, 5, 0.01, 0);
    graph_t *b = gen_geo(20000, 80000, 5, 0.01, 0);          /* cùng seed */
    graph_t *c = gen_geo(20000, 80000, 6, 0.01, 0);          /* khác seed */
    int32_t *comp = core_alloc(20000 * sizeof(int32_t), "test: comp");
    int32_t id, size;
    if (graph_components(a, comp, &id, &size) != 1) fail = 1;              /* phải liên thông */
    if (a->m < 79200 || a->m > 80800) {                                    /* m sát M (sai lệch <= 1%) */
        emit("LOG", "  geo: m = %lld, yeu cau 80000", (long long)a->m);
        fail = 1;
    }
    if (graph_fingerprint(a) != graph_fingerprint(b)) fail = 1;            /* tất định */
    if (graph_fingerprint(a) == graph_fingerprint(c)) fail = 1;            /* seed khác -> đồ thị khác */
    free(comp);
    graph_free(a); graph_free(b); graph_free(c);
    graph_t *s = gen_geo(2000, 8000, 7, 0.01, 0);                          /* đối xứng (đồ thị nhỏ) */
    if (!graph_is_symmetric(s)) fail = 1;
    graph_free(s);
    return fail;
}

static int gen_small_test(void) {
    int fail = 0;
    graph_t *g = gen_small(10, 20, 3, 20);
    int32_t comp[10], id, size;
    if (g->m != 20 || graph_components(g, comp, &id, &size) != 1 || !graph_is_symmetric(g)) fail = 1;
    for (int64_t a = 0; a < g->offset[g->n]; a++)
        if (g->w[a] < 1 || g->w[a] > 20) fail = 1;
    graph_free(g);
    return fail;
}

/* 300 đồ thị ngẫu nhiên nhỏ có khuyên và cạnh trùng: sau graph_dedup không còn khuyên/cạnh trùng,
 * số cạnh khớp, và khoảng cách Dijkstra KHÔNG ĐỔI so với trước khi khử. */
static int dedup_test(void) {
    uint64_t rng = 20261206;
    int fail = 0;
    for (int t = 0; t < 300 && !fail; t++) {
        int32_t n = 2 + (int32_t)rng_below(&rng, 299);                 /* 2..300 đỉnh */
        int64_t m = (int64_t)rng_below(&rng, (uint64_t)(4 * n + 1));   /* 0..4n cạnh */
        edge_t *e = core_alloc((size_t)(m > 0 ? m : 1) * sizeof(edge_t), "test: canh");
        for (int64_t i = 0; i < m; i++) {
            e[i].u = (int32_t)rng_below(&rng, (uint64_t)n);
            e[i].v = (int32_t)rng_below(&rng, (uint64_t)n);            /* u == v (khuyên) có thể xảy ra */
            e[i].w = (dist_t)rng_below(&rng, 101);
        }
        graph_t *g = graph_from_edges(n, e, m);
        free(e);
        int32_t src = (int32_t)rng_below(&rng, (uint64_t)n);
        sssp_result_t r;
        op_stats_t st;
        sssp_alloc(&r, n);
        dijkstra_bh(g, src, &r, &st);
        dist_t *before = core_alloc((size_t)n * sizeof(dist_t), "test: dist truoc");
        for (int32_t v = 0; v < n; v++) before[v] = r.dist[v];

        int64_t m_before = g->m;
        int64_t removed = graph_dedup(g);
        if (g->m != m_before - removed || g->offset[n] != 2 * g->m) fail = 1;
        int32_t *seen = core_alloc((size_t)n * sizeof(int32_t), "test: seen");
        for (int32_t v = 0; v < n; v++) seen[v] = -1;
        for (int32_t u = 0; u < n && !fail; u++)
            for (int64_t a = g->offset[u]; a < g->offset[u + 1]; a++) {
                if (g->adj[a] == u) fail = 1;                  /* còn khuyên */
                if (seen[g->adj[a]] == u) fail = 1;            /* còn cạnh trùng */
                seen[g->adj[a]] = u;
            }
        free(seen);
        dijkstra_bh(g, src, &r, &st);
        for (int32_t v = 0; v < n; v++)
            if (r.dist[v] != before[v]) fail = 1;
        free(before);
        sssp_free(&r);
        graph_free(g);
    }
    return fail;
}

/* Ghi nhận kết quả một mục kiểm thử. */
static int report(const char *name, int fail) {
    emit("LOG", "[%s] %s", fail ? "FAIL" : "PASS", name);
    return fail;
}

static int cmd_selftest(void) {
    int failed = 0;
    failed |= report("Do thi doi khang day du n=50: dist[k]=k, n_decrease = m-(n-1) = 1176 (3 heap)", gen_adv_test());
    failed |= report("Do thi doi khang dai n=2000, k=50: dist[k]=k, n_decrease = 96726 (3 heap)", gen_band_test());
    failed |= report("Do thi geo N=20000, M=80000: lien thong, m sat M, tat dinh theo seed, doi xung", gen_geo_test());
    failed |= report("Do thi nho ngau nhien n=10, m=20: lien thong, trong so 1..20", gen_small_test());
    failed |= report("graph_dedup: 300 do thi ngau nhien, het khuyen/canh trung, dist khong doi", dedup_test());
    if (failed) {
        emit("ERROR", "graphtool selftest: co muc that bai");
        return 1;
    }
    emit("DONE", "graphtool selftest ok");
    return 0;
}

/* --------------------------------------------------------------------------------------
 * main
 * -------------------------------------------------------------------------------------- */
static void print_help(void) {
    printf(
        "graphtool - cong cu do thi (sinh, thong ke, kiem thu)\n"
        "\n"
        "  graphtool gen --type geo|adv|band|small --n N [--m M] [--k K] [--seed S] [--wmax W] --out F\n"
        "  graphtool stats --input F\n"
        "  graphtool selftest\n"
        "\n"
        "Dinh duoc danh so tu 0 trong file.\n");
}

int main(int argc, char **argv) {
    if (argc < 2 || strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0) {
        print_help();
        return 0;
    }
    if (strcmp(argv[1], "gen") == 0)      return cmd_gen(argc, argv);
    if (strcmp(argv[1], "stats") == 0)    return cmd_stats(argc, argv);
    if (strcmp(argv[1], "selftest") == 0) return cmd_selftest();
    emit("ERROR", "lenh khong hop le: '%s' (dung --help de xem huong dan)", argv[1]);
    return 1;
}
