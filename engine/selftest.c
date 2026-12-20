/* ======================================================================================
 * selftest.c — Kiểm thử tự động cho các cấu trúc dữ liệu và thuật toán.
 *
 * Nguyên tắc: so sánh cài đặt thật với một "mô hình đối chiếu" thật đơn giản (khó sai).
 * Với heap, mô hình là: mảng key_of[v] + cờ in_heap[v] + mảng đếm cnt[k] = số đỉnh đang có
 * khóa k. Khi đó khóa nhỏ nhất = chỉ số k nhỏ nhất có cnt[k] > 0 — tìm bằng cách quét từ
 * một "mốc dưới" lo (cập nhật khi có khóa nhỏ hơn mốc), nên mỗi lần extract rất rẻ và kiểm
 * thử chạy nhanh được cả với n = 100 000.
 *
 * Để dùng CHUNG một bộ kiểm thử cho 3 loại heap, ta gói chúng trong struct AnyHeap và các
 * hàm any_*() chọn đúng cài đặt bằng switch (chỉ dùng trong kiểm thử; các hàm Dijkstra thật
 * gọi thẳng từng heap, không qua lớp trung gian này).
 * ====================================================================================== */
#include "selftest.h"
#include "binary_heap.h"
#include "fib_heap.h"
#include "fib_heap_pool.h"
#include "anyheap.h"
#include "graph.h"
#include "dijkstra.h"
#include "graph_gen.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define KEY_RANGE 20000   /* khóa ngẫu nhiên nằm trong [0, KEY_RANGE): đủ nhỏ để có nhiều khóa trùng nhau */
#define CHECK_EVERY 1000  /* cứ 1000 thao tác kiểm tra toàn bộ cấu trúc một lần */

/* --------------------------------------------------------------------------------------
 * Kiểm thử ngẫu nhiên (dùng chung cho 3 heap)
 * -------------------------------------------------------------------------------------- */
static int heap_random_test(Kind kind, uint64_t seed, int32_t n, int ops, OpStats *stats_out) {
    uint64_t rng = seed;
    OpStats st;
    stats_reset(&st);
    AnyHeap h;
    any_init(&h, kind, n, &st);

    /* Mô hình đối chiếu */
    dist_t  *key_of = xcalloc((size_t)n, sizeof(dist_t), "test: key_of");
    char    *in_heap = xcalloc((size_t)n, 1, "test: in_heap");
    int32_t *cnt = xcalloc(KEY_RANGE, sizeof(int32_t), "test: cnt");
    int32_t  lo = KEY_RANGE;                  /* mọi khóa đang có đều >= lo */
    int32_t  in_model = 0;
    int      fail = 0;

    for (int step = 1; step <= ops && !fail; step++) {
        int r = (int)rng_below(&rng, 100);
        if (r < 40) {
            /* INSERT: chọn một đỉnh chưa ở trong heap (thử tối đa 10 lần) */
            int32_t v = -1;
            for (int t = 0; t < 10 && v < 0; t++) {
                int32_t c = (int32_t)rng_below(&rng, (uint64_t)n);
                if (!in_heap[c]) v = c;
            }
            if (v < 0) continue;
            dist_t k = (dist_t)rng_below(&rng, KEY_RANGE);
            any_insert(&h, v, k);
            in_heap[v] = 1; key_of[v] = k; cnt[k]++; in_model++;
            if (k < lo) lo = (int32_t)k;
        } else if (r < 70) {
            /* DECREASE-KEY: chọn một đỉnh đang ở trong heap, giảm khóa (có thể giữ nguyên) */
            int32_t v = -1;
            for (int t = 0; t < 10 && v < 0; t++) {
                int32_t c = (int32_t)rng_below(&rng, (uint64_t)n);
                if (in_heap[c]) v = c;
            }
            if (v < 0) continue;
            dist_t k = (dist_t)rng_below(&rng, (uint64_t)key_of[v] + 1);
            any_decrease(&h, v, k);
            cnt[key_of[v]]--; cnt[k]++; key_of[v] = k;
            if (k < lo) lo = (int32_t)k;
        } else {
            /* EXTRACT-MIN */
            if (in_model == 0) continue;
            while (cnt[lo] == 0) lo++;                    /* khóa nhỏ nhất theo mô hình */
            dist_t got_key;
            int32_t v = any_extract(&h, &got_key);
            if (got_key != lo || v < 0 || v >= n || !in_heap[v] || key_of[v] != got_key) {
                emit("LOG", "  extract sai: nhan (v=%d, key=%lld), mo hinh min=%d (buoc %d)", v, (long long)got_key, lo, step);
                fail = 1;
            }
            if (!fail) { in_heap[v] = 0; cnt[got_key]--; in_model--; }
        }
        if (!fail && any_size(&h) != in_model) {
            emit("LOG", "  kich thuoc lech: heap=%d mo hinh=%d (buoc %d)", any_size(&h), in_model, step);
            fail = 1;
        }
        if (!fail && step % CHECK_EVERY == 0 && any_check(&h) != 0) {
            emit("LOG", "  check that bai o buoc %d (ma %d)", step, any_check(&h));
            fail = 1;
        }
    }

    /* Rút cạnh heap: các khóa phải ra theo thứ tự không giảm và khớp mô hình. */
    dist_t prev = -1;
    while (!fail && !any_empty(&h)) {
        dist_t k;
        int32_t v = any_extract(&h, &k);
        if (k < prev || !in_heap[v] || key_of[v] != k) fail = 1;
        in_heap[v] = 0;
        prev = k;
    }
    if (!fail && any_check(&h) != 0) fail = 1;

    if (stats_out) *stats_out = st;
    free(key_of); free(in_heap); free(cnt);
    any_free(&h);
    return fail;
}

