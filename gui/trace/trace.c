/* ======================================================================================
 * gui/trace/trace.c — Chương trình MINH HỌA TỪNG BƯỚC (bin/trace.exe), phục vụ giao diện.
 *
 * Chạy Dijkstra trên đồ thị NHỎ (<= 50 đỉnh) bằng đúng các heap của phần lõi, và sau mỗi thao
 * tác in ra trạng thái thô (heap, dist, prev, state) dưới dạng JSON để GUI (Tab 1) và script
 * vẽ hình cho báo cáo (gui/report_export/trace_to_tikz.py) "phát lại". Nhờ vậy hình minh họa
 * chính là hoạt động của mã C đã được kiểm thử và đo hiệu năng.
 *
 *   trace --input F --heap bh|fh|fhp [--source S] [--target T] [--detail 1]
 *
 * --detail 1 (Tab 1 của GUI dùng chế độ này): in thêm ảnh chụp heap sau MỖI sự kiện bên trong
 * heap (đặt vào ô cuối, đổi chỗ, đưa con lên gốc, ghép cây, cắt, đánh dấu...), để GUI cho xem
 * từng bước nhỏ của một thao tác heap. Không có --detail thì đầu ra giữ đúng như cũ (script vẽ
 * hình cho báo cáo dùng đầu ra này).
 *
 * CÁCH LẤY THÔNG TIN TỪ PHẦN LÕI (không sửa gì trong lõi):
 *   - Trạng thái heap: đọc qua giao diện đọc của lõi (bh_get_item, any_fib_min, any_fib_node).
 *   - Sự kiện bên trong heap (đổi chỗ, ghép cây, cắt, cắt dây chuyền, đánh dấu): gắn hàm
 *     on_heap_event vào "chuông báo" g_heap_event của lõi (core/common.h).
 *   - Vòng lặp Dijkstra được viết lại ở đây (cùng mã giả với core/algorithms/dijkstra.c) để chen
 *     lệnh in sau mỗi bước; các thao tác heap vẫn là của lõi, gọi qua any_heap_t.
 *
 * Đầu ra: mỗi dòng một đối tượng JSON (đỉnh là chỉ số từ 0). Các loại sự kiện:
 *   init      {"ev":"init","n":6,"heap":"fh","source":0}
 *   scan      xét một cạnh: {"ev":"scan","u":..,"v":..,"w":..,"old":null|số,"new":số,"result":
 *             "insert"|"decrease"|"skip_done"|"no_improve"}
 *   insert / decrease / extract   thao tác heap đã thực hiện
 *   swap {"a","b"} (BH);  link {"parent","child"}, cut/cascade {"v","from"}, mark {"v"} (FH)
 *   snapshot  ảnh chụp sau mỗi insert / decrease / extract (một "bước" của giao diện):
 *             {"ev":"snapshot","heap":{...},"dist":[..],"prev":[..],"state":[..]}
 *             heap = {"type":"binary","items":[[v,key],...]}  hoặc
 *                    {"type":"fib","min":v,"roots":[{"v":..,"key":..,"mark":0,"children":[..]},..]}
 *   done      {"ev":"done","dist":[..],"prev":[..],"ops":{...}}
 *
 * Chế độ --detail 1 thêm:
 *   op        in TRƯỚC mỗi thao tác heap: {"ev":"op","op":"insert","v":..,"key":..},
 *             {"ev":"op","op":"extract","v":<đỉnh min>,"key":..}, {"ev":"op","op":"decrease","v","old","new"}
 *   place {"v","i"}, root {"v","taken"} (BH);  promote {"v","from"}, remove {"v"} (FH);  key {"v"}
 *   micro     ảnh chụp ngay sau mỗi sự kiện bên trong heap, cùng dạng với snapshot
 *   Ở chế độ này heap Fibonacci được in dạng danh sách nút phẳng (không lồng cây):
 *             {"type":"fib","min":v|null,"nodes":[[v,key,parent,mark],...]}
 *   TẠI SAO dạng phẳng, dựng từ con trỏ cha: trong lúc gom cây (consolidate) danh sách gốc vòng
 *   đang được dựng lại nên KHÔNG đi theo vòng được; còn con trỏ cha của mọi nút luôn đúng. Lúc
 *   đó min cũng chưa được tìm lại nên in null.
 *
 * dist có giá trị null cho đỉnh chưa tới được; state: 0 chưa gặp, 1 trong heap, 2 đã chốt.
 * ====================================================================================== */
