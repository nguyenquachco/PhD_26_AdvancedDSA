/* ======================================================================================
 * fib_heap_pool.c — Fibonacci Heap dùng chỉ số 32-bit (xem mô tả trong fib_heap_pool.h).
 *
 * File này được viết để ĐỐI CHIẾU từng dòng với fib_heap.c: cùng thứ tự hàm, cùng tên biến,
 * cùng chú thích. Quy tắc đổi từ bản con trỏ sang bản này:
 *      x->left          ->  N[x].left        (N là mảng nodes, x là chỉ số)
 *      NULL             ->  FHP_NIL
 *      malloc/free nút  ->  bỏ (nút đã nằm sẵn trong mảng nodes)
 *      node_of[v]       ->  chỉ số v (không cần mảng)
 * Vì nút của đỉnh v LUÔN là nodes[v] nên không cần trường `vertex`.
 * ====================================================================================== */
#include "fib_heap_pool.h"

#include <stdlib.h>
#include <string.h>

/* Bậc tối đa: giống fib_heap.c (cây bậc k có >= F(k+2) >= phi^k nút => bậc < 64). */
#define MAX_DEG 64

/* --------------------------------------------------------------------------------------
 * Thao tác trên danh sách vòng đôi (N = mảng nút; a, x = chỉ số nút)
 * -------------------------------------------------------------------------------------- */

/* Chèn x vào ngay BÊN PHẢI a. O(1). */
static void list_insert(FibPoolNode *N, int32_t a, int32_t x) {
    N[x].left = a;
    N[x].right = N[a].right;
    N[N[a].right].left = x;
    N[a].right = x;
}

/* Gỡ x khỏi danh sách đang chứa nó; x trở thành danh sách vòng một phần tử. O(1). */
static void list_remove(FibPoolNode *N, int32_t x) {
    N[N[x].left].right = N[x].right;
    N[N[x].right].left = N[x].left;
    N[x].left = x;
    N[x].right = x;
}

/* --------------------------------------------------------------------------------------
 * Khởi tạo / giải phóng
 * -------------------------------------------------------------------------------------- */

/* TẠI SAO không khởi tạo mảng nodes ở đây: mỗi nút được ghi đầy đủ khi insert, nên không
 * cần lướt qua 32n byte trước. Hệ quả: chỉ được dùng nodes[v] khi v đang ở trong heap. */
void fhp_init(FibHeapPool *h, int32_t n, OpStats *st) {
    h->min = FHP_NIL;
    h->size = 0;
    h->cap = n;
    h->st = st;
    h->nodes = xmalloc((size_t)(n > 0 ? n : 1) * sizeof(FibPoolNode), "fib pool: nodes[]");
    h->scratch = xmalloc((size_t)(n > 0 ? n : 1) * sizeof(int32_t), "fib pool: scratch[]");
    stats_alloc(st, (size_t)n * (sizeof(FibPoolNode) + sizeof(int32_t)));
}

void fhp_free(FibHeapPool *h) {
    stats_free(h->st, (size_t)h->cap * (sizeof(FibPoolNode) + sizeof(int32_t)));
    free(h->nodes);
    free(h->scratch);
    h->nodes = NULL;
    h->scratch = NULL;
    h->min = FHP_NIL;
    h->size = 0;
}

int fhp_empty(const FibHeapPool *h) {
    return h->size == 0;
}

/* --------------------------------------------------------------------------------------
 * insert — O(1)
 * -------------------------------------------------------------------------------------- */
/* Chỉ tạo một cây một nút và thêm vào danh sách gốc, KHÔNG sắp xếp hay ghép gì cả.
 * TẠI SAO "lười": việc dọn dẹp để sau (extract-min), chi phí chia đều cho nhiều lần chèn. */
