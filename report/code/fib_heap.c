// ======================================================================================
// core/data_structures/fib_heap.c — Cài đặt Fibonacci Heap dùng con trỏ (mô tả ở fib_heap.h).
//
// Tài liệu gốc: Cormen, Leiserson, Rivest, Stein — "Introduction to Algorithms", chương 19.
// Thứ tự các hàm trong file này GIỐNG HỆT fib_heap_pool.c để dễ đặt hai bản cạnh nhau so sánh.
//
// Bộ đếm cập nhật trong file này:
//   n_compare   mỗi lần so sánh hai khóa;        n_link      mỗi lần ghép hai cây cùng bậc;
//   n_root_scan số gốc duyệt trong consolidate;  n_cut       số lần cắt do decrease-key;
//   n_cascade   số lần cắt dây chuyền.
// ======================================================================================
#include "fib_heap.h"

#include <stdlib.h>   // free
#include <string.h>   // memset

// Bậc tối đa của một nút. Một cây có gốc bậc k chứa ít nhất F(k+2) >= phi^k nút (F là dãy
// Fibonacci, phi ~ 1,618 — đây là lý do cấu trúc mang tên Fibonacci). Với n < 2^32 nút thì
// bậc <= log_phi(2^32) ~ 46 < 64, nên bảng A[64] trong consolidate luôn đủ chỗ.
#define MAX_DEG 64

// --------------------------------------------------------------------------------------
// Hai thao tác cơ bản trên danh sách vòng hai chiều
// --------------------------------------------------------------------------------------

// list_insert — chèn nút x vào ngay BÊN PHẢI nút a. O(1).
//   a : một nút đang nằm trong danh sách vòng (danh sách gốc hoặc danh sách con);
//   x : nút cần chèn (trước đó x không thuộc danh sách nào, hoặc đứng một mình).
// Trước:  a <-> b        Sau:  a <-> x <-> b      (b là nút đứng bên phải a lúc đầu)
static void list_insert(fib_node_t *a, fib_node_t *x) {
    x->left = a;               // x nhận a làm hàng xóm trái
    x->right = a->right;       // x nhận b làm hàng xóm phải
    a->right->left = x;        // b nhận x làm hàng xóm trái
    a->right = x;              // a nhận x làm hàng xóm phải
}

// list_remove — gỡ nút x khỏi danh sách vòng đang chứa nó. O(1).
// Trước:  p <-> x <-> q      Sau:  p <-> q,  và x thành một vòng chỉ có chính nó (x <-> x).
static void list_remove(fib_node_t *x) {
    x->left->right = x->right;     // p trỏ phải sang q
    x->right->left = x->left;      // q trỏ trái sang p
    x->left = x;                   // x tự thành vòng một phần tử, để lần chèn sau không dính nút cũ
    x->right = x;
}

// --------------------------------------------------------------------------------------
// Khởi tạo / giải phóng
// --------------------------------------------------------------------------------------

void fh_init(fib_heap_t *h, int32_t n, op_stats_t *st) {
    h->min = NULL;                                // heap rỗng
    h->size = 0;
    h->peak_size = 0;
    h->cap = n;
    h->st = st;
    // node_of cấp bằng calloc để mọi phần tử bắt đầu là NULL ("chưa ở trong heap").
    h->node_of = core_calloc((size_t)(n > 0 ? n : 1), sizeof(fib_node_t *), "fib heap: node_of[]");
    // scratch không cần xóa về 0: consolidate luôn ghi trước khi đọc.
    h->scratch = core_alloc((size_t)(n > 0 ? n : 1) * sizeof(fib_node_t *), "fib heap: scratch[]");
}

// fh_free — các nút còn lại được tìm qua node_of[] (không cần duyệt cây, nên không cần đệ quy).
void fh_free(fib_heap_t *h) {
    for (int32_t v = 0; v < h->cap; v++)
        if (h->node_of[v] != NULL)
            free(h->node_of[v]);
    free(h->node_of);
    free(h->scratch);
    h->node_of = NULL;
    h->scratch = NULL;
    h->min = NULL;
    h->size = 0;
}

int fh_empty(const fib_heap_t *h) {
    return h->size == 0;
}