int test_bh_random(uint64_t seed, int32_t n, int ops)  { return heap_random_test(KIND_BH, seed, n, ops, NULL); }
int test_fh_random(uint64_t seed, int32_t n, int ops)  { return heap_random_test(KIND_FH, seed, n, ops, NULL); }
int test_fhp_random(uint64_t seed, int32_t n, int ops) { return heap_random_test(KIND_FHP, seed, n, ops, NULL); }

/* --------------------------------------------------------------------------------------
 * Kịch bản cascading-cut có kiểm soát (chỉ cho Fibonacci Heap)
 *
 * Dựng 16 nút khóa 100, 200, ..., 1600; extract-min (lấy khóa 100) làm consolidate gom 15 nút
 * còn lại thành các cây bậc 0, 1, 2, 3. Trong cây bậc 3 chắc chắn có một nút y KHÔNG phải gốc
 * và có 2 con. Giảm khóa cả hai con của y xuống dưới khóa của y:
 *   - lần 1: cắt con thứ nhất; y mất con đầu tiên -> y được ĐÁNH DẤU;
 *   - lần 2: cắt con thứ hai; y đã đánh dấu -> y bị CẮT DÂY CHUYỀN khỏi cha.
 * Kết quả phải có n_cut = 2, n_cascade >= 1, cấu trúc vẫn đúng, và các khóa rút ra đúng thứ tự.
 * -------------------------------------------------------------------------------------- */
static int cascade_scenario(Kind kind) {
    OpStats st;
    stats_reset(&st);
    AnyHeap h;
    any_init(&h, kind, 16, &st);
    dist_t key_of[16];
    char   alive[16];
    int    fail = 0;

    for (int32_t v = 0; v < 16; v++) { key_of[v] = 100 * (v + 1); alive[v] = 1; any_insert(&h, v, key_of[v]); }
    dist_t k0;
    if (any_extract(&h, &k0) != 0 || k0 != 100) fail = 1;
    alive[0] = 0;

    /* Tìm nút y: không phải gốc và có ít nhất 2 con. */
    int32_t y = -1;
    for (int32_t v = 1; v < 16 && y < 0; v++)
        if (any_parent(&h, v) != -1 && any_degree(&h, v) >= 2) y = v;
    if (y < 0) {
        emit("LOG", "  khong tim thay nut y (khong phai goc, >= 2 con)");
        any_free(&h);
        return 1;
    }
    int32_t c1 = any_first_child(&h, y);
    int32_t c2 = any_right_sibling(&h, c1);
    dist_t ky = any_key(&h, y);
    any_decrease(&h, c1, ky - 1);  key_of[c1] = ky - 1;     /* lần 1: y được đánh dấu */
    any_decrease(&h, c2, ky - 2);  key_of[c2] = ky - 2;     /* lần 2: y bị cắt dây chuyền */

    if (st.n_cut != 2 || st.n_cascade < 1) {
        emit("LOG", "  n_cut=%llu n_cascade=%llu (can n_cut=2, n_cascade>=1)", (unsigned long long)st.n_cut, (unsigned long long)st.n_cascade);
        fail = 1;
    }
    if (any_check(&h) != 0) fail = 1;

    /* Rút cạn: 15 nút, khóa không giảm, khớp khóa đã cập nhật. */
    dist_t prev = -1;
    int popped = 0;
    while (!fail && !any_empty(&h)) {
        dist_t k;
        int32_t v = any_extract(&h, &k);
        if (k < prev || !alive[v] || key_of[v] != k) fail = 1;
        alive[v] = 0;
        prev = k;
        popped++;
    }
    if (!fail && popped != 15) fail = 1;
    any_free(&h);
    return fail;
}