#include <stdio.h>
#include <string.h>

#include "../../core/algorithms/dijkstra.h"
#include "../../core/data_structures/any_heap.h"
#include "../../tools/graphlib/graph_io.h"
#include "../../tools/graphlib/util.h"

#define TRACE_MAX_N 50

/* Trạng thái dùng chung giữa main và hàm nhận sự kiện (để hàm nhận sự kiện tự chụp ảnh heap). */
static int g_detail = 0;                    /* 1 = chế độ chi tiết (--detail 1) */
static const any_heap_t *g_h = NULL;        /* heap đang chạy */
static const sssp_result_t *g_r = NULL;     /* mảng dist, prev, state đang chạy */
static int32_t g_n = 0;                     /* số đỉnh */
static int32_t g_removed = -1;              /* đỉnh vừa gỡ khỏi heap trong extract-min đang chạy (-1: không có) */

static void print_snapshot(const char *ev_name, const any_heap_t *h, const sssp_result_t *r, int32_t n);

/* Hàm gắn vào g_heap_event: đổi mỗi sự kiện của heap thành một dòng JSON; ở chế độ chi tiết thì
 * in thêm ảnh chụp heap ngay sau sự kiện. */
static void on_heap_event(const char *event, int32_t a, int32_t b) {
    if (strcmp(event, "swap") == 0)
        printf("{\"ev\":\"swap\",\"a\":%d,\"b\":%d}\n", a, b);
    else if (strcmp(event, "link") == 0)
        printf("{\"ev\":\"link\",\"parent\":%d,\"child\":%d}\n", a, b);
    else if (strcmp(event, "mark") == 0)
        printf("{\"ev\":\"mark\",\"v\":%d}\n", a);
    else if (strcmp(event, "cut") == 0 || strcmp(event, "cascade") == 0)
        printf("{\"ev\":\"%s\",\"v\":%d,\"from\":%d}\n", event, a, b);
    else if (!g_detail)                             /* các sự kiện còn lại chỉ in ở chế độ chi tiết */
        return;
    else if (strcmp(event, "place") == 0)
        printf("{\"ev\":\"place\",\"v\":%d,\"i\":%d}\n", a, b);
    else if (strcmp(event, "root") == 0)
        printf("{\"ev\":\"root\",\"v\":%d,\"taken\":%d}\n", a, b);
    else if (strcmp(event, "key") == 0)
        printf("{\"ev\":\"key\",\"v\":%d}\n", a);
    else if (strcmp(event, "promote") == 0)
        printf("{\"ev\":\"promote\",\"v\":%d,\"from\":%d}\n", a, b);
    else if (strcmp(event, "remove") == 0) {
        printf("{\"ev\":\"remove\",\"v\":%d}\n", a);
        g_removed = a;                              /* từ giờ tới hết extract-min: không vẽ nút a nữa */
    } else
        return;                                     /* sự kiện lạ: bỏ qua */
    if (g_detail)
        print_snapshot("micro", g_h, g_r, g_n);
}

/* In mảng khoảng cách dạng JSON; DIST_INF in thành null. */
static void print_dist(const dist_t *d, int32_t n) {
    printf("[");
    for (int32_t v = 0; v < n; v++) {
        if (v) printf(",");
        if (d[v] == DIST_INF) printf("null"); else printf("%lld", (long long)d[v]);
    }
    printf("]");
}