// --------------------------------------------------------------------------------------
// insert — O(1)
// --------------------------------------------------------------------------------------
// Chỉ tạo một cây MỘT NÚT rồi thả vào danh sách gốc, không sắp xếp hay ghép gì cả.
// TẠI SAO "lười": việc dọn dẹp để dành cho extract-min. Nếu chèn nhiều lần rồi mới lấy ra,
// chi phí dọn dẹp được chia đều cho các lần chèn (phân tích khấu hao).
void fh_insert(fib_heap_t *h, int32_t v, dist_t key) {
    if (h->node_of[v] != NULL)
        core_fail("fh_insert: dinh %d da co trong heap", v);
    h->st->n_insert++;

    // Bước 1: tạo nút mới cho đỉnh v; nút chưa có cha, chưa có con, chưa bị đánh dấu.
    fib_node_t *x = core_alloc(sizeof(fib_node_t), "fib heap: nut");
    x->key = key;
    x->vertex = v;
    x->parent = NULL;
    x->child = NULL;
    x->degree = 0;
    x->mark = 0;
    x->left = x;                         // x tự tạo thành một danh sách vòng chỉ có chính nó
    x->right = x;
    h->node_of[v] = x;                   // ghi lại để decrease-key tìm được nút của v

    // Bước 2: thêm x vào danh sách gốc.
    if (h->min == NULL) {
        h->min = x;                      // heap đang rỗng: x là gốc duy nhất, cũng là min
    } else {
        list_insert(h->min, x);          // chèn cạnh min (vị trí nào trong vòng cũng được)
        h->st->n_compare++;
        if (x->key < h->min->key)        // Bước 3: khóa mới nhỏ hơn min cũ thì x là min mới
            h->min = x;
    }
    h->size++;
    if (h->size > h->peak_size)          // ghi nhận số nút lớn nhất cùng lúc (cho số liệu bộ nhớ)
        h->peak_size = h->size;
}

// --------------------------------------------------------------------------------------
// link / consolidate — ghép các cây cùng bậc (chỉ được gọi bên trong extract-min)
// --------------------------------------------------------------------------------------

// link_trees — biến cây có gốc y thành CON của gốc x.
//   y, x : hai gốc CÙNG BẬC, và key(x) <= key(y) (để giữ tính chất heap: cha <= con).
// Cây kết quả có gốc x với bậc tăng thêm 1.
// Không cần gỡ y khỏi danh sách gốc ở đây, vì consolidate sẽ dựng lại toàn bộ danh sách gốc.
static void link_trees(fib_heap_t *h, fib_node_t *y, fib_node_t *x) {
    y->parent = x;                       // y nhận x làm cha
    if (x->child == NULL) {              // x chưa có con: y là con duy nhất, tự thành vòng một nút
        x->child = y;
        y->left = y;
        y->right = y;
    } else {
        list_insert(x->child, y);        // x đã có con: chèn y vào vòng các con
    }
    x->degree++;
    y->mark = 0;                         // TẠI SAO xóa dấu: y vừa có cha mới, chưa mất con nào kể từ lúc này
    h->st->n_link++;
    if (g_heap_event != NULL)            // báo sự kiện "ghép y vào dưới x" cho chương trình minh họa
        g_heap_event("link", x->vertex, y->vertex);
}

// consolidate — ghép các gốc cùng bậc cho tới khi MỌI GỐC CÓ BẬC KHÁC NHAU, rồi tìm lại min.
//
// TẠI SAO cần: insert và decrease-key liên tục thêm gốc; không dọn thì danh sách gốc dài mãi và
// extract-min sau phải duyệt rất nhiều gốc. Sau khi dọn, mỗi bậc còn nhiều nhất một gốc nên chỉ
// còn tối đa MAX_DEG gốc (thực tế khoảng log n).
// CÁCH LÀM: bảng A[d] giữ gốc bậc d đã gặp. Xét lần lượt từng gốc x có bậc d:
//   - nếu A[d] trống: cất x vào A[d];
//   - nếu A[d] đã có gốc y: ghép hai cây (gốc khóa nhỏ hơn làm cha) được một cây bậc d+1,
//     xóa A[d], rồi thử tiếp với ô A[d+1]... cho tới khi gặp ô trống.
static void consolidate(fib_heap_t *h) {
    // Bước 1: CHÉP danh sách gốc ra mảng scratch rồi mới xử lý.
    // TẠI SAO phải chép: trong lúc ghép, nhiều gốc trở thành con nên danh sách gốc bị thay đổi;
    // nếu vừa duyệt vừa sửa danh sách thì con trỏ duyệt có thể trỏ vào nút đã bị ghép đi.
    int32_t cnt = 0;
    fib_node_t *x = h->min;
    do {                                       // đi một vòng danh sách gốc, bắt đầu và kết thúc ở min
        h->scratch[cnt++] = x;
        x = x->right;
    } while (x != h->min);
    h->st->n_root_scan += (uint64_t)cnt;

    // Bước 2: bảng A[0..MAX_DEG-1], ban đầu mọi ô trống (NULL).
    fib_node_t *A[MAX_DEG];
    memset(A, 0, sizeof(A));

    // Bước 3: lần lượt đưa từng gốc vào bảng, ghép khi trùng bậc.
    for (int32_t i = 0; i < cnt; i++) {
        x = h->scratch[i];
        int d = x->degree;
        while (A[d] != NULL) {                 // đã có gốc khác cùng bậc d
            fib_node_t *y = A[d];
            h->st->n_compare++;
            if (y->key < x->key) {             // đổi tên để x luôn là gốc có khóa NHỎ HƠN (sẽ làm cha)
                fib_node_t *t = x; x = y; y = t;
            }
            link_trees(h, y, x);               // y thành con của x; x giờ có bậc d+1
            A[d] = NULL;                       // ô bậc d trống trở lại
            d++;                               // thử tiếp với bậc mới của x
            if (d >= MAX_DEG)                  // không thể xảy ra nếu cài đặt đúng (xem MAX_DEG)
                core_fail("fh consolidate: bac vuot qua %d", MAX_DEG);
        }
        A[d] = x;                              // cất x vào ô trống của bậc d
    }

    // Bước 4: dựng lại danh sách gốc từ các ô khác NULL của bảng A, đồng thời tìm min.
    h->min = NULL;
    for (int d = 0; d < MAX_DEG; d++) {
        fib_node_t *r = A[d];
        if (r == NULL) continue;
        r->left = r;                           // tách r thành vòng một nút trước khi chèn
        r->right = r;
        if (h->min == NULL) {
            h->min = r;                        // gốc đầu tiên tìm thấy
        } else {
            list_insert(h->min, r);
            h->st->n_compare++;
            if (r->key < h->min->key) h->min = r;
        }
    }
}

