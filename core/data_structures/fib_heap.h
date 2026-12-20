// ======================================================================================
// core/data_structures/fib_heap.h — FIBONACCI HEAP dùng CON TRỎ (cài đặt kinh điển, CLRS ch. 19).
//
// VAI TRÒ TRONG ĐỀ TÀI
//   Hàng đợi ưu tiên thứ hai được so sánh, cùng ba thao tác insert, extract-min, decrease-key
//   như Binary Heap. Lý thuyết hứa hẹn decrease-key chỉ tốn O(1) khấu hao (Binary Heap tốn
//   O(log n)), nên Dijkstra dùng Fibonacci Heap có cận O(m + n log n) thay vì O((n+m) log n).
//
// Ý TƯỞNG CẤU TRÚC
//   - Heap là một RỪNG gồm nhiều cây; mỗi cây thỏa tính chất heap (khóa cha <= khóa con).
//   - Gốc của các cây nối với nhau thành DANH SÁCH VÒNG HAI CHIỀU gọi là "danh sách gốc";
//     con trỏ `min` trỏ vào gốc có khóa nhỏ nhất (đó cũng là phần tử nhỏ nhất của cả heap).
//   - Các con của một nút cũng nối thành danh sách vòng hai chiều; nút cha chỉ giữ MỘT con trỏ
//     `child` tới một con bất kỳ trong vòng đó.
//     TẠI SAO dùng danh sách VÒNG HAI CHIỀU: chèn một nút vào cạnh nút khác, hoặc gỡ một nút
//     ra, đều chỉ sửa vài con trỏ, tốn O(1), không phải duyệt danh sách.
//   - degree = số con của nút.  mark = 1 nếu nút đã mất một con kể từ lần gần nhất nó trở
//     thành con của nút khác (dùng cho quy tắc cắt dây chuyền, xem fib_heap.c).
//
//   Ví dụ (số là khóa; min trỏ vào 3):
//        min
//         |
//         3  <->  7  <->  18       <- danh sách gốc (vòng: 18 nối lại về 3)
//        / \      |
//      52   38    39
//
// Ý TƯỞNG "LƯỜI" (lazy)
//   insert và decrease-key chỉ làm việc tối thiểu (thêm một cây vào danh sách gốc / cắt một
//   cây con ra). Việc dọn dẹp — ghép các cây CÙNG BẬC lại để danh sách gốc ngắn đi — dồn hết
//   vào extract-min (hàm consolidate). Phân tích khấu hao cho thấy tổng chi phí vẫn nhỏ.
//
// ĐỘ PHỨC TẠP KHẤU HAO: insert O(1), decrease-key O(1), extract-min O(log n).
// BỘ NHỚ: mỗi nút 48 byte (cấp riêng bằng malloc khi insert, giải phóng khi extract-min),
//   cộng 16 byte mỗi đỉnh cho hai mảng node_of[] và scratch[] (mỗi phần tử là một con trỏ 8 byte).
//   Bản dùng chỉ số 32 bit (fib_heap_pool.h) gọn hơn: nút chỉ 32 byte.
// ======================================================================================
#ifndef FIB_HEAP_H
#define FIB_HEAP_H

#include "../common.h"

// Một nút của Fibonacci Heap. Chú thích bên phải ghi kích thước từng trường.
// Cấu trúc tự trỏ tới chính nó (parent, child, ...) nên cần đặt tên struct (fib_node_t) ngay ở
// dòng đầu: tới dấu } cuối cùng thì tên kiểu fib_node_t mới được định nghĩa xong.
typedef struct fib_node_t {
    dist_t key;                         // 8 byte : khóa
    struct fib_node_t *parent;          // 8 byte : nút cha (NULL nếu là gốc)
    struct fib_node_t *child;           // 8 byte : MỘT nút con bất kỳ (NULL nếu không có con)
    struct fib_node_t *left, *right;    // 16 byte: anh em bên trái / bên phải trong danh sách vòng
    int32_t vertex;                     // 4 byte : đỉnh của đồ thị mà nút này đại diện
    uint8_t degree;                     // 1 byte : số con. Bậc <= log_phi(n) < 64 nên 1 byte là đủ
    uint8_t mark;                       // 1 byte : 1 = đã mất một con
} fib_node_t;                           // tổng 46 byte; trình biên dịch làm tròn lên 48 cho thẳng hàng 8 byte