/* In một cây Fibonacci (gốc x) dạng JSON, đệ quy theo các con (đồ thị nhỏ nên đệ quy nông). */
static void print_fib_tree(const any_heap_t *h, int32_t x) {
    fib_node_view_t nx;
    any_fib_node(h, x, &nx);
    printf("{\"v\":%d,\"key\":%lld,\"mark\":%d,\"children\":[", x, (long long)nx.key, nx.mark);
    if (nx.child != -1) {                           /* đi vòng danh sách con, bắt đầu từ nx.child */
        int32_t c = nx.child;
        do {
            if (c != nx.child) printf(",");
            print_fib_tree(h, c);
            fib_node_view_t nc;
            any_fib_node(h, c, &nc);
            c = nc.right;
        } while (c != nx.child);
    }
    printf("]}");
}

/* Chế độ chi tiết: in Fibonacci Heap dạng danh sách nút phẳng [v, key, cha, dấu], dựng từ con trỏ
 * cha (luôn đúng kể cả khi đang gom cây). Các nút trong heap = các đỉnh có state "trong heap",
 * trừ đỉnh vừa bị gỡ ra (g_removed). */
static void print_fib_flat(const any_heap_t *h, const sssp_result_t *r, int32_t n) {
    printf("{\"type\":\"fib\",\"min\":");
    if (g_removed != -1) printf("null");             /* đang trong extract-min sau khi gỡ min: chưa có min mới */
    else printf("%d", any_fib_min(h));
    printf(",\"nodes\":[");
    int first = 1;
    for (int32_t v = 0; v < n; v++) {
        if (r->state[v] != ST_IN_HEAP || v == g_removed) continue;
        fib_node_view_t nv;
        any_fib_node(h, v, &nv);
        printf("%s[%d,%lld,%d,%d]", first ? "" : ",", v, (long long)nv.key, nv.parent, nv.mark);
        first = 0;
    }
    printf("]}");
}

/* In cấu trúc heap hiện tại dạng JSON, chỉ dùng giao diện đọc của lõi. */
static void print_heap(const any_heap_t *h) {
    if (h->kind == KIND_BH) {                       /* Binary Heap: các ô mảng theo thứ tự */
        printf("{\"type\":\"binary\",\"items\":[");
        for (int32_t i = 0; i < bh_size(&h->bh); i++) {
            int32_t v;
            dist_t key;
            bh_get_item(&h->bh, i, &v, &key);
            printf("%s[%d,%lld]", i ? "," : "", v, (long long)key);
        }
        printf("]}");
        return;
    }
    int32_t min = any_fib_min(h);                   /* Fibonacci Heap: danh sách gốc bắt đầu từ min */
    printf("{\"type\":\"fib\",\"min\":%d,\"roots\":[", min);
    if (min != -1) {
        int32_t r = min;
        do {
            if (r != min) printf(",");
            print_fib_tree(h, r);
            fib_node_view_t nr;
            any_fib_node(h, r, &nr);
            r = nr.right;
        } while (r != min);
    }
    printf("]}");
}

/* Ảnh chụp: cấu trúc heap + mảng dist, prev, state. ev_name = "snapshot" (sau mỗi thao tác heap,
 * một "bước" của Dijkstra) hoặc "micro" (sau mỗi sự kiện bên trong heap, chế độ chi tiết). */
static void print_snapshot(const char *ev_name, const any_heap_t *h, const sssp_result_t *r, int32_t n) {
    printf("{\"ev\":\"%s\",\"heap\":", ev_name);
    if (g_detail && h->kind != KIND_BH) print_fib_flat(h, r, n);
    else print_heap(h);
    printf(",\"dist\":");
    print_dist(r->dist, n);
    printf(",\"prev\":[");
    for (int32_t v = 0; v < n; v++) printf("%s%d", v ? "," : "", r->prev[v]);
    printf("],\"state\":[");
    for (int32_t v = 0; v < n; v++) printf("%s%d", v ? "," : "", r->state[v]);
    printf("]}\n");
}

static void print_help(void) {
    printf("trace - chay Dijkstra tung buoc tren do thi nho (<= %d dinh), in JSON cho GUI\n\n"
           "  trace --input F --heap bh|fh|fhp [--source S] [--target T] [--detail 1]\n", TRACE_MAX_N);
}

