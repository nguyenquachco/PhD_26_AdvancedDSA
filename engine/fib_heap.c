/* ======================================================================================
 * fib_heap.c — Cài đặt Fibonacci Heap dùng con trỏ (xem mô tả cấu trúc trong fib_heap.h).
 *
 * Tài liệu gốc: Cormen, Leiserson, Rivest, Stein — "Introduction to Algorithms", chương 19.
 * Thứ tự hàm trong file này GIỐNG HỆT fib_heap_pool.c để dễ đặt hai bản cạnh nhau so sánh.
 *
 * Bộ đếm (OpStats):
 *   n_compare   mỗi lần so sánh hai khóa;       n_link      mỗi lần ghép hai cây cùng bậc;
 *   n_root_scan số gốc duyệt trong consolidate; n_cut       số lần cắt do decrease-key;
 *   n_cascade   số lần cắt dây chuyền.
 * ====================================================================================== */
#include "fib_heap.h"

#include <stdlib.h>
#include <string.h>

/* Bậc tối đa của một nút. Một cây bậc k có ít nhất F(k+2) >= phi^k nút (phi ~ 1,618), nên
 * với n < 2^32 nút thì bậc <= log_phi(2^32) ~ 46 < 64. Mảng A[64] trong consolidate đủ dùng. */
#define MAX_DEG 64

/* --------------------------------------------------------------------------------------
 * Thao tác trên danh sách vòng đôi
 * -------------------------------------------------------------------------------------- */

/* Chèn x vào ngay BÊN PHẢI a (a và x thuộc cùng danh sách vòng sau thao tác). O(1). */
static void list_insert(FibNode *a, FibNode *x) {
    x->left = a;
    x->right = a->right;
    a->right->left = x;
    a->right = x;
}

/* Gỡ x khỏi danh sách đang chứa nó; x trở thành danh sách vòng chỉ có một phần tử. O(1). */
static void list_remove(FibNode *x) {
    x->left->right = x->right;
    x->right->left = x->left;
    x->left = x;
    x->right = x;
}

/* --------------------------------------------------------------------------------------
 * Khởi tạo / giải phóng
 * -------------------------------------------------------------------------------------- */

void fh_init(FibHeap *h, int32_t n, OpStats *st) {
    h->min = NULL;
    h->size = 0;
    h->cap = n;
    h->st = st;
    h->node_of = xcalloc((size_t)(n > 0 ? n : 1), sizeof(FibNode *), "fib heap: node_of[]");
    h->scratch = xmalloc((size_t)(n > 0 ? n : 1) * sizeof(FibNode *), "fib heap: scratch[]");
    stats_alloc(st, (size_t)n * 2 * sizeof(FibNode *));
}

/* Giải phóng mọi nút còn lại. Dùng node_of[] để tìm nút (không cần duyệt cây -> không đệ quy). */
void fh_free(FibHeap *h) {
    for (int32_t v = 0; v < h->cap; v++)
        if (h->node_of[v]) {
            free(h->node_of[v]);
            stats_free(h->st, sizeof(FibNode));
        }
    stats_free(h->st, (size_t)h->cap * 2 * sizeof(FibNode *));
    free(h->node_of);
    free(h->scratch);
    h->node_of = NULL;
    h->scratch = NULL;
    h->min = NULL;
    h->size = 0;
}

int fh_empty(const FibHeap *h) {
    return h->size == 0;
}

/* --------------------------------------------------------------------------------------
 * insert — O(1)
 * -------------------------------------------------------------------------------------- */
/* Chỉ tạo một cây một nút và thêm vào danh sách gốc, KHÔNG sắp xếp hay ghép gì cả.
 * TẠI SAO "lười": việc dọn dẹp để sau (extract-min). Nếu ta chèn nhiều rồi mới lấy ra, chi
 * phí dọn dẹp được chia đều cho nhiều lần chèn (phân tích khấu hao). */
