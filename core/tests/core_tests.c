// ======================================================================================
// core/tests/core_tests.c — Kiểm thử tự động cho phần lõi (bin/core_tests.exe).
//
// Kiểm tra:
//   1. Ba heap, mỗi heap 2 kích thước x 5 seed x 200 000 thao tác ngẫu nhiên, so với một
//      "mô hình đối chiếu" thật đơn giản; định kỳ kiểm tra toàn bộ cấu trúc bên trong heap.
//   2. Kịch bản cascading-cut dựng sẵn cho hai bản Fibonacci Heap.
//   3. Dijkstra (3 heap) trên ví dụ giáo trình và trên 300 đồ thị ngẫu nhiên, so với bản Dijkstra
//      "ngây thơ" O(n^2) không dùng heap (khó viết sai).
//   4. Kích thước nút đúng 48 / 32 byte.
// In "[PASS]" / "[FAIL]" cho từng mục; mã thoát 0 nếu mọi mục đạt.
//
// NGUYÊN TẮC: so sánh cài đặt thật với một cách làm khác thật đơn giản. Nếu hai cách cho cùng kết
// quả trên hàng trăm nghìn thao tác ngẫu nhiên thì rất khó có lỗi lọt qua.
// Chỉ dùng phần lõi (không dùng tools/), nên có một bộ sinh số ngẫu nhiên nhỏ riêng ở đây.
// ======================================================================================
#include <stdio.h>
#include <stdlib.h>

#include "../algorithms/dijkstra.h"
#include "../data_structures/any_heap.h"

#define KEY_RANGE 20000   // khóa ngẫu nhiên trong [0, KEY_RANGE): đủ nhỏ để có nhiều khóa trùng nhau
#define CHECK_EVERY 1000  // cứ 1000 thao tác thì kiểm tra toàn bộ cấu trúc một lần (kiểm tra tốn O(n))

