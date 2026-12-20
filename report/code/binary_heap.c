/* ======================================================================================
 * binary_heap.c — Cài đặt Binary Heap (xem mô tả cấu trúc trong binary_heap.h).
 *
 * Tính chất heap (min-heap): khóa của mỗi nút <= khóa của các con nó.
 * Hệ quả: phần tử nhỏ nhất luôn nằm ở gốc a[0].
 *
 * Mọi thay đổi cấu trúc chỉ dùng MỘT thao tác nguyên tử là "đổi chỗ" (swap_items); hai hàm
 * sift_up / sift_down lặp lại phép đổi chỗ này để khôi phục tính chất heap.
 *
 * Bộ đếm (OpStats): n_compare đếm mỗi lần so sánh hai khóa, n_move đếm mỗi lần đổi chỗ.
 * ====================================================================================== */
#include "binary_heap.h"

#include <stdlib.h>

/* --------------------------------------------------------------------------------------
 * Hàm nội bộ
 * -------------------------------------------------------------------------------------- */

/* Đổi chỗ hai phần tử ở ô i và ô j, đồng thời cập nhật pos[] của cả hai đỉnh.
 * TẠI SAO phải cập nhật pos: pos[v] phải LUÔN đúng, nếu không decrease-key sẽ tìm sai chỗ. */
static void swap_items(BinaryHeap *h, int32_t i, int32_t j) {
    BHItem tmp = h->a[i];
    h->a[i] = h->a[j];
    h->a[j] = tmp;
    h->pos[h->a[i].v] = i;
    h->pos[h->a[j].v] = j;
    h->st->n_move++;
    if (g_trace)
        trace_event("{\"ev\":\"swap\",\"a\":%d,\"b\":%d}", h->a[i].v, h->a[j].v);
}

/* sift_up: đẩy phần tử ở ô i đi LÊN cho tới khi thỏa tính chất heap.
 *
 * Dùng khi khóa a[i] vừa bị GIẢM (sau insert hoặc decrease-key). Khi đó chỉ có thể xảy ra
 * vi phạm với CHA của i.
 * TẠI SAO các con của i không bị vi phạm: khóa của chúng vốn >= khóa CŨ của i, mà khóa cũ
 * >= khóa MỚI của i, nên chúng vẫn >= khóa mới.
 * Mỗi vòng lặp đi lên 1 tầng; cây có floor(log2 n) tầng nên tối đa floor(log2 n) vòng => O(log n). */
static void sift_up(BinaryHeap *h, int32_t i) {
    while (i > 0) {
        int32_t parent = (i - 1) / 2;
        h->st->n_compare++;
        if (h->a[i].key < h->a[parent].key) {   /* con nhỏ hơn cha: sai thứ tự */
            swap_items(h, i, parent);           /* đổi chỗ rồi tiếp tục kiểm tra với cha mới */
            i = parent;
        } else {
            break;                              /* đã đúng thứ tự: dừng */
        }
    }
}

/* sift_down: đẩy phần tử ở ô i đi XUỐNG cho tới khi thỏa tính chất heap.
 *
 * Dùng khi khóa a[i] có thể LỚN hơn các con (sau extract-min, phần tử cuối được đưa lên gốc).
 * Mỗi bước: chọn con có khóa NHỎ HƠN trong hai con; nếu nó nhỏ hơn a[i] thì đổi chỗ.
 * TẠI SAO phải chọn con nhỏ hơn: sau khi đổi chỗ, con đó trở thành cha của người con kia;
 * muốn tính chất heap đúng thì cha phải <= cả hai con, tức phải là con nhỏ hơn. */
static void sift_down(BinaryHeap *h, int32_t i) {
    for (;;) {
        int32_t left = 2 * i + 1, right = left + 1;
        if (left >= h->size) break;             /* i là lá (không có con): dừng */

        int32_t c = left;                       /* c = con nhỏ hơn */
        if (right < h->size) {
            h->st->n_compare++;
            if (h->a[right].key < h->a[left].key) c = right;
        }
        h->st->n_compare++;
        if (h->a[c].key < h->a[i].key) {        /* con nhỏ hơn cha: sai thứ tự */
            swap_items(h, i, c);
            i = c;
        } else {
            break;
        }
    }
}

/* --------------------------------------------------------------------------------------
 * Các hàm công khai
 * -------------------------------------------------------------------------------------- */