void fh_insert(FibHeap *h, int32_t v, dist_t key) {
    if (h->node_of[v] != NULL) {
        emit("ERROR", "fh_insert: dinh %d da co trong heap", v);
        exit(3);
    }
    h->st->n_insert++;
    FibNode *x = xmalloc(sizeof(FibNode), "fib heap: nut");      /* Bước 1: tạo nút */
    stats_alloc(h->st, sizeof(FibNode));
    x->key = key;
    x->vertex = v;
    x->parent = NULL;
    x->child = NULL;
    x->degree = 0;
    x->mark = 0;
    x->left = x;                                                  /* danh sách vòng chỉ có x */
    x->right = x;
    h->node_of[v] = x;

    if (h->min == NULL) {                                         /* Bước 2: thêm vào danh sách gốc */
        h->min = x;
    } else {
        list_insert(h->min, x);
        h->st->n_compare++;
        if (x->key < h->min->key) h->min = x;                     /* Bước 3: cập nhật con trỏ min */
    }
    h->size++;
}

/* --------------------------------------------------------------------------------------
 * link / consolidate — ghép các cây cùng bậc
 * -------------------------------------------------------------------------------------- */

/* link: biến cây gốc y thành CON của gốc x (yêu cầu key(x) <= key(y) để giữ tính chất heap).
 * Chỉ ghép hai cây CÙNG BẬC => cây kết quả có bậc tăng thêm 1.
 * y không cần gỡ khỏi danh sách gốc ở đây vì consolidate dựng lại toàn bộ danh sách gốc. */
static void link_trees(FibHeap *h, FibNode *y, FibNode *x) {
    y->parent = x;
    if (x->child == NULL) {
        x->child = y;
        y->left = y;
        y->right = y;
    } else {
        list_insert(x->child, y);
    }
    x->degree++;
    y->mark = 0;           /* TẠI SAO: y vừa có cha mới, chưa mất con nào kể từ bây giờ */
    h->st->n_link++;
    if (g_trace)
        trace_event("{\"ev\":\"link\",\"parent\":%d,\"child\":%d}", x->vertex, y->vertex);
}

/* consolidate: ghép các gốc cùng bậc cho tới khi mọi gốc có bậc khác nhau, rồi tìm lại min.
 *
 * TẠI SAO cần làm: nếu không dọn, danh sách gốc dài mãi và extract-min sẽ phải duyệt rất
 * nhiều gốc. Sau consolidate có tối đa MAX_DEG gốc (mỗi bậc nhiều nhất 1 gốc).
 * Cách làm: mảng A[d] giữ gốc bậc d đã gặp; gặp gốc x bậc d mà A[d] đã có y thì ghép
 * (gốc nhỏ hơn làm cha), được cây bậc d+1, lặp tiếp cho tới khi A[d] trống. */
static void consolidate(FibHeap *h) {
    /* Bước 1: CHÉP danh sách gốc ra mảng scratch rồi mới xử lý.
     * TẠI SAO chép: trong lúc ghép, các gốc bị chuyển thành con -> danh sách gốc thay đổi;
     * nếu vừa duyệt vừa sửa danh sách thì con trỏ duyệt có thể trỏ vào nút đã bị ghép đi. */
    int32_t cnt = 0;
    FibNode *x = h->min;
    do {
        h->scratch[cnt++] = x;
        x = x->right;
    } while (x != h->min);
    h->st->n_root_scan += (uint64_t)cnt;

    /* Bước 2: bảng A, ban đầu trống. */
    FibNode *A[MAX_DEG];
    memset(A, 0, sizeof(A));

    /* Bước 3: lần lượt đưa từng gốc vào bảng, ghép khi trùng bậc. */
    for (int32_t i = 0; i < cnt; i++) {
        x = h->scratch[i];
        int d = x->degree;
        while (A[d] != NULL) {
            FibNode *y = A[d];                         /* y cùng bậc với x */
            h->st->n_compare++;
            if (y->key < x->key) {                     /* đổi để x là gốc có khóa nhỏ hơn */
                FibNode *t = x; x = y; y = t;
            }
            link_trees(h, y, x);                       /* y làm con của x: x có bậc d+1 */
            A[d] = NULL;
            d++;
            if (d >= MAX_DEG) {
                emit("ERROR", "fh consolidate: bac vuot qua %d", MAX_DEG);
                exit(3);
            }
        }
        A[d] = x;
    }

    /* Bước 4: dựng lại danh sách gốc từ bảng A và tìm min. */
    h->min = NULL;
    for (int d = 0; d < MAX_DEG; d++) {
        FibNode *r = A[d];
        if (r == NULL) continue;
        r->left = r;                                   /* r bắt đầu một danh sách vòng mới */
        r->right = r;
        if (h->min == NULL) {
            h->min = r;
        } else {
            list_insert(h->min, r);
            h->st->n_compare++;
            if (r->key < h->min->key) h->min = r;
        }
    }
}