// --------------------------------------------------------------------------------------
// Bộ sinh số ngẫu nhiên SplitMix64 (giống tools/graphlib/util.c; chép lại để lõi tự kiểm thử được)
// --------------------------------------------------------------------------------------
static uint64_t rnd_next(uint64_t *s) {
    uint64_t z = (*s += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}
// Số nguyên ngẫu nhiên trong [0, n).
static uint64_t rnd_below(uint64_t *s, uint64_t n) {
    return rnd_next(s) % n;
}

// --------------------------------------------------------------------------------------
// Kiểm tra toàn bộ cấu trúc bên trong heap
// --------------------------------------------------------------------------------------

// check_bh — kiểm tra Binary Heap còn đúng không. Trả về 0 nếu đúng, mã lỗi > 0 nếu sai.
// Đây là kiểm thử "hộp trắng": đọc thẳng các mảng a[] và pos[] bên trong heap.
static int check_bh(const binary_heap_t *h) {
    for (int32_t i = 1; i < h->size; i++)                 // tính chất heap: khóa cha <= khóa con
        if (h->a[(i - 1) / 2].key > h->a[i].key) return 1;
    for (int32_t i = 0; i < h->size; i++)                 // pos[] của mỗi đỉnh trong heap trỏ đúng ô
        if (h->pos[h->a[i].v] != i) return 2;
    int32_t in_heap = 0;
    for (int32_t v = 0; v < h->cap; v++)                  // không có đỉnh "ma": pos[v] != -1 thì v phải ở ô đó
        if (h->pos[v] != -1) {
            in_heap++;
            if (h->pos[v] < 0 || h->pos[v] >= h->size || h->a[h->pos[v]].v != v) return 3;
        }
    return in_heap == h->size ? 0 : 4;                    // số đỉnh có pos khác -1 = số phần tử
}

// check_fib — kiểm tra một Fibonacci Heap (cả hai bản) chỉ qua giao diện đọc của lõi.
// Trả về 0 nếu đúng, mã lỗi > 0 nếu sai. Duyệt toàn rừng bằng ngăn xếp tự quản (không đệ quy):
//   - mọi gốc: không có cha, liên kết trái/phải nhất quán, khóa >= khóa của min;
//   - mọi con: cha đúng, khóa >= khóa cha (tính chất heap), liên kết nhất quán;
//   - số con đếm được = degree; tổng số nút = size.
static int check_fib(const any_heap_t *h) {
    int32_t size = any_size(h);
    int32_t min = any_fib_min(h);
    if (size == 0) return min == -1 ? 0 : 1;              // heap rỗng thì không được có min
    if (min == -1) return 2;

    // stack chứa các đỉnh chờ xét; mỗi nút vào stack đúng một lần nên size ô là đủ.
    int32_t *stack = core_alloc((size_t)size * sizeof(int32_t), "check_fib stack");
    int32_t top = 0, seen = 0, err = 0;
    fib_node_view_t nm, nr, nb;
    any_fib_node(h, min, &nm);

    // Bước 1: đi một vòng danh sách gốc, bắt đầu từ min.
    int32_t r = min;
    do {
        any_fib_node(h, r, &nr);
        any_fib_node(h, nr.right, &nb);
        if (nb.left != r) err = 3;                        // hàng xóm phải của r phải nhận r là hàng xóm trái
        if (nr.parent != -1) err = 4;                     // gốc không có cha
        if (nr.key < nm.key) err = 5;                     // min phải nhỏ nhất trong các gốc
        if (top >= size) { err = 6; break; }              // nhiều nút hơn size: vòng bị hỏng
        stack[top++] = r;
        r = nr.right;
    } while (r != min && !err);

    // Bước 2: lấy dần từng nút ra khỏi stack, kiểm tra các con của nó và đẩy các con vào stack.
    while (top > 0 && !err) {
        int32_t x = stack[--top];
        fib_node_view_t nx;
        any_fib_node(h, x, &nx);
        seen++;
        int cnt = 0;                                      // số con đếm được
        if (nx.child != -1) {
            int32_t c = nx.child;
            do {
                fib_node_view_t nc;
                any_fib_node(h, c, &nc);
                any_fib_node(h, nc.right, &nb);
                if (nc.parent != x) err = 8;
                if (nc.key < nx.key) err = 9;             // tính chất heap
                if (nb.left != c) err = 10;
                cnt++;
                if (top >= size) { err = 6; break; }
                stack[top++] = c;
                c = nc.right;
            } while (c != nx.child && !err);
        }
        if (!err && cnt != nx.degree) err = 11;           // degree phải bằng số con thật
    }
    if (!err && seen != size) err = 12;                   // tổng số nút gặp được phải bằng size
    free(stack);
    return err;
}

// check_any — chọn hàm kiểm tra phù hợp với loại heap.
static int check_any(const any_heap_t *h) {
    return h->kind == KIND_BH ? check_bh(&h->bh) : check_fib(h);
}

// --------------------------------------------------------------------------------------
// Mục 1: kiểm thử ngẫu nhiên, so với mô hình đối chiếu
// --------------------------------------------------------------------------------------
// MÔ HÌNH ĐỐI CHIẾU: mảng key_of[v] (khóa của v), cờ in_heap[v], và mảng đếm cnt[k] = số đỉnh
// đang có khóa k. Khóa nhỏ nhất = chỉ số k nhỏ nhất có cnt[k] > 0. Ta giữ một "mốc dưới" lo
// (mọi khóa đang có đều >= lo) và chỉ quét lên từ lo, nên mỗi lần lấy min rất rẻ; nhờ vậy kiểm
// thử chạy nhanh được cả với n = 100 000.
//
// heap_random_test — chạy `ops` thao tác ngẫu nhiên (40% insert, 30% decrease-key, 30% extract-min)
// trên heap loại `kind` có n đỉnh, so từng kết quả với mô hình.
//   seed      : hạt giống ngẫu nhiên (khác seed -> khác dãy thao tác);
//   stats_out : nếu khác NULL, nhận bộ đếm sau khi chạy (để biết có xảy ra cascading-cut không).
// Trả về 0 nếu đạt.
static int heap_random_test(heap_kind_t kind, uint64_t seed, int32_t n, int ops, op_stats_t *stats_out) {
    uint64_t rng = seed;
    op_stats_t st;
    stats_reset(&st);
    any_heap_t h;
    any_init(&h, kind, n, &st);

    dist_t  *key_of = core_calloc((size_t)n, sizeof(dist_t), "test: key_of");
    char    *in_heap = core_calloc((size_t)n, 1, "test: in_heap");
    int32_t *cnt = core_calloc(KEY_RANGE, sizeof(int32_t), "test: cnt");
    int32_t  lo = KEY_RANGE;                  // mốc dưới: mọi khóa đang có đều >= lo
    int32_t  in_model = 0;                    // số phần tử theo mô hình
    int      fail = 0;

    for (int step = 1; step <= ops && !fail; step++) {
        int r = (int)rnd_below(&rng, 100);    // chọn loại thao tác theo tỉ lệ phần trăm
        if (r < 40) {
            // INSERT: tìm một đỉnh chưa ở trong heap (thử tối đa 10 lần; heap đầy thì bỏ qua lượt này).
            int32_t v = -1;
            for (int t = 0; t < 10 && v < 0; t++) {
                int32_t c = (int32_t)rnd_below(&rng, (uint64_t)n);
                if (!in_heap[c]) v = c;
            }
            if (v < 0) continue;
            dist_t k = (dist_t)rnd_below(&rng, KEY_RANGE);
            any_insert(&h, v, k);
            in_heap[v] = 1; key_of[v] = k; cnt[k]++; in_model++;     // cập nhật mô hình giống hệt
            if (k < lo) lo = (int32_t)k;
        } else if (r < 70) {
            // DECREASE-KEY: chọn một đỉnh đang ở trong heap, khóa mới ngẫu nhiên trong [0, khóa cũ]
            // (có thể giữ nguyên khóa: trường hợp biên cũng phải đúng).
            int32_t v = -1;
            for (int t = 0; t < 10 && v < 0; t++) {
                int32_t c = (int32_t)rnd_below(&rng, (uint64_t)n);
                if (in_heap[c]) v = c;
            }
            if (v < 0) continue;
            dist_t k = (dist_t)rnd_below(&rng, (uint64_t)key_of[v] + 1);
            any_decrease(&h, v, k);
            cnt[key_of[v]]--; cnt[k]++; key_of[v] = k;
            if (k < lo) lo = (int32_t)k;
        } else {
            // EXTRACT-MIN: khóa lấy ra phải bằng khóa nhỏ nhất của mô hình, và đỉnh phải đúng là
            // đỉnh mang khóa đó (khi có nhiều đỉnh cùng khóa, đỉnh nào cũng được chấp nhận).
            if (in_model == 0) continue;
            while (cnt[lo] == 0) lo++;                    // khóa nhỏ nhất theo mô hình
            dist_t got_key;
            int32_t v = any_extract(&h, &got_key);
            if (got_key != lo || v < 0 || v >= n || !in_heap[v] || key_of[v] != got_key) {
                printf("  extract sai: nhan (v=%d, key=%lld), mo hinh min=%d (buoc %d)\n", v, (long long)got_key, lo, step);
                fail = 1;
            }
            if (!fail) { in_heap[v] = 0; cnt[got_key]--; in_model--; }
        }
        if (!fail && any_size(&h) != in_model) {          // kích thước phải luôn khớp
            printf("  kich thuoc lech: heap=%d mo hinh=%d (buoc %d)\n", any_size(&h), in_model, step);
            fail = 1;
        }
        if (!fail && step % CHECK_EVERY == 0 && check_any(&h) != 0) {
            printf("  kiem tra cau truc that bai o buoc %d (ma %d)\n", step, check_any(&h));
            fail = 1;
        }
    }

    // Rút cạn heap: khóa phải ra theo thứ tự KHÔNG GIẢM và khớp mô hình.
    dist_t prev = -1;
    while (!fail && !any_empty(&h)) {
        dist_t k;
        int32_t v = any_extract(&h, &k);
        if (k < prev || !in_heap[v] || key_of[v] != k) fail = 1;
        in_heap[v] = 0;
        prev = k;
    }
    if (!fail && check_any(&h) != 0) fail = 1;

    if (stats_out != NULL) *stats_out = st;
    free(key_of); free(in_heap); free(cnt);
    any_free(&h);
    return fail;
}

// --------------------------------------------------------------------------------------
// Mục 2: kịch bản cascading-cut dựng sẵn (chỉ cho hai bản Fibonacci Heap)
// --------------------------------------------------------------------------------------
// Chèn 16 đỉnh với khóa 100, 200, ..., 1600; extract-min (lấy khóa 100) làm consolidate gom 15
// nút còn lại thành các cây bậc 0, 1, 2, 3 (15 = 1 + 2 + 4 + 8). Trong cây bậc 3 chắc chắn có
// một nút y KHÔNG phải gốc và có 2 con. Giảm khóa lần lượt hai con của y xuống dưới khóa của y:
//   - lần 1: con thứ nhất bị cắt; y mất con đầu tiên -> y được ĐÁNH DẤU;
//   - lần 2: con thứ hai bị cắt; y đã có dấu -> y bị CẮT DÂY CHUYỀN khỏi cha.
// Phải thấy n_cut = 2, n_cascade >= 1, cấu trúc vẫn đúng, và rút cạn ra đúng thứ tự khóa.
static int cascade_scenario(heap_kind_t kind) {
    op_stats_t st;
    stats_reset(&st);
    any_heap_t h;
    any_init(&h, kind, 16, &st);
    dist_t key_of[16];
    char   alive[16];
    int    fail = 0;

    for (int32_t v = 0; v < 16; v++) { key_of[v] = 100 * (v + 1); alive[v] = 1; any_insert(&h, v, key_of[v]); }
    dist_t k0;
    if (any_extract(&h, &k0) != 0 || k0 != 100) fail = 1;     // đỉnh 0 (khóa 100) phải ra đầu tiên
    alive[0] = 0;

    // Tìm nút y: không phải gốc và có ít nhất 2 con (đọc qua giao diện đọc của lõi).
    int32_t y = -1;
    for (int32_t v = 1; v < 16 && y < 0; v++) {
        fib_node_view_t nv;
        any_fib_node(&h, v, &nv);
        if (nv.parent != -1 && nv.degree >= 2) y = v;
    }
    if (y < 0) {
        printf("  khong tim thay nut y (khong phai goc, >= 2 con)\n");
        any_free(&h);
        return 1;
    }
    fib_node_view_t ny, nc1;
    any_fib_node(&h, y, &ny);
    int32_t c1 = ny.child;                    // con thứ nhất của y
    any_fib_node(&h, c1, &nc1);
    int32_t c2 = nc1.right;                   // con thứ hai: anh em bên phải của c1
    // Hạ khóa hai con xuống ngay dưới khóa của y (ky - 1, ky - 2) để chắc chắn vi phạm với cha y.
    any_decrease(&h, c1, ny.key - 1);  key_of[c1] = ny.key - 1;    // lần 1: y được đánh dấu
    any_decrease(&h, c2, ny.key - 2);  key_of[c2] = ny.key - 2;    // lần 2: y bị cắt dây chuyền

    if (st.n_cut != 2 || st.n_cascade < 1) {
        printf("  n_cut=%llu n_cascade=%llu (can n_cut=2, n_cascade>=1)\n",
               (unsigned long long)st.n_cut, (unsigned long long)st.n_cascade);
        fail = 1;
    }
    if (check_fib(&h) != 0) fail = 1;

    // Rút cạn: 15 nút, khóa không giảm, khớp khóa đã cập nhật.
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

// --------------------------------------------------------------------------------------
// Mục 3: Dijkstra
// --------------------------------------------------------------------------------------

// dijkstra_naive — Dijkstra O(n^2) KHÔNG dùng heap, làm đáp án đối chiếu.
// Mỗi vòng duyệt cả n đỉnh để tìm đỉnh chưa chốt có dist nhỏ nhất: chậm nhưng rất khó viết sai.
//   g : đồ thị;  src : đỉnh nguồn;  dist_out : mảng n phần tử nhận kết quả.
static void dijkstra_naive(const graph_t *g, int32_t src, dist_t *dist_out) {
    int32_t n = g->n;
    char *done = core_calloc((size_t)n, 1, "naive.done");
    for (int32_t v = 0; v < n; v++) dist_out[v] = DIST_INF;
    dist_out[src] = 0;
    for (int32_t round = 0; round < n; round++) {
        int32_t u = -1;                                     // tìm đỉnh chưa chốt có dist nhỏ nhất
        for (int32_t v = 0; v < n; v++)
            if (!done[v] && dist_out[v] != DIST_INF && (u < 0 || dist_out[v] < dist_out[u])) u = v;
        if (u < 0) break;                                   // không còn đỉnh nào tới được
        done[u] = 1;
        for (int64_t a = g->offset[u]; a < g->offset[u + 1]; a++) {
            int32_t v = g->adj[a];
            if (dist_out[u] + g->w[a] < dist_out[v]) dist_out[v] = dist_out[u] + g->w[a];
        }
    }
    free(done);
}

// dijkstra_all_agree — chạy 3 bản Dijkstra từ src, so với bản ngây thơ (và với expected nếu khác
// NULL). Kiểm tra thêm: mỗi đỉnh tới được được chèn đúng 1 lần và lấy ra đúng 1 lần.
// Trả về 0 nếu đạt.
static int dijkstra_all_agree(const graph_t *g, int32_t src, const dist_t *expected) {
    int32_t n = g->n;
    dist_t *ref = core_alloc((size_t)n * sizeof(dist_t), "test: dist chuan");
    dijkstra_naive(g, src, ref);
    sssp_result_t r;
    sssp_alloc(&r, n);
    op_stats_t st;
    int fail = 0;
    int32_t reached[3] = {0, 0, 0};
    for (int k = 0; k < 3; k++) {
        if (k == 0) dijkstra_bh(g, src, &r, &st);
        else if (k == 1) dijkstra_fh(g, src, &r, &st);
        else dijkstra_fhp(g, src, &r, &st);
        for (int32_t v = 0; v < n; v++) {
            if (r.dist[v] != ref[v]) fail = 1;
            if (expected != NULL && r.dist[v] != expected[v]) fail = 1;
        }
        if (st.n_insert != (uint64_t)r.reached || st.n_extract != (uint64_t)r.reached) fail = 1;
        reached[k] = r.reached;
    }
    if (reached[0] != reached[1] || reached[1] != reached[2]) fail = 1;
    sssp_free(&r);
    free(ref);
    return fail;
}

// Ví dụ trong giáo trình (Lecture 12, slide 5): đỉnh 1..6 ứng với chỉ số 0..5, nguồn là đỉnh 1.
static int dijkstra_textbook_test(void) {
    static const edge_t e[9] = {{0, 1, 5}, {0, 2, 2}, {1, 2, 1}, {1, 3, 5}, {2, 3, 9},
                              {2, 4, 11}, {3, 4, 2}, {3, 5, 8}, {4, 5, 3}};
    static const dist_t want[6] = {0, 3, 2, 8, 10, 13};    // đáp số trong slide
    graph_t *g = graph_from_edges(6, e, 9);
    int fail = dijkstra_all_agree(g, 0, want);
    graph_free(g);
    return fail;
}

// 300 đồ thị ngẫu nhiên nhỏ có đủ các trường hợp biên: cạnh trùng, khuyên (u–u), trọng số 0,
// đồ thị không liên thông (thưa).
static int dijkstra_random_graphs_test(void) {
    uint64_t rng = 20261206;
    int fail = 0;
    for (int t = 0; t < 300 && !fail; t++) {
        int32_t n = 2 + (int32_t)rnd_below(&rng, 299);                 // 2..300 đỉnh
        int64_t m = (int64_t)rnd_below(&rng, (uint64_t)(4 * n + 1));   // 0..4n cạnh
        edge_t *e = core_alloc((size_t)(m > 0 ? m : 1) * sizeof(edge_t), "test: canh");
        for (int64_t i = 0; i < m; i++) {
            e[i].u = (int32_t)rnd_below(&rng, (uint64_t)n);
            e[i].v = (int32_t)rnd_below(&rng, (uint64_t)n);            // u == v có thể xảy ra
            e[i].w = (dist_t)rnd_below(&rng, 101);                     // 0..100, gồm cả 0
        }
        graph_t *g = graph_from_edges(n, e, m);
        free(e);
        int32_t src = (int32_t)rnd_below(&rng, (uint64_t)n);
        fail |= dijkstra_all_agree(g, src, NULL);
        graph_free(g);
    }
    return fail;
}

// --------------------------------------------------------------------------------------
// Chạy toàn bộ
// --------------------------------------------------------------------------------------

// In kết quả một mục; trả lại fail để cộng dồn.
static int report(const char *name, int fail) {
    printf("[%s] %s\n", fail ? "FAIL" : "PASS", name);
    fflush(stdout);
    return fail;
}

int main(void) {
    int failed = 0;
    char name[160];
    static const heap_kind_t kinds[3] = {KIND_BH, KIND_FH, KIND_FHP};
    static const int32_t sizes[2] = {1000, 100000};     // heap nhỏ (nhiều va chạm) và heap lớn

    // Mục 1: 3 heap x 2 kích thước x 5 seed, mỗi lần 200 000 thao tác.
    for (int k = 0; k < 3; k++) {
        for (int s = 0; s < 2; s++) {
            int bad = 0;
            uint64_t cascades = 0;
            for (uint64_t seed = 1; seed <= 5; seed++) {
                op_stats_t st;
                bad |= heap_random_test(kinds[k], seed, sizes[s], 200000, &st);
                cascades += st.n_cascade;
            }
            // Với Fibonacci Heap, kiểm thử phải thật sự chạm tới cascading-cut thì mới có giá trị.
            if (!bad && kinds[k] != KIND_BH && cascades == 0) {
                printf("  kiem thu yeu: khong co lan cascading-cut nao\n");
                bad = 1;
            }
            snprintf(name, sizeof(name), "%s ngau nhien n=%d (5 seed x 200000 thao tac)", any_kind_name(kinds[k]), sizes[s]);
            failed |= report(name, bad);
        }
    }

    // Mục 2: kịch bản cascading-cut.
    failed |= report("Fibonacci Heap (con tro): kich ban cascading-cut", cascade_scenario(KIND_FH));
    failed |= report("Fibonacci Heap (pool): kich ban cascading-cut", cascade_scenario(KIND_FHP));

    // Mục 3: Dijkstra.
    failed |= report("Dijkstra: vi du giao trinh 6 dinh, d = [0,3,2,8,10,13] (3 heap + ban ngay tho)", dijkstra_textbook_test());
    failed |= report("Dijkstra: 300 do thi ngau nhien (3 heap == ban ngay tho)", dijkstra_random_graphs_test());

    // Mục 4: kích thước nút (cũng đã được _Static_assert kiểm tra lúc biên dịch).
    snprintf(name, sizeof(name), "Kich thuoc nut: fib_node_t = %zu byte, fib_pool_node_t = %zu byte", sizeof(fib_node_t), sizeof(fib_pool_node_t));
    failed |= report(name, sizeof(fib_node_t) != 48 || sizeof(fib_pool_node_t) != 32);

    if (failed) {
        printf("ERROR core_tests: co muc that bai\n");
        return 1;
    }
    printf("DONE core_tests ok\n");
    return 0;
}
