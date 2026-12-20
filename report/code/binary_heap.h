// ======================================================================================
// core/data_structures/binary_heap.h — BINARY HEAP (đống nhị phân) NHỎ NHẤT có decrease-key.
//
// VAI TRÒ TRONG ĐỀ TÀI
//   Một trong ba hàng đợi ưu tiên được so sánh. Mỗi phần tử là một cặp (đỉnh v, khóa key);
//   trong Dijkstra, key là khoảng cách tạm thời từ nguồn tới v. Dijkstra cần ba thao tác:
//     insert       : đưa đỉnh mới gặp vào hàng đợi;
//     extract-min  : lấy ra đỉnh có khóa nhỏ nhất;
//     decrease-key : giảm khóa của một đỉnh đang ở trong hàng đợi (khi tìm được đường ngắn hơn).
//
// Ý TƯỞNG CẤU TRÚC
//   - Cây nhị phân GẦN ĐẦY ĐỦ: mọi tầng đều đầy, riêng tầng cuối được lấp dần từ trái sang phải.
//   - TÍNH CHẤT HEAP: khóa của mỗi nút <= khóa của các con nó. Hệ quả: gốc có khóa nhỏ nhất.
//   - Cây được lưu trong MỘT MẢNG a[] theo từng tầng, mỗi tầng từ trái sang phải:
//         gốc ở a[0];  hai con của ô i là a[2i+1] và a[2i+2];  cha của ô i là a[(i-1)/2].
//     Nhờ công thức này không cần lưu con trỏ cha/con. Ví dụ (chỉ ghi khóa):
//         mảng [2, 5, 3, 9, 6]   biểu diễn cây          2           <- ô 0
//                                                     /   \         (con của ô 0 là ô 1, ô 2)
//                                                    5     3        <- ô 1, ô 2
//                                                   / \             (con của ô 1 là ô 3, ô 4)
//                                                  9   6            <- ô 3, ô 4
//   - Mảng phụ pos[v] cho biết đỉnh v đang nằm ở ô nào của a[] (-1 nếu v không ở trong heap).
//     TẠI SAO cần pos[]: decrease-key nhận vào SỐ HIỆU ĐỈNH v. Không có pos[] thì phải dò cả
//     mảng a[] mới tìm được v (tốn O(n)); có pos[] thì biết ngay (O(1)).
//
// ĐỘ PHỨC TẠP (n = số phần tử đang có): insert, extract-min, decrease-key đều O(log n), vì mỗi
//   thao tác chỉ đi dọc MỘT đường giữa gốc và lá, mà cây gần đầy đủ chỉ cao floor(log2 n).
// BỘ NHỚ: mỗi ô a[] 16 byte (khóa 8 + đỉnh 4 + 4 byte đệm do căn lề) + mỗi ô pos[] 4 byte
//   = 20 byte cho mỗi đỉnh của đồ thị.
// ======================================================================================
#ifndef BINARY_HEAP_H
#define BINARY_HEAP_H

#include "../common.h"

// Một phần tử của heap: đỉnh v mang khóa key.
typedef struct {
    dist_t  key;   // khóa (trong Dijkstra: khoảng cách tạm thời)
    int32_t v;     // số hiệu đỉnh của đồ thị
} bh_item_t;

typedef struct {
    bh_item_t  *a;     // mảng heap: a[0..size-1] là các phần tử, xếp theo quy tắc cây ở trên
    int32_t    *pos;   // pos[v] = ô của đỉnh v trong a[], hoặc -1 nếu v không ở trong heap
    int32_t     size;  // số phần tử đang có
    int32_t     cap;   // sức chứa = số đỉnh của đồ thị (mỗi đỉnh có mặt tối đa một lần)
    op_stats_t *st;    // bộ đếm thao tác dùng chung với Dijkstra (không được NULL)
} binary_heap_t;

// bh_init — tạo heap rỗng chứa được các đỉnh 0..n-1.
//   h  : struct heap do nơi gọi cấp (thường là biến cục bộ);
//   n  : số đỉnh của đồ thị = sức chứa tối đa;
//   st : bộ đếm sẽ được cộng dồn trong mọi thao tác của heap này.
// Độ phức tạp O(n) (phải đặt pos[v] = -1 cho mọi đỉnh).
void bh_init(binary_heap_t *h, int32_t n, op_stats_t *st);

// bh_free — trả lại bộ nhớ của hai mảng a[] và pos[].
void bh_free(binary_heap_t *h);

// bh_empty — trả về 1 nếu heap rỗng, 0 nếu còn phần tử.
int bh_empty(const binary_heap_t *h);

// bh_insert — thêm đỉnh v với khóa key. O(log n).
//   v phải CHƯA có trong heap (nếu đã có thì báo lỗi và dừng).
void bh_insert(binary_heap_t *h, int32_t v, dist_t key);

// bh_extract_min — lấy ra (và xóa khỏi heap) đỉnh có khóa nhỏ nhất. O(log n).
//   key_out : nếu khác NULL thì nhận khóa của đỉnh vừa lấy ra.
// Trả về số hiệu đỉnh đó. Heap phải khác rỗng.
int32_t bh_extract_min(binary_heap_t *h, dist_t *key_out);

// bh_decrease_key — đổi khóa của đỉnh v (đang ở trong heap) thành new_key. O(log n).
//   new_key phải <= khóa hiện tại của v (nếu không thì báo lỗi và dừng).
void bh_decrease_key(binary_heap_t *h, int32_t v, dist_t new_key);

// ---- Giao diện ĐỌC trạng thái (cho kiểm thử, hiển thị và benchmark) ----

// bh_size — số phần tử đang có trong heap.
int32_t bh_size(const binary_heap_t *h);

// bh_get_item — đọc phần tử ở ô i của mảng heap (0 <= i < bh_size(h)).
//   v_out, key_out : nhận số hiệu đỉnh và khóa của ô đó.
// Đọc lần lượt i = 0, 1, 2, ... là đọc cây theo từng tầng (xem công thức cha/con ở trên).
void bh_get_item(const binary_heap_t *h, int32_t i, int32_t *v_out, dist_t *key_out);

// bh_peak_bytes — bộ nhớ lớn nhất heap đã dùng (byte). Với Binary Heap luôn bằng bộ nhớ của
// hai mảng cấp sẵn lúc bh_init: cap * (sizeof(bh_item_t) + sizeof(int32_t)) = 20 byte mỗi đỉnh.
size_t bh_peak_bytes(const binary_heap_t *h);

#endif // BINARY_HEAP_H