void fhp_insert(FibHeapPool *h, int32_t v, dist_t key) {
    FibPoolNode *N = h->nodes;
    h->st->n_insert++;
    N[v].key = key;                                               /* Bước 1: điền nút v */
    N[v].parent = FHP_NIL;
    N[v].child = FHP_NIL;
    N[v].degree = 0;
    N[v].mark = 0;
    N[v].left = v;                                                /* danh sách vòng chỉ có v */
    N[v].right = v;

    if (h->min == FHP_NIL) {                                      /* Bước 2: thêm vào danh sách gốc */
        h->min = v;
    } else {
        list_insert(N, h->min, v);
        h->st->n_compare++;
        if (key < N[h->min].key) h->min = v;                      /* Bước 3: cập nhật con trỏ min */
    }
    h->size++;
}

/* --------------------------------------------------------------------------------------
 * link / consolidate — ghép các cây cùng bậc
 * -------------------------------------------------------------------------------------- */

/* link: biến cây gốc y thành CON của gốc x (yêu cầu key(x) <= key(y)).
 * Chỉ ghép hai cây CÙNG BẬC => cây kết quả có bậc tăng thêm 1.
 * y không cần gỡ khỏi danh sách gốc ở đây vì consolidate dựng lại toàn bộ danh sách gốc. */
static void link_trees(FibHeapPool *h, int32_t y, int32_t x) {
    FibPoolNode *N = h->nodes;
    N[y].parent = x;
    if (N[x].child == FHP_NIL) {
        N[x].child = y;
        N[y].left = y;
        N[y].right = y;
    } else {
        list_insert(N, N[x].child, y);
    }
    N[x].degree++;
    N[y].mark = 0;         /* TẠI SAO: y vừa có cha mới, chưa mất con nào kể từ bây giờ */
    h->st->n_link++;
    if (g_trace)
        trace_event("{\"ev\":\"link\",\"parent\":%d,\"child\":%d}", x, y);
}

/* consolidate: ghép các gốc cùng bậc cho tới khi mọi gốc có bậc khác nhau, rồi tìm lại min.
 * (Giải thích ý tưởng: xem fib_heap.c.) */
static void consolidate(FibHeapPool *h) {
    FibPoolNode *N = h->nodes;

    /* Bước 1: CHÉP danh sách gốc ra mảng scratch rồi mới xử lý.
     * TẠI SAO chép: trong lúc ghép, các gốc bị chuyển thành con -> danh sách gốc thay đổi;
     * nếu vừa duyệt vừa sửa thì con trỏ duyệt có thể trỏ vào nút đã bị ghép đi. */
    int32_t cnt = 0;
    int32_t x = h->min;
    do {
        h->scratch[cnt++] = x;
        x = N[x].right;
    } while (x != h->min);
    h->st->n_root_scan += (uint64_t)cnt;

    /* Bước 2: bảng A, ban đầu trống. */
    int32_t A[MAX_DEG];
    for (int d = 0; d < MAX_DEG; d++) A[d] = FHP_NIL;

    /* Bước 3: lần lượt đưa từng gốc vào bảng, ghép khi trùng bậc. */
    for (int32_t i = 0; i < cnt; i++) {
        x = h->scratch[i];
        int d = N[x].degree;
        while (A[d] != FHP_NIL) {
            int32_t y = A[d];                          /* y cùng bậc với x */
            h->st->n_compare++;
            if (N[y].key < N[x].key) {                 /* đổi để x là gốc có khóa nhỏ hơn */
                int32_t t = x; x = y; y = t;
            }
            link_trees(h, y, x);                       /* y làm con của x: x có bậc d+1 */
            A[d] = FHP_NIL;
            d++;
            if (d >= MAX_DEG) {
                emit("ERROR", "fhp consolidate: bac vuot qua %d", MAX_DEG);
                exit(3);
            }
        }
        A[d] = x;
    }

    /* Bước 4: dựng lại danh sách gốc từ bảng A và tìm min. */
    h->min = FHP_NIL;
    for (int d = 0; d < MAX_DEG; d++) {
        int32_t r = A[d];
        if (r == FHP_NIL) continue;
        N[r].left = r;                                 /* r bắt đầu một danh sách vòng mới */
        N[r].right = r;
        if (h->min == FHP_NIL) {
            h->min = r;
        } else {
            list_insert(N, h->min, r);
            h->st->n_compare++;
            if (N[r].key < N[h->min].key) h->min = r;
        }
    }
}