// --------------------------------------------------------------------------------------
// extract-min — O(log n) khấu hao
// --------------------------------------------------------------------------------------
int32_t fh_extract_min(fib_heap_t *h, dist_t *key_out) {
    fib_node_t *z = h->min;                    // nút cần lấy ra
    if (z == NULL)
        core_fail("fh_extract_min: heap rong");
    h->st->n_extract++;

    // Bước 1: chuyển MỌI CON của z lên danh sách gốc (z sắp bị xóa nên các con thành gốc).
    // Lặp đúng z->degree lần và lưu `next` TRƯỚC khi chèn, vì list_insert ghi đè c->right.
    fib_node_t *c = z->child;
    for (int i = 0, d = z->degree; i < d; i++) {
        fib_node_t *next = c->right;
        c->parent = NULL;                      // c không còn cha
        c->mark = 0;                           // gốc thì không cần dấu
        list_insert(z, c);                     // chèn cạnh z trong danh sách gốc
        if (g_heap_event != NULL)              // báo "con c của z vừa được đưa lên danh sách gốc"
            g_heap_event("promote", c->vertex, z->vertex);
        c = next;
    }
    z->child = NULL;
    z->degree = 0;

    // Bước 2: gỡ z khỏi danh sách gốc.
    if (z->right == z) {                       // z là nút duy nhất còn lại: heap rỗng sau khi lấy
        h->min = NULL;
        if (g_heap_event != NULL)              // báo "z đã được gỡ khỏi danh sách gốc"
            g_heap_event("remove", z->vertex, -1);
    } else {
        fib_node_t *start = z->right;          // một gốc khác z, để danh sách gốc còn điểm bắt đầu
        list_remove(z);
        h->min = start;                        // tạm trỏ vào một gốc bất kỳ (chưa chắc nhỏ nhất)
        if (g_heap_event != NULL)              // báo "z đã được gỡ khỏi danh sách gốc"
            g_heap_event("remove", z->vertex, -1);
        consolidate(h);                        // Bước 3: ghép cây cùng bậc và tìm min thật sự
    }

    // Bước 4: trả kết quả, xóa dấu vết của z rồi giải phóng nút.
    int32_t v = z->vertex;
    if (key_out != NULL) *key_out = z->key;
    h->node_of[v] = NULL;                      // v không còn ở trong heap
    h->size--;
    free(z);
    return v;
}

// --------------------------------------------------------------------------------------
// decrease-key — O(1) khấu hao
// --------------------------------------------------------------------------------------

// cut — cắt nút x khỏi danh sách con của cha y và đưa x lên danh sách gốc.
//   x : nút bị cắt;  y : cha của x;
//   cascading : 1 nếu đây là lần cắt dây chuyền, 0 nếu là lần cắt đầu tiên do decrease-key
//               (chỉ ảnh hưởng tới việc đếm và báo sự kiện, cách cắt giống nhau).
static void cut(fib_heap_t *h, fib_node_t *x, fib_node_t *y, int cascading) {
    if (x->right == x) {                       // x là con duy nhất của y: y hết con
        y->child = NULL;
    } else {
        if (y->child == x) y->child = x->right;    // y->child không được trỏ vào nút sắp bị gỡ
        list_remove(x);
    }
    y->degree--;
    x->parent = NULL;
    x->mark = 0;                               // x thành gốc: gốc không có dấu
    list_insert(h->min, x);                    // đưa x vào danh sách gốc
    if (cascading) h->st->n_cascade++; else h->st->n_cut++;
    if (g_heap_event != NULL)
        g_heap_event(cascading ? "cascade" : "cut", x->vertex, y->vertex);
}

