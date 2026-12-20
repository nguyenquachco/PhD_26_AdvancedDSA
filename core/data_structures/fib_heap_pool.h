// ======================================================================================
// core/data_structures/fib_heap_pool.h — FIBONACCI HEAP dùng CHỈ SỐ 32 bit thay cho con trỏ.
//
// Đây là "ý tưởng nghiên cứu thêm" của đề tài. THUẬT TOÁN GIỐNG HỆT fib_heap.h (cùng insert,
// consolidate, cut, cascading-cut); chỉ khác CÁCH LƯU NÚT:
//   - Bản con trỏ: mỗi nút được malloc riêng khi insert; liên kết là con trỏ 8 byte
//     -> nút 48 byte, rải rác trong bộ nhớ.
//   - Bản này: cấp MỘT mảng nodes[] gồm n nút ngay từ đầu; nút của đỉnh v LUÔN là nodes[v];
//     liên kết giữa các nút là CHỈ SỐ trong mảng (số nguyên 4 byte), -1 nghĩa là "không có"
//     -> nút 32 byte (giảm 1/3).
//     Ví dụ: bản con trỏ viết  x->parent->key,  bản này viết  N[N[x].parent].key.
//
// LỢI ÍCH DỰ KIẾN
//   (1) Ít bộ nhớ hơn: 32 byte/nút thay vì 48 (chưa kể khoảng 16 byte quản lý của malloc).
//   (2) Không gọi malloc/free cho từng nút nên nhanh hơn.
//   (3) Các nút nằm liền nhau, hai nút vừa một dòng cache 64 byte -> ít lần chờ đọc bộ nhớ.
//   (4) Không cần mảng node_of[] như bản con trỏ, vì nút của đỉnh v chính là nodes[v].
// NHƯỢC ĐIỂM: phải dành chỗ cho đủ n nút ngay từ đầu, kể cả khi heap lúc nào cũng nhỏ.
// ======================================================================================
#ifndef FIB_HEAP_POOL_H
#define FIB_HEAP_POOL_H

#include "../common.h"

#define FHP_NIL (-1)   // chỉ số "không trỏ tới đâu", đóng vai trò con trỏ NULL

// Một nút: giống fib_node_t nhưng các liên kết là chỉ số int32 (cũng chính là số hiệu đỉnh).
typedef struct {
    dist_t  key;                          // 8 byte : khóa
    int32_t parent, child, left, right;   // 16 byte: chỉ số nút cha / một con / anh em trái / anh em phải
    uint8_t degree;                       // 1 byte : số con
    uint8_t mark;                         // 1 byte : 1 = đã mất một con
} fib_pool_node_t;                        // 26 byte; trình biên dịch làm tròn lên 32 byte

_Static_assert(sizeof(fib_pool_node_t) == 32, "fib_pool_node_t phai dung 32 byte");

typedef struct {
    fib_pool_node_t *nodes;    // n nút; nodes[v] là nút của đỉnh v, CHỈ có nghĩa khi v đang ở trong heap
    int32_t          min;      // chỉ số nút min; FHP_NIL nếu heap rỗng
    int32_t          size;     // số nút đang có
    int32_t          cap;      // số đỉnh của đồ thị
    int32_t         *scratch;  // mảng tạm cap phần tử: consolidate chép danh sách gốc vào đây
    op_stats_t      *st;       // bộ đếm thao tác dùng chung với Dijkstra
} fib_heap_pool_t;

// Các hàm có ý nghĩa và tham số GIỐNG HỆT bản con trỏ (xem fib_heap.h), chỉ đổi tiền tố fh_ -> fhp_.
void    fhp_init(fib_heap_pool_t *h, int32_t n, op_stats_t *st);
void    fhp_free(fib_heap_pool_t *h);
int     fhp_empty(const fib_heap_pool_t *h);
void    fhp_insert(fib_heap_pool_t *h, int32_t v, dist_t key);           // O(1)
int32_t fhp_extract_min(fib_heap_pool_t *h, dist_t *key_out);            // O(log n) khấu hao
void    fhp_decrease_key(fib_heap_pool_t *h, int32_t v, dist_t new_key); // O(1) khấu hao

// ---- Giao diện ĐỌC trạng thái ----
int32_t fhp_size(const fib_heap_pool_t *h);
int32_t fhp_min_vertex(const fib_heap_pool_t *h);                        // -1 nếu rỗng
// fhp_get_node — như fh_get_node. v PHẢI đang ở trong heap: bản này không có cách tự kiểm tra
// (nodes[v] của đỉnh đã lấy ra vẫn còn dữ liệu cũ), nên hãy đọc bằng cách đi từ fhp_min_vertex.
void    fhp_get_node(const fib_heap_pool_t *h, int32_t v, fib_node_view_t *out);
// fhp_peak_bytes — mảng nodes[] (32 byte/đỉnh) + mảng scratch[] (4 byte/đỉnh), cấp sẵn từ đầu.
size_t  fhp_peak_bytes(const fib_heap_pool_t *h);

#endif // FIB_HEAP_POOL_H
