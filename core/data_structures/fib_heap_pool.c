// ======================================================================================
// core/data_structures/fib_heap_pool.c — Fibonacci Heap dùng chỉ số 32 bit (mô tả ở
// fib_heap_pool.h).
//
// Thuật toán và thứ tự các hàm GIỐNG HỆT fib_heap.c; mỗi bước dưới đây được đánh số như bên đó.
// Quy tắc đổi từ bản con trỏ sang bản này:
//     con trỏ x          ->  chỉ số x (cũng là số hiệu đỉnh)
//     x->key             ->  N[x].key          (N là viết tắt của h->nodes)
//     NULL               ->  FHP_NIL (= -1)
//     malloc / free nút  ->  không cần: nút của đỉnh v luôn nằm sẵn ở N[v]
// ======================================================================================
#include "fib_heap_pool.h"

#include <stdlib.h>   // free

// Bậc tối đa của một nút (giải thích ở fib_heap.c).
#define MAX_DEG 64

// --------------------------------------------------------------------------------------
// Hai thao tác cơ bản trên danh sách vòng hai chiều
// --------------------------------------------------------------------------------------

// list_insert — chèn nút x vào ngay BÊN PHẢI nút a. O(1).
//   N : mảng nút;  a : nút đang ở trong một danh sách vòng;  x : nút cần chèn.
// Trước:  a <-> b        Sau:  a <-> x <-> b
static void list_insert(fib_pool_node_t *N, int32_t a, int32_t x) {
    N[x].left = a;                 // x nhận a làm hàng xóm trái
    N[x].right = N[a].right;       // x nhận b làm hàng xóm phải
    N[N[a].right].left = x;        // b nhận x làm hàng xóm trái
    N[a].right = x;                // a nhận x làm hàng xóm phải
}

// list_remove — gỡ nút x khỏi danh sách vòng đang chứa nó; x thành vòng một phần tử. O(1).
static void list_remove(fib_pool_node_t *N, int32_t x) {
    N[N[x].left].right = N[x].right;
    N[N[x].right].left = N[x].left;
    N[x].left = x;
    N[x].right = x;
}

// --------------------------------------------------------------------------------------
// Khởi tạo / giải phóng
// --------------------------------------------------------------------------------------

// fhp_init — cấp sẵn n nút và mảng tạm.
// TẠI SAO không ghi giá trị ban đầu cho các nút: mỗi nút được điền đầy đủ lúc insert, nên khỏi
// phải lướt qua 32n byte ngay từ đầu. Hệ quả: chỉ được đọc nodes[v] khi v đang ở trong heap.
void fhp_init(fib_heap_pool_t *h, int32_t n, op_stats_t *st) {
    h->min = FHP_NIL;                                             // heap rỗng
    h->size = 0;
    h->cap = n;
    h->st = st;
    h->nodes = core_alloc((size_t)(n > 0 ? n : 1) * sizeof(fib_pool_node_t), "fib pool: nodes[]");
    h->scratch = core_alloc((size_t)(n > 0 ? n : 1) * sizeof(int32_t), "fib pool: scratch[]");
}

// fhp_free — chỉ có hai mảng cần trả lại (không có nút cấp riêng).
void fhp_free(fib_heap_pool_t *h) {
    free(h->nodes);
    free(h->scratch);
    h->nodes = NULL;
    h->scratch = NULL;
    h->min = FHP_NIL;
    h->size = 0;
}

int fhp_empty(const fib_heap_pool_t *h) {
    return h->size == 0;
}

// --------------------------------------------------------------------------------------
// insert — O(1): điền nút v thành một cây một nút, thả vào danh sách gốc (xem fib_heap.c)
// --------------------------------------------------------------------------------------
void fhp_insert(fib_heap_pool_t *h, int32_t v, dist_t key) {
    fib_pool_node_t *N = h->nodes;        // viết tắt cho gọn
    h->st->n_insert++;

    // Bước 1: điền nút v (nút nằm sẵn ở N[v], không cần cấp phát).
    N[v].key = key;
    N[v].parent = FHP_NIL;
    N[v].child = FHP_NIL;
    N[v].degree = 0;
    N[v].mark = 0;
    N[v].left = v;                        // v tự tạo thành một danh sách vòng chỉ có chính nó
    N[v].right = v;

    // Bước 2: thêm v vào danh sách gốc.
    if (h->min == FHP_NIL) {
        h->min = v;                       // heap đang rỗng: v là gốc duy nhất
    } else {
        list_insert(N, h->min, v);
        h->st->n_compare++;
        if (key < N[h->min].key)          // Bước 3: cập nhật min
            h->min = v;
    }
    h->size++;
}