/* --------------------------------------------------------------------------------------
 * extract-min — O(log n) khấu hao
 * -------------------------------------------------------------------------------------- */
int32_t fh_extract_min(FibHeap *h, dist_t *key_out) {
    FibNode *z = h->min;
    if (z == NULL) {
        emit("ERROR", "fh_extract_min: heap rong");
        exit(3);
    }
    h->st->n_extract++;

    /* Bước 1: chuyển MỌI CON của z lên danh sách gốc.
     * Duyệt đúng z->degree lần và lưu `next` TRƯỚC khi chèn (vì chèn sẽ ghi đè c->right). */
    FibNode *c = z->child;
    for (int i = 0, d = z->degree; i < d; i++) {
        FibNode *next = c->right;
        c->parent = NULL;
        c->mark = 0;                                   /* gốc không cần đánh dấu */
        list_insert(z, c);
        c = next;
    }
    z->child = NULL;
    z->degree = 0;

    /* Bước 2: gỡ z khỏi danh sách gốc. */
    if (z->right == z) {                               /* z là nút duy nhất: heap rỗng sau khi lấy */
        h->min = NULL;
    } else {
        FibNode *start = z->right;
        list_remove(z);
        h->min = start;                                /* tạm trỏ vào một gốc hợp lệ */
        consolidate(h);                                /* Bước 3: dọn dẹp, tìm lại min thật sự */
    }

    /* Bước 4: trả kết quả và giải phóng nút z. */
    int32_t v = z->vertex;
    if (key_out) *key_out = z->key;
    h->node_of[v] = NULL;
    h->size--;
    free(z);
    stats_free(h->st, sizeof(FibNode));
    return v;
}

/* --------------------------------------------------------------------------------------
 * decrease-key — O(1) khấu hao
 * -------------------------------------------------------------------------------------- */

/* cut: cắt nút x khỏi danh sách con của cha y và đưa lên danh sách gốc.
 * `cascading` = 1 nếu đây là lần cắt dây chuyền (chỉ để đếm và ghi vết). */
static void cut(FibHeap *h, FibNode *x, FibNode *y, int cascading) {
    if (x->right == x) {                               /* x là con duy nhất của y */
        y->child = NULL;
    } else {
        if (y->child == x) y->child = x->right;        /* y->child không được trỏ vào nút bị cắt */
        list_remove(x);
    }
    y->degree--;
    x->parent = NULL;
    x->mark = 0;                                       /* nút gốc không có đánh dấu */
    list_insert(h->min, x);                            /* thêm vào danh sách gốc */
    if (cascading) h->st->n_cascade++; else h->st->n_cut++;
    if (g_trace)
        trace_event("{\"ev\":\"%s\",\"v\":%d,\"from\":%d}", cascading ? "cascade" : "cut", x->vertex, y->vertex);
}

/* cascading_cut: sau khi nút y MẤT một con, xử lý theo quy tắc đánh dấu.
 *   - y là gốc: không làm gì.
 *   - y chưa đánh dấu: đánh dấu (nay y đã mất 1 con).
 *   - y đã đánh dấu: y sắp mất con thứ HAI -> cắt luôn y khỏi cha rồi xét tiếp cha của y.
 * TẠI SAO cần quy tắc này: nếu cho phép nút mất nhiều con tùy ý, cây có thể thành "cái cột"
 * rất cao mà ít nút, phá bất đẳng thức "cây bậc k có >= F(k+2) nút" -> bậc không còn O(log n).
 * Giới hạn "mỗi nút mất tối đa 1 con trước khi bị cắt" giữ được bất đẳng thức đó.
 * Viết bằng VÒNG LẶP (không đệ quy) vì chuỗi cắt dây chuyền có thể dài. */