/* --------------------------------------------------------------------------------------
 * Kiểm thử Dijkstra
 * -------------------------------------------------------------------------------------- */

/* Chạy 3 phiên bản Dijkstra và bản ngây thơ từ src; trả về 0 nếu cả 4 cho cùng mảng dist,
 * cùng số đỉnh đến được, cùng checksum. Nếu expected != NULL thì còn so với mảng này. */
static int dijkstra_all_agree(const Graph *g, int32_t src, const dist_t *expected) {
    int32_t n = g->n;
    dist_t *ref = xmalloc((size_t)n * sizeof(dist_t), "test: dist chuan");
    dijkstra_naive(g, src, ref);
    SSSPResult r;
    sssp_alloc(&r, n);
    OpStats st;
    int fail = 0;
    uint64_t sum[3] = {0, 0, 0};
    int32_t reached[3] = {0, 0, 0};
    for (int k = 0; k < 3; k++) {
        if (k == 0) dijkstra_bh(g, src, &r, &st);
        else if (k == 1) dijkstra_fh(g, src, &r, &st);
        else dijkstra_fhp(g, src, &r, &st);
        for (int32_t v = 0; v < n; v++) {
            if (r.dist[v] != ref[v]) fail = 1;
            if (expected && r.dist[v] != expected[v]) fail = 1;
        }
        /* Các bộ đếm phải nhất quán với cách Dijkstra làm việc: mỗi đỉnh đến được được
         * chèn đúng 1 lần và lấy ra đúng 1 lần; mỗi cung của đỉnh đã chốt được xét 1 lần. */
        if (st.n_insert != (uint64_t)r.reached || st.n_extract != (uint64_t)r.reached) fail = 1;
        sum[k] = sssp_checksum(&r, n);
        reached[k] = r.reached;
    }
    if (sum[0] != sum[1] || sum[1] != sum[2] || reached[0] != reached[1] || reached[1] != reached[2]) fail = 1;
    sssp_free(&r);
    free(ref);
    return fail;
}

/* Ví dụ trong giáo trình (Lecture 12, slide 5), đỉnh 1..6 ứng với chỉ số 0..5. */
static int dijkstra_textbook_test(void) {
    static const Edge e[9] = {{0, 1, 5}, {0, 2, 2}, {1, 2, 1}, {1, 3, 5}, {2, 3, 9},
                              {2, 4, 11}, {3, 4, 2}, {3, 5, 8}, {4, 5, 3}};
    static const dist_t want[6] = {0, 3, 2, 8, 10, 13};
    Graph *g = graph_from_edges(6, e, 9);
    int fail = dijkstra_all_agree(g, 0, want);
    graph_free(g);
    return fail;
}

/* 300 đồ thị ngẫu nhiên nhỏ: có cạnh trùng, khuyên, trọng số 0, đồ thị không liên thông.
 * Mỗi đồ thị cũng được thử lại SAU khi graph_dedup: kết quả phải không đổi. */