/* --------------------------------------------------------------------------------------
 * extract-min — O(log n) khấu hao
 * -------------------------------------------------------------------------------------- */
int32_t fhp_extract_min(FibHeapPool *h, dist_t *key_out) {
    FibPoolNode *N = h->nodes;
    int32_t z = h->min;
    if (z == FHP_NIL) {
        emit("ERROR", "fhp_extract_min: heap rong");
        exit(3);
    }
    h->st->n_extract++;

    /* Bước 1: chuyển MỌI CON của z lên danh sách gốc.
     * Duyệt đúng N[z].degree lần và lưu `next` TRƯỚC khi chèn (vì chèn sẽ ghi đè N[c].right). */
    int32_t c = N[z].child;
    for (int i = 0, d = N[z].degree; i < d; i++) {
        int32_t next = N[c].right;
        N[c].parent = FHP_NIL;
        N[c].mark = 0;                                 /* gốc không cần đánh dấu */
        list_insert(N, z, c);
        c = next;
    }
    N[z].child = FHP_NIL;
    N[z].degree = 0;

    /* Bước 2: gỡ z khỏi danh sách gốc. */
    if (N[z].right == z) {                             /* z là nút duy nhất: heap rỗng sau khi lấy */
        h->min = FHP_NIL;
    } else {
        int32_t start = N[z].right;
        list_remove(N, z);
        h->min = start;                                /* tạm trỏ vào một gốc hợp lệ */
        consolidate(h);                                /* Bước 3: dọn dẹp, tìm lại min thật sự */
    }

    /* Bước 4: trả kết quả (nút z nằm trong mảng nên không cần giải phóng). */
    if (key_out) *key_out = N[z].key;
    h->size--;
    return z;
}

/* --------------------------------------------------------------------------------------
 * decrease-key — O(1) khấu hao
 * -------------------------------------------------------------------------------------- */

/* cut: cắt nút x khỏi danh sách con của cha y và đưa lên danh sách gốc.
 * `cascading` = 1 nếu đây là lần cắt dây chuyền (chỉ để đếm và ghi vết). */
static void cut(FibHeapPool *h, int32_t x, int32_t y, int cascading) {
    FibPoolNode *N = h->nodes;
    if (N[x].right == x) {                             /* x là con duy nhất của y */
        N[y].child = FHP_NIL;
    } else {
        if (N[y].child == x) N[y].child = N[x].right;  /* child không được trỏ vào nút bị cắt */
        list_remove(N, x);
    }
    N[y].degree--;
    N[x].parent = FHP_NIL;
    N[x].mark = 0;                                     /* nút gốc không có đánh dấu */
    list_insert(N, h->min, x);                         /* thêm vào danh sách gốc */
    if (cascading) h->st->n_cascade++; else h->st->n_cut++;
    if (g_trace)
        trace_event("{\"ev\":\"%s\",\"v\":%d,\"from\":%d}", cascading ? "cascade" : "cut", x, y);
}

/* cascading_cut: sau khi nút y MẤT một con, xử lý theo quy tắc đánh dấu.
 *   - y là gốc: không làm gì.
 *   - y chưa đánh dấu: đánh dấu (nay y đã mất 1 con).
 *   - y đã đánh dấu: y sắp mất con thứ HAI -> cắt luôn y khỏi cha rồi xét tiếp cha của y.
 * TẠI SAO: mỗi nút chỉ được mất tối đa 1 con trước khi bị cắt, nhờ vậy cây bậc k vẫn có
 * >= F(k+2) nút và bậc tối đa giữ ở mức O(log n). Viết bằng vòng lặp (không đệ quy). */
static void cascading_cut(FibHeapPool *h, int32_t y) {
    FibPoolNode *N = h->nodes;
    for (;;) {
        int32_t z = N[y].parent;
        if (z == FHP_NIL) return;                      /* y là gốc */
        if (!N[y].mark) {
            N[y].mark = 1;
            if (g_trace) trace_event("{\"ev\":\"mark\",\"v\":%d}", y);
            return;
        }
        cut(h, y, z, 1);                               /* y đã mất 1 con rồi, lần này là con thứ hai */
        y = z;                                         /* z vừa mất con y: xét tiếp z */
    }
}

