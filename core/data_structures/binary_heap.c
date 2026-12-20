// ======================================================================================
// core/data_structures/binary_heap.c — Cài đặt Binary Heap (mô tả cấu trúc ở binary_heap.h).
//
// Mọi thay đổi vị trí phần tử chỉ dùng MỘT thao tác cơ bản là "đổi chỗ hai ô" (swap_items).
// Hai hàm sift_up (đẩy lên) và sift_down (đẩy xuống) lặp lại phép đổi chỗ này để khôi phục
// tính chất heap sau khi một khóa thay đổi:
//   - khóa vừa NHỎ ĐI (insert, decrease-key)  -> phần tử có thể nhỏ hơn cha  -> sift_up;
//   - khóa ở gốc LỚN LÊN (extract-min)         -> phần tử có thể lớn hơn con  -> sift_down.
//
// Bộ đếm: n_compare tăng mỗi lần so sánh hai khóa; n_move tăng mỗi lần đổi chỗ.
// ======================================================================================
#include "binary_heap.h"

#include <stdlib.h>   // free

// --------------------------------------------------------------------------------------
// Hàm nội bộ (static: chỉ dùng trong file này)
// --------------------------------------------------------------------------------------

// swap_items — đổi chỗ hai phần tử ở ô i và ô j, đồng thời sửa pos[] của cả hai đỉnh.
//   h    : heap đang xử lý;
//   i, j : hai chỉ số ô trong mảng a[].
// TẠI SAO phải sửa pos[]: pos[v] phải LUÔN chỉ đúng ô của v; nếu quên sửa thì lần decrease-key
// sau sẽ sửa nhầm ô và phá hỏng heap.
static void swap_items(binary_heap_t *h, int32_t i, int32_t j) {
    bh_item_t tmp = h->a[i];         // đổi chỗ hai ô bằng biến tạm
    h->a[i] = h->a[j];
    h->a[j] = tmp;
    h->pos[h->a[i].v] = i;           // đỉnh đang nằm ở ô i bây giờ có vị trí i
    h->pos[h->a[j].v] = j;           // đỉnh đang nằm ở ô j bây giờ có vị trí j
    h->st->n_move++;                 // đếm một lần đổi chỗ
    if (g_heap_event != NULL)        // có chương trình minh họa đang theo dõi: báo sự kiện "swap"
        g_heap_event("swap", h->a[i].v, h->a[j].v);
}

// sift_up — đẩy phần tử ở ô i đi LÊN cho tới khi tính chất heap được thỏa.
//   h : heap đang xử lý;   i : ô chứa phần tử vừa bị GIẢM khóa (hoặc vừa được chèn).
//
// Khi khóa của ô i vừa giảm, chỉ có thể xảy ra vi phạm giữa i và CHA của nó.
// TẠI SAO các con của i không bị vi phạm: khóa của chúng vốn >= khóa CŨ của i, mà khóa cũ
// >= khóa MỚI, nên chúng vẫn >= khóa mới.
// Mỗi vòng lặp đi lên một tầng; cây cao floor(log2 n) tầng nên tối đa ngần ấy vòng: O(log n).
static void sift_up(binary_heap_t *h, int32_t i) {
    while (i > 0) {                               // i = 0 là gốc: không còn cha để so sánh
        int32_t parent = (i - 1) / 2;             // ô của cha (xem công thức trong binary_heap.h)
        h->st->n_compare++;                       // đếm phép so sánh ngay dưới đây
        if (h->a[i].key < h->a[parent].key) {     // con nhỏ hơn cha: sai thứ tự
            swap_items(h, i, parent);             // đưa con lên chỗ của cha
            i = parent;                           // phần tử đang xét giờ ở ô của cha: xét tiếp tầng trên
        } else {
            break;                                // đã đúng thứ tự với cha: cả cây đã đúng, dừng
        }
    }
}

// sift_down — đẩy phần tử ở ô i đi XUỐNG cho tới khi tính chất heap được thỏa.
//   h : heap đang xử lý;   i : ô chứa phần tử có thể LỚN hơn các con (sau extract-min là ô 0).
//
// Mỗi bước: tìm con có khóa NHỎ HƠN trong hai con; nếu nó nhỏ hơn phần tử đang xét thì đổi chỗ.
// TẠI SAO phải chọn con nhỏ hơn: sau khi đổi, con được chọn trở thành CHA của người con kia; muốn
// đúng tính chất heap thì cha mới phải <= cả hai con, tức phải là con nhỏ hơn.
static void sift_down(binary_heap_t *h, int32_t i) {
    for (;;) {                                    // lặp tới khi gặp break
        int32_t left = 2 * i + 1, right = left + 1;   // ô của con trái và con phải
        if (left >= h->size) break;               // không có con trái thì cũng không có con phải: i là lá

        int32_t c = left;                         // c = ô của con nhỏ hơn; tạm cho là con trái
        if (right < h->size) {                    // có con phải thì so sánh hai con
            h->st->n_compare++;
            if (h->a[right].key < h->a[left].key) c = right;
        }
        h->st->n_compare++;
        if (h->a[c].key < h->a[i].key) {          // con nhỏ hơn cha: sai thứ tự
            swap_items(h, i, c);                  // đưa con nhỏ hơn lên
            i = c;                                // phần tử đang xét đi xuống ô c: xét tiếp
        } else {
            break;                                // cha đã <= cả hai con: dừng
        }
    }
}

