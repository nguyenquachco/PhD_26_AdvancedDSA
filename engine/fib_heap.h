/* ======================================================================================
 * fib_heap.h — Fibonacci Heap (đống Fibonacci) dùng CON TRỎ, cài đặt theo cách kinh điển.
 *
 * Cấu trúc: một RỪNG các cây min-heap (khóa mỗi nút <= khóa các con).
 *   - Các gốc nối thành một danh sách vòng hai chiều (danh sách gốc); con trỏ `min` trỏ
 *     vào gốc có khóa nhỏ nhất.
 *   - Các con của một nút cũng nối thành một danh sách vòng hai chiều; nút chỉ giữ MỘT con
 *     trỏ `child` tới một con bất kỳ.
 *   - `degree` = số con; `mark` = nút này đã mất một con kể từ lần cuối nó trở thành con
 *     của một nút khác (dùng cho cascading-cut).
 *
 * Ý tưởng "lười": insert và decrease-key chỉ làm việc tối thiểu O(1) (thêm gốc / cắt một
 * cây ra); việc dọn dẹp (ghép các cây cùng bậc) dồn hết vào extract-min.
 *
 * Độ phức tạp KHẤU HAO: insert O(1), decrease-key O(1), extract-min O(log n).
 * Bộ nhớ: mỗi nút 48 byte (cấp phát riêng bằng malloc) + 8 byte/đỉnh cho node_of[] + 8
 * byte/đỉnh cho scratch[]. (Bản dùng chỉ số 32-bit ở fib_heap_pool.h gọn hơn.)
 * ====================================================================================== */
#ifndef FIB_HEAP_H
#define FIB_HEAP_H

#include <stdio.h>
#include "common.h"

typedef struct FibNode {
    dist_t key;                         /* 8 byte: khóa */
    struct FibNode *parent, *child;     /* 16 byte: cha; MỘT con bất kỳ */
    struct FibNode *left, *right;       /* 16 byte: anh em trong danh sách vòng đôi */
    int32_t vertex;                     /* 4 byte: đỉnh của đồ thị */
    uint8_t degree;                     /* 1 byte: số con (<= log_phi n < 64 nên vừa 1 byte) */
    uint8_t mark;                       /* 1 byte: 1 = đã mất một con */
} FibNode;                              /* 46 byte -> bộ biên dịch làm tròn lên 48 byte */

_Static_assert(sizeof(FibNode) == 48, "FibNode phai dung 48 byte");

typedef struct {
    FibNode  *min;       /* nút khóa nhỏ nhất (nằm trong danh sách gốc), NULL nếu heap rỗng */
    int32_t   size;      /* số nút hiện có */
    int32_t   cap;       /* số đỉnh của đồ thị */
    FibNode **node_of;   /* node_of[v] = nút của đỉnh v, NULL nếu v không ở trong heap */
    FibNode **scratch;   /* mảng tạm cap phần tử: chép danh sách gốc khi consolidate */
    OpStats  *st;
} FibHeap;

void    fh_init(FibHeap *h, int32_t n, OpStats *st);
void    fh_free(FibHeap *h);                              /* giải phóng cả các nút còn lại */
int     fh_empty(const FibHeap *h);
void    fh_insert(FibHeap *h, int32_t v, dist_t key);     /* O(1) */
int32_t fh_extract_min(FibHeap *h, dist_t *key_out);      /* O(log n) khấu hao */
void    fh_decrease_key(FibHeap *h, int32_t v, dist_t new_key);   /* O(1) khấu hao */

/* Kiểm tra tính đúng đắn (dùng trong kiểm thử), 0 = đúng. O(n). */
int  fh_check(const FibHeap *h);
/* In ảnh chụp JSON: {"type":"fib","min":v,"roots":[{"v":..,"key":..,"mark":0,"children":[..]},..]} */
void fh_snapshot_json(const FibHeap *h, FILE *f);

#endif /* FIB_HEAP_H */