static int dijkstra_random_graphs_test(void) {
    uint64_t rng = 20261206;
    int fail = 0;
    for (int t = 0; t < 300 && !fail; t++) {
        int32_t n = 2 + (int32_t)rng_below(&rng, 299);                 /* 2..300 đỉnh */
        int64_t m = (int64_t)rng_below(&rng, (uint64_t)(4 * n + 1));   /* 0..4n cạnh (có thể thưa -> không liên thông) */
        Edge *e = xmalloc((size_t)(m > 0 ? m : 1) * sizeof(Edge), "test: canh");
        for (int64_t i = 0; i < m; i++) {
            e[i].u = (int32_t)rng_below(&rng, (uint64_t)n);
            e[i].v = (int32_t)rng_below(&rng, (uint64_t)n);            /* u == v (khuyên) có thể xảy ra */
            e[i].w = (dist_t)rng_below(&rng, 101);                     /* 0..100, gồm cả trọng số 0 */
        }
        Graph *g = graph_from_edges(n, e, m);
        free(e);
        int32_t src = (int32_t)rng_below(&rng, (uint64_t)n);
        fail |= dijkstra_all_agree(g, src, NULL);

        /* Sau dedup: dist phải giống hệt trước dedup, và không còn cạnh trùng/khuyên. */
        dist_t *before = xmalloc((size_t)n * sizeof(dist_t), "test: dist truoc dedup");
        dijkstra_naive(g, src, before);
        int64_t m_before = g->m;
        int64_t removed = graph_dedup(g);
        if (g->m != m_before - removed || g->offset[n] != 2 * g->m) fail = 1;
        int32_t *seen = xmalloc((size_t)n * sizeof(int32_t), "test: seen");
        for (int32_t v = 0; v < n; v++) seen[v] = -1;
        for (int32_t u = 0; u < n && !fail; u++)
            for (int64_t a = g->offset[u]; a < g->offset[u + 1]; a++) {
                if (g->adj[a] == u) fail = 1;                  /* còn khuyên */
                if (seen[g->adj[a]] == u) fail = 1;            /* còn cạnh trùng */
                seen[g->adj[a]] = u;
            }
        free(seen);
        fail |= dijkstra_all_agree(g, src, before);
        free(before);
        graph_free(g);
    }
    return fail;
}

/* --------------------------------------------------------------------------------------
 * Kiểm thử bộ sinh đồ thị
 * -------------------------------------------------------------------------------------- */

/* Dấu vân tay của cả đồ thị (offset, adj, w) để kiểm tra tính tất định. */
static uint64_t graph_fingerprint(const Graph *g) {
    uint64_t h = 1469598103934665603ULL;
    for (int32_t u = 0; u <= g->n; u++) h = (h ^ (uint64_t)g->offset[u]) * 1099511628211ULL;
    for (int64_t a = 0; a < g->offset[g->n]; a++) {
        h = (h ^ (uint64_t)g->adj[a]) * 1099511628211ULL;
        h = (h ^ (uint64_t)g->w[a]) * 1099511628211ULL;
    }
    return h;
}