// cascading_cut — xử lý nút y vừa MẤT một con, theo quy tắc đánh dấu:
//   - y là gốc            : không làm gì;
//   - y chưa có dấu       : đánh dấu y (ghi nhận "y đã mất 1 con") rồi dừng;
//   - y đã có dấu từ trước: đây là con thứ HAI y mất -> cắt luôn y khỏi cha z, rồi xét tiếp z
//                           (vì z vừa mất con y).
//   y : nút vừa mất một con.
// TẠI SAO cần quy tắc này: nếu một nút được mất con tùy ý, cây có thể thành "cái cột" rất cao
// mà ít nút, phá vỡ tính chất "cây bậc k có >= F(k+2) nút", và bậc không còn là O(log n) nữa.
// Giới hạn "mỗi nút mất tối đa 1 con, mất con thứ hai thì bị cắt" giữ được tính chất đó.
// Viết bằng VÒNG LẶP (không đệ quy) vì chuỗi cắt dây chuyền có thể dài.
static void cascading_cut(fib_heap_t *h, fib_node_t *y) {
    for (;;) {
        fib_node_t *z = y->parent;
        if (z == NULL) return;                 // y là gốc
        if (!y->mark) {                        // lần đầu y mất con: chỉ đánh dấu
            y->mark = 1;
            if (g_heap_event != NULL) g_heap_event("mark", y->vertex, -1);
            return;
        }
        cut(h, y, z, 1);                       // y mất con thứ hai: cắt y (cắt dây chuyền)
        y = z;                                 // z vừa mất con y: lặp lại với z
    }
}

// decrease-key: giảm khóa; nếu nút trở nên nhỏ hơn cha thì cắt nó lên danh sách gốc (thay vì
// đẩy lên từng tầng như Binary Heap) rồi xử lý cắt dây chuyền ở cha.
void fh_decrease_key(fib_heap_t *h, int32_t v, dist_t new_key) {
    fib_node_t *x = h->node_of[v];             // nút của đỉnh v, tìm trong O(1)
    if (x == NULL || new_key > x->key)
        core_fail("fh_decrease_key: dinh %d khong o trong heap hoac khoa moi lon hon khoa cu", v);
    h->st->n_decrease++;
    x->key = new_key;                          // Bước 1: gán khóa mới
    if (g_heap_event != NULL)                  // báo "khóa của v vừa được giảm"
        g_heap_event("key", v, -1);
    fib_node_t *y = x->parent;
    h->st->n_compare++;
    if (y != NULL && x->key < y->key) {        // Bước 2: x không phải gốc và nay nhỏ hơn cha: vi phạm
        cut(h, x, y, 0);                       //   cắt x khỏi cha, đưa lên danh sách gốc
        cascading_cut(h, y);                   //   cha y vừa mất con: áp dụng quy tắc đánh dấu
    }
    h->st->n_compare++;
    if (x->key < h->min->key) h->min = x;      // Bước 3: x có thể trở thành phần tử nhỏ nhất
}

// --------------------------------------------------------------------------------------
// Giao diện đọc trạng thái
// --------------------------------------------------------------------------------------

int32_t fh_size(const fib_heap_t *h) {
    return h->size;
}

int32_t fh_min_vertex(const fib_heap_t *h) {
    return h->min != NULL ? h->min->vertex : -1;
}

// Đổi các con trỏ của nút thành số hiệu đỉnh (con trỏ NULL thành -1).
void fh_get_node(const fib_heap_t *h, int32_t v, fib_node_view_t *out) {
    const fib_node_t *x = h->node_of[v];
    if (x == NULL)
        core_fail("fh_get_node: dinh %d khong o trong heap", v);
    out->key = x->key;
    out->parent = x->parent != NULL ? x->parent->vertex : -1;
    out->child = x->child != NULL ? x->child->vertex : -1;
    out->left = x->left->vertex;               // left/right không bao giờ NULL (vòng ít nhất có chính x)
    out->right = x->right->vertex;
    out->degree = x->degree;
    out->mark = x->mark;
}

size_t fh_peak_bytes(const fib_heap_t *h) {
    return (size_t)h->cap * 2 * sizeof(fib_node_t *) + (size_t)h->peak_size * sizeof(fib_node_t);
}