// --------------------------------------------------------------------------------------
// link / consolidate — ghép các cây cùng bậc (xem giải thích đầy đủ ở fib_heap.c)
// --------------------------------------------------------------------------------------

// link_trees — biến cây gốc y thành con của gốc x (hai gốc cùng bậc, key(x) <= key(y)).
static void link_trees(fib_heap_pool_t *h, int32_t y, int32_t x) {
    fib_pool_node_t *N = h->nodes;
    N[y].parent = x;                      // y nhận x làm cha
    if (N[x].child == FHP_NIL) {          // x chưa có con: y là con duy nhất
        N[x].child = y;
        N[y].left = y;
        N[y].right = y;
    } else {
        list_insert(N, N[x].child, y);    // chèn y vào vòng các con của x
    }
    N[x].degree++;
    N[y].mark = 0;                        // y vừa có cha mới: xóa dấu
    h->st->n_link++;
    if (g_heap_event != NULL)
        g_heap_event("link", x, y);       // ở bản này chỉ số nút chính là số hiệu đỉnh
}

// consolidate — ghép các gốc cùng bậc cho tới khi mọi gốc có bậc khác nhau, rồi tìm lại min.
static void consolidate(fib_heap_pool_t *h) {
    fib_pool_node_t *N = h->nodes;

    // Bước 1: chép danh sách gốc ra mảng scratch (vì danh sách gốc sẽ bị sửa trong lúc ghép).
    int32_t cnt = 0;
    int32_t x = h->min;
    do {
        h->scratch[cnt++] = x;
        x = N[x].right;
    } while (x != h->min);
    h->st->n_root_scan += (uint64_t)cnt;

    // Bước 2: bảng A[d] = gốc bậc d đã gặp; ban đầu mọi ô trống.
    int32_t A[MAX_DEG];
    for (int d = 0; d < MAX_DEG; d++) A[d] = FHP_NIL;

    // Bước 3: đưa từng gốc vào bảng, gặp ô đã có gốc cùng bậc thì ghép rồi thử bậc kế tiếp.
    for (int32_t i = 0; i < cnt; i++) {
        x = h->scratch[i];
        int d = N[x].degree;
        while (A[d] != FHP_NIL) {
            int32_t y = A[d];                          // y cùng bậc với x
            h->st->n_compare++;
            if (N[y].key < N[x].key) {                 // để x luôn là gốc khóa nhỏ hơn (làm cha)
                int32_t t = x; x = y; y = t;
            }
            link_trees(h, y, x);                       // x có bậc d+1
            A[d] = FHP_NIL;
            d++;
            if (d >= MAX_DEG)
                core_fail("fhp consolidate: bac vuot qua %d", MAX_DEG);
        }
        A[d] = x;
    }

    // Bước 4: dựng lại danh sách gốc từ bảng A và tìm min.
    h->min = FHP_NIL;
    for (int d = 0; d < MAX_DEG; d++) {
        int32_t r = A[d];
        if (r == FHP_NIL) continue;
        N[r].left = r;                                 // tách r thành vòng một nút trước khi chèn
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

// --------------------------------------------------------------------------------------
// extract-min — O(log n) khấu hao
// --------------------------------------------------------------------------------------
int32_t fhp_extract_min(fib_heap_pool_t *h, dist_t *key_out) {
    fib_pool_node_t *N = h->nodes;
    int32_t z = h->min;                                // nút cần lấy ra
    if (z == FHP_NIL)
        core_fail("fhp_extract_min: heap rong");
    h->st->n_extract++;

    // Bước 1: chuyển mọi con của z lên danh sách gốc; lưu `next` trước vì list_insert ghi đè right.
    int32_t c = N[z].child;
    for (int i = 0, d = N[z].degree; i < d; i++) {
        int32_t next = N[c].right;
        N[c].parent = FHP_NIL;
        N[c].mark = 0;
        list_insert(N, z, c);
        if (g_heap_event != NULL)                      // báo "con c của z vừa được đưa lên danh sách gốc"
            g_heap_event("promote", c, z);
        c = next;
    }
    N[z].child = FHP_NIL;
    N[z].degree = 0;

    // Bước 2: gỡ z khỏi danh sách gốc.
    if (N[z].right == z) {                             // z là nút duy nhất: heap rỗng sau khi lấy
        h->min = FHP_NIL;
        if (g_heap_event != NULL)                      // báo "z đã được gỡ khỏi danh sách gốc"
            g_heap_event("remove", z, -1);
    } else {
        int32_t start = N[z].right;
        list_remove(N, z);
        h->min = start;                                // tạm trỏ vào một gốc bất kỳ
        if (g_heap_event != NULL)                      // báo "z đã được gỡ khỏi danh sách gốc"
            g_heap_event("remove", z, -1);
        consolidate(h);                                // Bước 3: dọn dẹp và tìm min thật sự
    }

    // Bước 4: trả kết quả. Nút z nằm trong mảng nên không phải giải phóng.
    if (key_out != NULL) *key_out = N[z].key;
    h->size--;
    return z;
}

// --------------------------------------------------------------------------------------
// decrease-key — O(1) khấu hao (giải thích quy tắc cắt và đánh dấu ở fib_heap.c)
// --------------------------------------------------------------------------------------

// cut — cắt nút x khỏi cha y, đưa x lên danh sách gốc. cascading = 1 nếu là cắt dây chuyền.
static void cut(fib_heap_pool_t *h, int32_t x, int32_t y, int cascading) {
    fib_pool_node_t *N = h->nodes;
    if (N[x].right == x) {                             // x là con duy nhất của y
        N[y].child = FHP_NIL;
    } else {
        if (N[y].child == x) N[y].child = N[x].right;  // child của y không được trỏ vào nút bị gỡ
        list_remove(N, x);
    }
    N[y].degree--;
    N[x].parent = FHP_NIL;
    N[x].mark = 0;                                     // gốc không có dấu
    list_insert(N, h->min, x);                         // đưa x vào danh sách gốc
    if (cascading) h->st->n_cascade++; else h->st->n_cut++;
    if (g_heap_event != NULL)
        g_heap_event(cascading ? "cascade" : "cut", x, y);
}

// cascading_cut — y vừa mất một con: gốc thì thôi; chưa có dấu thì đánh dấu; đã có dấu thì cắt y
// khỏi cha và lặp lại với cha.
static void cascading_cut(fib_heap_pool_t *h, int32_t y) {
    fib_pool_node_t *N = h->nodes;
    for (;;) {
        int32_t z = N[y].parent;
        if (z == FHP_NIL) return;                      // y là gốc
        if (!N[y].mark) {
            N[y].mark = 1;
            if (g_heap_event != NULL) g_heap_event("mark", y, -1);
            return;
        }
        cut(h, y, z, 1);                               // y mất con thứ hai: cắt dây chuyền
        y = z;
    }
}

void fhp_decrease_key(fib_heap_pool_t *h, int32_t v, dist_t new_key) {
    fib_pool_node_t *N = h->nodes;
    if (new_key > N[v].key)
        core_fail("fhp_decrease_key: khoa moi cua dinh %d lon hon khoa cu", v);
    h->st->n_decrease++;
    N[v].key = new_key;                                // Bước 1: gán khóa mới
    if (g_heap_event != NULL)                          // báo "khóa của v vừa được giảm"
        g_heap_event("key", v, -1);
    int32_t y = N[v].parent;
    h->st->n_compare++;
    if (y != FHP_NIL && N[v].key < N[y].key) {         // Bước 2: nhỏ hơn cha -> cắt và xử lý dây chuyền
        cut(h, v, y, 0);
        cascading_cut(h, y);
    }
    h->st->n_compare++;
    if (N[v].key < N[h->min].key) h->min = v;          // Bước 3: cập nhật min
}

// --------------------------------------------------------------------------------------
// Giao diện đọc trạng thái
// --------------------------------------------------------------------------------------

int32_t fhp_size(const fib_heap_pool_t *h) {
    return h->size;
}

int32_t fhp_min_vertex(const fib_heap_pool_t *h) {
    return h->min;                                     // đã là số hiệu đỉnh, FHP_NIL = -1 nếu rỗng
}

// Ở bản này các liên kết đã là số hiệu đỉnh, chỉ cần chép sang fib_node_view_t.
void fhp_get_node(const fib_heap_pool_t *h, int32_t v, fib_node_view_t *out) {
    const fib_pool_node_t *x = &h->nodes[v];
    out->key = x->key;
    out->parent = x->parent;
    out->child = x->child;
    out->left = x->left;
    out->right = x->right;
    out->degree = x->degree;
    out->mark = x->mark;
}

size_t fhp_peak_bytes(const fib_heap_pool_t *h) {
    return (size_t)h->cap * (sizeof(fib_pool_node_t) + sizeof(int32_t));
}