/* Chế độ chi tiết: đọc đỉnh và khóa đang ở min (để in dòng "op" trước extract-min). */
static void peek_min(const any_heap_t *h, int32_t *v, dist_t *key) {
    if (h->kind == KIND_BH) {
        bh_get_item(&h->bh, 0, v, key);             /* Binary Heap: min ở ô 0 */
        return;
    }
    fib_node_view_t nv;
    *v = any_fib_min(h);
    any_fib_node(h, *v, &nv);
    *key = nv.key;
}

int main(int argc, char **argv) {
    if (argc < 2 || strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0) {
        print_help();
        return 0;
    }
    /* Bước 1: đọc tham số. */
    const char *path = arg_str(argc, argv, "--input", NULL);
    const char *hname = arg_str(argc, argv, "--heap", "fh");
    long long source = arg_int(argc, argv, "--source", 0);
    long long target = arg_int(argc, argv, "--target", -1);     /* -1 = chạy tới khi heap rỗng */
    g_detail = arg_int(argc, argv, "--detail", 0) != 0;
    if (!path) {
        emit("ERROR", "thieu tham so --input");
        return 1;
    }
    heap_kind_t kind;
    if (strcmp(hname, "bh") == 0) kind = KIND_BH;
    else if (strcmp(hname, "fh") == 0) kind = KIND_FH;
    else if (strcmp(hname, "fhp") == 0) kind = KIND_FHP;
    else {
        emit("ERROR", "--heap phai la bh, fh hoac fhp");
        return 1;
    }

    /* Bước 2: đọc đồ thị và kiểm tra kích thước, đỉnh nguồn/đích. */
    graph_t *g = graph_load(path, 0);
    if (!g) return 1;
    int32_t n = g->n;
    if (n > TRACE_MAX_N) {
        emit("ERROR", "trace chi danh cho do thi nho (n <= %d), file nay co n = %d", TRACE_MAX_N, n);
        return 1;
    }
    if (source < 0 || source >= n || target >= n) {
        emit("ERROR", "--source/--target ngoai khoang [0, %d)", n);
        return 1;
    }

    /* Bước 3: tạo heap của lõi, gắn hàm nhận sự kiện. */
    op_stats_t st;
    stats_reset(&st);
    any_heap_t h;
    any_init(&h, kind, n, &st);
    sssp_result_t r;
    sssp_alloc(&r, n);
    g_heap_event = on_heap_event;
    g_h = &h;                                       /* cho hàm nhận sự kiện tự chụp ảnh (chế độ chi tiết) */
    g_r = &r;
    g_n = n;

    printf("{\"ev\":\"init\",\"n\":%d,\"heap\":\"%s\",\"source\":%lld}\n", n, hname, source);

    /* Bước 4: Dijkstra (cùng mã giả với core/algorithms/dijkstra.c), in sau mỗi thao tác. */
    for (int32_t v = 0; v < n; v++) {
        r.dist[v] = DIST_INF;
        r.prev[v] = -1;
        r.state[v] = ST_UNSEEN;
    }
    r.reached = 0;
    r.dist[source] = 0;
    r.state[source] = ST_IN_HEAP;
    if (g_detail) printf("{\"ev\":\"op\",\"op\":\"insert\",\"v\":%lld,\"key\":0}\n", source);
    any_insert(&h, (int32_t)source, 0);
    printf("{\"ev\":\"insert\",\"v\":%lld,\"key\":0}\n", source);
    print_snapshot("snapshot", &h, &r, n);

    while (!any_empty(&h)) {
        dist_t du;
        if (g_detail) {
            int32_t mv;
            dist_t mk;
            peek_min(&h, &mv, &mk);
            printf("{\"ev\":\"op\",\"op\":\"extract\",\"v\":%d,\"key\":%lld}\n", mv, (long long)mk);
        }
        int32_t u = any_extract(&h, &du);          /* các sự kiện link/... được in ngay trong lúc này */
        g_removed = -1;                            /* extract-min xong: heap lại ở trạng thái bình thường */
        r.state[u] = ST_DONE;
        r.reached++;
        printf("{\"ev\":\"extract\",\"v\":%d,\"key\":%lld}\n", u, (long long)du);
        print_snapshot("snapshot", &h, &r, n);
        if (u == target) break;                    /* đã chốt đỉnh đích: dừng sớm như trong slide */

        for (int64_t a = g->offset[u]; a < g->offset[u + 1]; a++) {
            int32_t v = g->adj[a];
            dist_t w = g->w[a];
            if (r.state[v] == ST_DONE) {           /* v đã chốt: bỏ qua */
                printf("{\"ev\":\"scan\",\"u\":%d,\"v\":%d,\"w\":%lld,\"old\":%lld,\"new\":%lld,\"result\":\"skip_done\"}\n",
                       u, v, (long long)w, (long long)r.dist[v], (long long)(du + w));
                continue;
            }
            dist_t nd = du + w;
            dist_t old = r.dist[v];
            if (nd >= old) {                       /* không cải thiện được */
                printf("{\"ev\":\"scan\",\"u\":%d,\"v\":%d,\"w\":%lld,\"old\":%lld,\"new\":%lld,\"result\":\"no_improve\"}\n",
                       u, v, (long long)w, (long long)old, (long long)nd);
                continue;
            }
            const char *result = (r.state[v] == ST_UNSEEN) ? "insert" : "decrease";
            if (old == DIST_INF)
                printf("{\"ev\":\"scan\",\"u\":%d,\"v\":%d,\"w\":%lld,\"old\":null,\"new\":%lld,\"result\":\"%s\"}\n",
                       u, v, (long long)w, (long long)nd, result);
            else
                printf("{\"ev\":\"scan\",\"u\":%d,\"v\":%d,\"w\":%lld,\"old\":%lld,\"new\":%lld,\"result\":\"%s\"}\n",
                       u, v, (long long)w, (long long)old, (long long)nd, result);
            r.dist[v] = nd;
            r.prev[v] = u;
            if (r.state[v] == ST_UNSEEN) {
                r.state[v] = ST_IN_HEAP;
                if (g_detail) printf("{\"ev\":\"op\",\"op\":\"insert\",\"v\":%d,\"key\":%lld}\n", v, (long long)nd);
                any_insert(&h, v, nd);
                printf("{\"ev\":\"insert\",\"v\":%d,\"key\":%lld}\n", v, (long long)nd);
            } else {
                if (g_detail)
                    printf("{\"ev\":\"op\",\"op\":\"decrease\",\"v\":%d,\"old\":%lld,\"new\":%lld}\n", v, (long long)old, (long long)nd);
                any_decrease(&h, v, nd);
                printf("{\"ev\":\"decrease\",\"v\":%d,\"old\":%lld,\"new\":%lld}\n", v, (long long)old, (long long)nd);
            }
            print_snapshot("snapshot", &h, &r, n);
        }
    }

    /* Bước 5: tháo hàm nhận sự kiện, in kết quả cuối và các bộ đếm. */
    g_heap_event = NULL;
    printf("{\"ev\":\"done\",\"dist\":");
    print_dist(r.dist, n);
    printf(",\"prev\":[");
    for (int32_t v = 0; v < n; v++) printf("%s%d", v ? "," : "", r.prev[v]);
    printf("],\"ops\":{\"insert\":%llu,\"extract\":%llu,\"decrease\":%llu,\"compare\":%llu,\"move\":%llu,"
           "\"link\":%llu,\"cut\":%llu,\"cascade\":%llu}}\n",
           (unsigned long long)st.n_insert, (unsigned long long)st.n_extract, (unsigned long long)st.n_decrease,
           (unsigned long long)st.n_compare, (unsigned long long)st.n_move, (unsigned long long)st.n_link,
           (unsigned long long)st.n_cut, (unsigned long long)st.n_cascade);
    fflush(stdout);

    sssp_free(&r);
    any_free(&h);
    graph_free(g);
    return 0;
}