void fhp_decrease_key(FibHeapPool *h, int32_t v, dist_t new_key) {
    FibPoolNode *N = h->nodes;
    if (new_key > N[v].key) {
        emit("ERROR", "fhp_decrease_key: khoa moi cua dinh %d lon hon khoa cu", v);
        exit(3);
    }
    h->st->n_decrease++;
    N[v].key = new_key;                                /* Bước 1: giảm khóa */
    int32_t y = N[v].parent;
    h->st->n_compare++;
    if (y != FHP_NIL && N[v].key < N[y].key) {         /* Bước 2: vi phạm tính chất heap với cha? */
        cut(h, v, y, 0);                               /*   cắt v ra khỏi cha, đưa lên danh sách gốc */
        cascading_cut(h, y);                           /*   cha y mất con: xử lý dây chuyền */
    }
    h->st->n_compare++;
    if (N[v].key < N[h->min].key) h->min = v;          /* Bước 3: v có thể là khóa nhỏ nhất mới */
}

/* --------------------------------------------------------------------------------------
 * Kiểm tra và ghi vết
 * -------------------------------------------------------------------------------------- */

int fhp_check(const FibHeapPool *h) {
    const FibPoolNode *N = h->nodes;
    if (h->size == 0) return h->min == FHP_NIL ? 0 : 1;
    if (h->min == FHP_NIL) return 2;

    /* Duyệt toàn bộ rừng bằng ngăn xếp tự quản (không đệ quy). */
    int32_t *stack = xmalloc((size_t)h->size * sizeof(int32_t), "fhp_check stack");
    int32_t top = 0, seen = 0, err = 0;

    int32_t r = h->min;                                /* các gốc */
    do {
        if (N[N[r].left].right != r || N[N[r].right].left != r) err = 3;
        if (N[r].parent != FHP_NIL) err = 4;
        if (N[r].key < N[h->min].key) err = 5;         /* min phải nhỏ nhất trong các gốc */
        if (top >= h->size) { err = 6; break; }
        stack[top++] = r;
        r = N[r].right;
    } while (r != h->min && !err);

    while (top > 0 && !err) {
        int32_t x = stack[--top];
        seen++;
        int cnt = 0;
        if (N[x].child != FHP_NIL) {
            int32_t c = N[x].child;
            do {
                if (N[c].parent != x) err = 8;
                if (N[c].key < N[x].key) err = 9;      /* tính chất heap */
                if (N[N[c].left].right != c || N[N[c].right].left != c) err = 10;
                cnt++;
                if (top >= h->size) { err = 6; break; }
                stack[top++] = c;
                c = N[c].right;
            } while (c != N[x].child && !err);
        }
        if (!err && cnt != N[x].degree) err = 11;      /* degree = số con thực tế */
    }
    if (!err && seen != h->size) err = 12;             /* tổng số nút = size */
    free(stack);
    return err;
}

/* In một cây dạng JSON (đệ quy: chỉ dùng cho đồ thị nhỏ khi trace). */
static void snapshot_tree(const FibPoolNode *N, int32_t x, FILE *f) {
    fprintf(f, "{\"v\":%d,\"key\":%lld,\"mark\":%d,\"children\":[", x, (long long)N[x].key, N[x].mark);
    if (N[x].child != FHP_NIL) {
        int32_t c = N[x].child;
        do {
            if (c != N[x].child) fputc(',', f);
            snapshot_tree(N, c, f);
            c = N[c].right;
        } while (c != N[x].child);
    }
    fprintf(f, "]}");
}

void fhp_snapshot_json(const FibHeapPool *h, FILE *f) {
    fprintf(f, "{\"type\":\"fib\",\"min\":%d,\"roots\":[", h->min);
    if (h->min != FHP_NIL) {
        int32_t r = h->min;
        do {
            if (r != h->min) fputc(',', f);
            snapshot_tree(h->nodes, r, f);
            r = h->nodes[r].right;
        } while (r != h->min);
    }
    fprintf(f, "]}");
}