static void cascading_cut(FibHeap *h, FibNode *y) {
    for (;;) {
        FibNode *z = y->parent;
        if (z == NULL) return;                         /* y là gốc */
        if (!y->mark) {
            y->mark = 1;
            if (g_trace) trace_event("{\"ev\":\"mark\",\"v\":%d}", y->vertex);
            return;
        }
        cut(h, y, z, 1);                               /* y đã mất 1 con rồi, lần này là con thứ hai */
        y = z;                                         /* z vừa mất con y: xét tiếp z */
    }
}

void fh_decrease_key(FibHeap *h, int32_t v, dist_t new_key) {
    FibNode *x = h->node_of[v];
    if (x == NULL || new_key > x->key) {
        emit("ERROR", "fh_decrease_key: dinh %d khong o trong heap hoac khoa moi lon hon khoa cu", v);
        exit(3);
    }
    h->st->n_decrease++;
    x->key = new_key;                                  /* Bước 1: giảm khóa */
    FibNode *y = x->parent;
    h->st->n_compare++;
    if (y != NULL && x->key < y->key) {                /* Bước 2: vi phạm tính chất heap với cha? */
        cut(h, x, y, 0);                               /*   cắt x ra khỏi cha, đưa lên danh sách gốc */
        cascading_cut(h, y);                           /*   cha y mất con: xử lý dây chuyền */
    }
    h->st->n_compare++;
    if (x->key < h->min->key) h->min = x;              /* Bước 3: x có thể là khóa nhỏ nhất mới */
}

/* --------------------------------------------------------------------------------------
 * Kiểm tra và ghi vết
 * -------------------------------------------------------------------------------------- */

int fh_check(const FibHeap *h) {
    if (h->size == 0) return h->min == NULL ? 0 : 1;
    if (h->min == NULL) return 2;

    /* Duyệt toàn bộ rừng bằng ngăn xếp tự quản (không đệ quy). */
    FibNode **stack = xmalloc((size_t)h->size * sizeof(FibNode *), "fh_check stack");
    int32_t top = 0, seen = 0, err = 0;

    FibNode *r = h->min;                               /* các gốc */
    do {
        if (r->left->right != r || r->right->left != r) err = 3;
        if (r->parent != NULL) err = 4;
        if (r->key < h->min->key) err = 5;             /* min phải nhỏ nhất trong các gốc */
        if (top >= h->size) { err = 6; break; }
        stack[top++] = r;
        r = r->right;
    } while (r != h->min && !err);

    while (top > 0 && !err) {
        FibNode *x = stack[--top];
        seen++;
        if (h->node_of[x->vertex] != x) { err = 7; break; }
        int cnt = 0;
        if (x->child) {
            FibNode *c = x->child;
            do {
                if (c->parent != x) err = 8;
                if (c->key < x->key) err = 9;          /* tính chất heap */
                if (c->left->right != c || c->right->left != c) err = 10;
                cnt++;
                if (top >= h->size) { err = 6; break; }
                stack[top++] = c;
                c = c->right;
            } while (c != x->child && !err);
        }
        if (!err && cnt != x->degree) err = 11;        /* degree = số con thực tế */
    }
    if (!err && seen != h->size) err = 12;             /* tổng số nút = size */
    free(stack);
    return err;
}

/* In một cây dạng JSON (đệ quy: chỉ dùng cho đồ thị nhỏ khi trace). */
static void snapshot_tree(const FibNode *x, FILE *f) {
    fprintf(f, "{\"v\":%d,\"key\":%lld,\"mark\":%d,\"children\":[", x->vertex, (long long)x->key, x->mark);
    if (x->child) {
        const FibNode *c = x->child;
        do {
            if (c != x->child) fputc(',', f);
            snapshot_tree(c, f);
            c = c->right;
        } while (c != x->child);
    }
    fprintf(f, "]}");
}

void fh_snapshot_json(const FibHeap *h, FILE *f) {
    fprintf(f, "{\"type\":\"fib\",\"min\":%d,\"roots\":[", h->min ? h->min->vertex : -1);
    if (h->min) {
        const FibNode *r = h->min;
        do {
            if (r != h->min) fputc(',', f);
            snapshot_tree(r, f);
            r = r->right;
        } while (r != h->min);
    }
    fprintf(f, "]}");
}