// Kiểm tra lúc BIÊN DỊCH: nếu kích thước khác 48 byte thì không biên dịch được (giữ đúng số
// liệu bộ nhớ ghi trong báo cáo).
_Static_assert(sizeof(fib_node_t) == 48, "fib_node_t phai dung 48 byte");

typedef struct {
    fib_node_t  *min;        // gốc có khóa nhỏ nhất; NULL nếu heap rỗng
    int32_t      size;       // số nút đang có
    int32_t      peak_size;  // số nút lớn nhất từng có cùng lúc (để tính bộ nhớ đỉnh)
    int32_t      cap;        // số đỉnh của đồ thị
    fib_node_t **node_of;    // node_of[v] = nút của đỉnh v, hoặc NULL nếu v không ở trong heap.
                             // TẠI SAO cần: decrease-key nhận số hiệu đỉnh v, phải tìm ra nút trong O(1)
    fib_node_t **scratch;    // mảng tạm cap phần tử: consolidate chép danh sách gốc vào đây
    op_stats_t  *st;         // bộ đếm thao tác dùng chung với Dijkstra
} fib_heap_t;

// fh_init — tạo heap rỗng cho các đỉnh 0..n-1.
//   h : struct heap do nơi gọi cấp;  n : số đỉnh;  st : bộ đếm dùng chung. O(n).
void fh_init(fib_heap_t *h, int32_t n, op_stats_t *st);

// fh_free — giải phóng mọi nút còn lại và các mảng phụ.
void fh_free(fib_heap_t *h);

// fh_empty — 1 nếu heap rỗng, 0 nếu còn phần tử.
int fh_empty(const fib_heap_t *h);

// fh_insert — thêm đỉnh v (chưa có trong heap) với khóa key. O(1).
void fh_insert(fib_heap_t *h, int32_t v, dist_t key);

// fh_extract_min — lấy ra đỉnh có khóa nhỏ nhất; nếu key_out khác NULL thì ghi khóa vào đó.
// Heap phải khác rỗng. O(log n) khấu hao.
int32_t fh_extract_min(fib_heap_t *h, dist_t *key_out);

// fh_decrease_key — giảm khóa của đỉnh v (đang ở trong heap) xuống new_key (<= khóa cũ).
// O(1) khấu hao.
void fh_decrease_key(fib_heap_t *h, int32_t v, dist_t new_key);

// ---- Giao diện ĐỌC trạng thái (cho kiểm thử, hiển thị và benchmark) ----

// fh_size — số nút đang có.
int32_t fh_size(const fib_heap_t *h);

// fh_min_vertex — đỉnh của nút min, hoặc -1 nếu heap rỗng.
int32_t fh_min_vertex(const fib_heap_t *h);

// fh_get_node — đọc thông tin nút của đỉnh v vào *out (liên kết ghi bằng số hiệu đỉnh, -1 là
// không có). v phải đang ở trong heap (nếu không thì báo lỗi và dừng).
// Cách đọc cả rừng: bắt đầu từ fh_min_vertex, đi theo `right` để đi hết danh sách gốc; với mỗi
// nút, đi theo `child` rồi `right` để đi hết các con. Mọi đỉnh gặp trên đường đi đều đang ở
// trong heap, nên không cần biết trước tập đỉnh trong heap.
void fh_get_node(const fib_heap_t *h, int32_t v, fib_node_view_t *out);

// fh_peak_bytes — bộ nhớ lớn nhất heap đã dùng (byte) = 2 mảng con trỏ (node_of, scratch)
// + số nút lớn nhất cùng lúc x 48 byte.
size_t fh_peak_bytes(const fib_heap_t *h);

#endif // FIB_HEAP_H