/* Kiểm tra tính đối xứng: mỗi cung u->v (trọng số w) phải có cung ngược v->u cùng trọng số. */
static int graph_is_symmetric(const Graph *g) {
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

/* Đồ thị đối kháng: từ đỉnh 0, dist[k] = k (đường 1-2-...-n trọng số 1), mỗi đỉnh được chèn
 * đúng 1 lần, và số decrease-key = m - (n-1) với CẢ BA heap (mọi cạnh trừ n-1 cạnh chèn đều
 * gây decrease-key). */
static int adversarial_check(const Graph *g) {
    int32_t n = g->n;
    int64_t want_dec = g->m - (n - 1);
    SSSPResult r;
    sssp_alloc(&r, n);
    OpStats st;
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
    Graph *g = gen_adv(50);
    int fail = (g->m != 1225) || !graph_is_symmetric(g);
    fail |= adversarial_check(g);
    graph_free(g);
    return fail;
}

static int gen_band_test(void) {
    Graph *g = gen_band(2000, 50);
    int fail = (g->m != 98725) || !graph_is_symmetric(g);
    fail |= adversarial_check(g);
    graph_free(g);
    return fail;
}

static int gen_geo_test(void) {
    int fail = 0;
    Graph *a = gen_geo(20000, 80000, 5, 0.01, 0);
    Graph *b = gen_geo(20000, 80000, 5, 0.01, 0);            /* cùng seed */
    Graph *c = gen_geo(20000, 80000, 6, 0.01, 0);            /* khác seed */
    int32_t *comp = xmalloc(20000 * sizeof(int32_t), "test: comp");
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
    Graph *s = gen_geo(2000, 8000, 7, 0.01, 0);                            /* đối xứng (kiểm tra trên đồ thị nhỏ) */
    if (!graph_is_symmetric(s)) fail = 1;
    graph_free(s);
    return fail;
}

static int gen_small_test(void) {
    int fail = 0;
    Graph *g = gen_small(10, 20, 3, 20);
    int32_t comp[10], id, size;
    if (g->m != 20 || graph_components(g, comp, &id, &size) != 1 || !graph_is_symmetric(g)) fail = 1;
    for (int64_t a = 0; a < g->offset[g->n]; a++)
        if (g->w[a] < 1 || g->w[a] > 20) fail = 1;
    graph_free(g);
    return fail;
}

/* --------------------------------------------------------------------------------------
 * Chạy toàn bộ
 * -------------------------------------------------------------------------------------- */

/* Ghi nhận kết quả một mục kiểm thử. */
static int report(const char *name, int fail) {
    emit("LOG", "[%s] %s", fail ? "FAIL" : "PASS", name);
    return fail;
}

int run_selftest(void) {
    int failed = 0;
    char name[160];
    static const Kind kinds[3] = {KIND_BH, KIND_FH, KIND_FHP};
    static const int32_t sizes[2] = {1000, 100000};

    /* Mục 1: kiểm thử ngẫu nhiên, 3 heap x 2 kích thước x 5 seed. */
    for (int k = 0; k < 3; k++) {
        for (int s = 0; s < 2; s++) {
            int bad = 0;
            uint64_t cascades = 0;
            for (uint64_t seed = 1; seed <= 5; seed++) {
                OpStats st;
                bad |= heap_random_test(kinds[k], seed, sizes[s], 200000, &st);
                cascades += st.n_cascade;
            }
            /* Với Fibonacci Heap, kiểm thử ngẫu nhiên phải thực sự chạm tới cascading-cut. */
            if (!bad && kinds[k] != KIND_BH && cascades == 0) {
                emit("LOG", "  kiem thu yeu: khong co lan cascading-cut nao");
                bad = 1;
            }
            snprintf(name, sizeof(name), "%s ngau nhien n=%d (5 seed x 200000 thao tac)", kind_name(kinds[k]), sizes[s]);
            failed |= report(name, bad);
        }
    }

    /* Mục 2: kịch bản cascading-cut có kiểm soát. */
    failed |= report("Fibonacci Heap (con tro): kich ban cascading-cut", cascade_scenario(KIND_FH));
    failed |= report("Fibonacci Heap (pool): kich ban cascading-cut", cascade_scenario(KIND_FHP));

    /* Mục 3: Dijkstra. */
    failed |= report("Dijkstra: vi du giao trinh 6 dinh, d = [0,3,2,8,10,13] (3 heap + ban ngay tho)", dijkstra_textbook_test());
    failed |= report("Dijkstra: 300 do thi ngau nhien (3 heap == ban ngay tho, truoc va sau dedup)", dijkstra_random_graphs_test());

    /* Mục 4: bộ sinh đồ thị. */
    failed |= report("Do thi doi khang day du n=50: dist[k]=k, n_decrease = m-(n-1) = 1176 (3 heap)", gen_adv_test());
    failed |= report("Do thi doi khang dai n=2000, k=50: dist[k]=k, n_decrease = 96726 (3 heap)", gen_band_test());
    failed |= report("Do thi geo N=20000, M=80000: lien thong, m sat M, tat dinh theo seed, doi xung", gen_geo_test());
    failed |= report("Do thi nho ngau nhien n=10, m=20: lien thong, trong so 1..20", gen_small_test());

    /* Mục 5: kích thước nút (đã kiểm tra lúc biên dịch bằng _Static_assert). */
    snprintf(name, sizeof(name), "Kich thuoc nut: FibNode = %zu byte, FibPoolNode = %zu byte", sizeof(FibNode), sizeof(FibPoolNode));
    failed |= report(name, sizeof(FibNode) != 48 || sizeof(FibPoolNode) != 32);

    if (failed) {
        emit("ERROR", "selftest: co muc that bai");
        return 1;
    }
    emit("DONE", "selftest ok");
    return 0;
}