// --------------------------------------------------------------------------------------
// Các hàm công khai (mô tả tham số ở binary_heap.h)
// --------------------------------------------------------------------------------------

void bh_init(binary_heap_t *h, int32_t n, op_stats_t *st) {
    h->cap = n;                                  // mỗi đỉnh có mặt tối đa một lần nên n ô là đủ
    h->size = 0;                                 // heap rỗng
    h->st = st;
    // Cấp hai mảng n phần tử. "n > 0 ? n : 1": luôn cấp ít nhất 1 ô để tránh cấp 0 byte.
    h->a = core_alloc((size_t)(n > 0 ? n : 1) * sizeof(bh_item_t), "binary heap: mang a[]");
    h->pos = core_alloc((size_t)(n > 0 ? n : 1) * sizeof(int32_t), "binary heap: mang pos[]");
    for (int32_t v = 0; v < n; v++)
        h->pos[v] = -1;                          // ban đầu chưa đỉnh nào ở trong heap
}

void bh_free(binary_heap_t *h) {
    free(h->a);
    free(h->pos);
    h->a = NULL;                                 // đặt NULL để lỡ dùng lại thì lỗi ngay, dễ phát hiện
    h->pos = NULL;
}

int bh_empty(const binary_heap_t *h) {
    return h->size == 0;
}

// insert: đặt phần tử mới vào ô trống CUỐI mảng (cây vẫn "gần đầy đủ"), rồi sift_up.
// TẠI SAO đặt ở cuối: đó là vị trí duy nhất giữ được hình dạng cây gần đầy đủ. Khóa mới có thể
// nhỏ hơn cha nên phải đẩy lên.
void bh_insert(binary_heap_t *h, int32_t v, dist_t key) {
    // Kiểm tra điều kiện sử dụng: còn chỗ và v chưa có trong heap.
    if (h->size >= h->cap || h->pos[v] != -1)
        core_fail("bh_insert: heap day hoac dinh %d da co trong heap", v);
    h->st->n_insert++;
    int32_t i = h->size++;                   // Bước 1: ô trống cuối là ô số size; sau đó size tăng 1
    h->a[i].key = key;
    h->a[i].v = v;
    h->pos[v] = i;
    if (g_heap_event != NULL)                // có chương trình minh họa: báo "đã đặt v vào ô cuối i"
        g_heap_event("place", v, i);
    sift_up(h, i);                           // Bước 2: đẩy phần tử mới lên đúng chỗ
}

// extract-min: phần tử nhỏ nhất nằm ở gốc a[0]. Lấy nó ra; để không để lại "lỗ" ở gốc, đưa phần
// tử CUỐI mảng lên gốc rồi sift_down.
// TẠI SAO lấy phần tử cuối: bỏ ô cuối đi không làm hỏng hình dạng cây gần đầy đủ.
int32_t bh_extract_min(binary_heap_t *h, dist_t *key_out) {
    if (h->size == 0)
        core_fail("bh_extract_min: heap rong");
    h->st->n_extract++;
    bh_item_t top = h->a[0];                 // Bước 1: nhớ phần tử nhỏ nhất (ở gốc)
    h->pos[top.v] = -1;                      // đỉnh đó không còn ở trong heap
    h->size--;
    if (h->size > 0) {                       // Bước 2: còn phần tử thì đưa phần tử cuối lên gốc
        h->a[0] = h->a[h->size];             // ô cuối cũ có chỉ số size (vì size vừa giảm 1)
        h->pos[h->a[0].v] = 0;
        if (g_heap_event != NULL)            // báo "đỉnh a[0].v được đưa lên gốc thay cho top.v"
            g_heap_event("root", h->a[0].v, top.v);
        sift_down(h, 0);                     // Bước 3: phần tử ở gốc có thể lớn hơn con: đẩy xuống
    }
    if (key_out != NULL) *key_out = top.key;
    return top.v;
}

// decrease-key: tra ô của v bằng pos[v], gán khóa mới (nhỏ hơn), rồi sift_up.
// Chỉ cần đẩy LÊN: khóa nhỏ đi không thể làm hỏng quan hệ với các con (xem chú thích sift_up).
void bh_decrease_key(binary_heap_t *h, int32_t v, dist_t new_key) {
    int32_t i = h->pos[v];                   // Bước 1: ô hiện tại của v, O(1) nhờ pos[]
    if (i < 0 || new_key > h->a[i].key)
        core_fail("bh_decrease_key: dinh %d khong o trong heap hoac khoa moi lon hon khoa cu", v);
    h->st->n_decrease++;
    h->a[i].key = new_key;                   // Bước 2: gán khóa mới
    if (g_heap_event != NULL)                // báo "khóa của v (ở ô i) vừa được giảm"
        g_heap_event("key", v, i);
    sift_up(h, i);                           // Bước 3: đẩy lên đúng chỗ
}

// --------------------------------------------------------------------------------------
// Giao diện đọc trạng thái
// --------------------------------------------------------------------------------------

int32_t bh_size(const binary_heap_t *h) {
    return h->size;
}

void bh_get_item(const binary_heap_t *h, int32_t i, int32_t *v_out, dist_t *key_out) {
    *v_out = h->a[i].v;
    *key_out = h->a[i].key;
}

size_t bh_peak_bytes(const binary_heap_t *h) {
    return (size_t)h->cap * (sizeof(bh_item_t) + sizeof(int32_t));
}