void bh_init(BinaryHeap *h, int32_t n, OpStats *st) {
    h->cap = n;
    h->size = 0;
    h->st = st;
    h->a = xmalloc((size_t)(n > 0 ? n : 1) * sizeof(BHItem), "binary heap: mang a[]");
    h->pos = xmalloc((size_t)(n > 0 ? n : 1) * sizeof(int32_t), "binary heap: mang pos[]");
    for (int32_t v = 0; v < n; v++) h->pos[v] = -1;      /* chưa đỉnh nào ở trong heap */
    stats_alloc(st, (size_t)n * (sizeof(BHItem) + sizeof(int32_t)));
}

void bh_free(BinaryHeap *h) {
    stats_free(h->st, (size_t)h->cap * (sizeof(BHItem) + sizeof(int32_t)));
    free(h->a);
    free(h->pos);
    h->a = NULL;
    h->pos = NULL;
}

int bh_empty(const BinaryHeap *h) {
    return h->size == 0;
}

/* insert: đặt phần tử mới ở CUỐI mảng (ô trống kế tiếp, vẫn giữ cây "gần đầy đủ") rồi sift_up. */
void bh_insert(BinaryHeap *h, int32_t v, dist_t key) {
    if (h->size >= h->cap || h->pos[v] != -1) {
        emit("ERROR", "bh_insert: heap day hoac dinh %d da co trong heap", v);
        exit(3);
    }
    h->st->n_insert++;
    int32_t i = h->size++;                  /* Bước 1: đặt ở ô cuối */
    h->a[i].key = key;
    h->a[i].v = v;
    h->pos[v] = i;
    sift_up(h, i);                          /* Bước 2: đẩy lên đúng chỗ */
}

/* extract-min: lấy gốc ra; để không tạo "lỗ hổng", lấy phần tử CUỐI đặt vào gốc rồi sift_down.
 * TẠI SAO lấy phần tử cuối: bỏ nó đi không làm hỏng hình dạng cây gần đầy đủ. */
int32_t bh_extract_min(BinaryHeap *h, dist_t *key_out) {
    if (h->size == 0) {
        emit("ERROR", "bh_extract_min: heap rong");
        exit(3);
    }
    h->st->n_extract++;
    BHItem top = h->a[0];                   /* Bước 1: nhớ phần tử nhỏ nhất (gốc) */
    h->pos[top.v] = -1;                     /* nó không còn ở trong heap */
    h->size--;
    if (h->size > 0) {                      /* Bước 2: đưa phần tử cuối lên gốc */
        h->a[0] = h->a[h->size];
        h->pos[h->a[0].v] = 0;
        sift_down(h, 0);                    /* Bước 3: đẩy xuống đúng chỗ (nếu size == 1 thì không cần) */
    }
    if (key_out) *key_out = top.key;
    return top.v;
}

/* decrease-key: giảm khóa rồi sift_up từ vị trí hiện tại của v (tra bằng pos[v]). */
void bh_decrease_key(BinaryHeap *h, int32_t v, dist_t new_key) {
    int32_t i = h->pos[v];
    if (i < 0 || new_key > h->a[i].key) {
        emit("ERROR", "bh_decrease_key: dinh %d khong o trong heap hoac khoa moi lon hon khoa cu", v);
        exit(3);
    }
    h->st->n_decrease++;
    h->a[i].key = new_key;
    sift_up(h, i);                          /* chỉ cần đi lên: xem giải thích ở sift_up */
}

/* --------------------------------------------------------------------------------------
 * Kiểm tra và ghi vết
 * -------------------------------------------------------------------------------------- */

int bh_check(const BinaryHeap *h) {
    for (int32_t i = 1; i < h->size; i++)               /* tính chất heap: cha <= con */
        if (h->a[(i - 1) / 2].key > h->a[i].key) return 1;
    for (int32_t i = 0; i < h->size; i++)               /* pos[] trỏ đúng ô */
        if (h->pos[h->a[i].v] != i) return 2;
    int32_t in_heap = 0;
    for (int32_t v = 0; v < h->cap; v++)                /* không có đỉnh "ma" trong pos[] */
        if (h->pos[v] != -1) {
            in_heap++;
            if (h->pos[v] < 0 || h->pos[v] >= h->size || h->a[h->pos[v]].v != v) return 3;
        }
    return in_heap == h->size ? 0 : 4;
}

void bh_snapshot_json(const BinaryHeap *h, FILE *f) {
    fprintf(f, "{\"type\":\"binary\",\"items\":[");
    for (int32_t i = 0; i < h->size; i++)
        fprintf(f, "%s[%d,%lld]", i ? "," : "", h->a[i].v, (long long)h->a[i].key);
    fprintf(f, "]}");
}
