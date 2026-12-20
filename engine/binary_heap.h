/* ======================================================================================
 * binary_heap.h — Binary Heap (đống nhị phân) nhỏ nhất, có thao tác decrease-key.
 *
 * Cấu trúc: cây nhị phân gần đầy đủ lưu trong MỘT MẢNG, mỗi nút có khóa <= khóa các con.
 *   - gốc ở a[0]; con của nút i là a[2i+1] và a[2i+2]; cha của nút i là a[(i-1)/2].
 *   - Mảng phụ pos[v] cho biết đỉnh v đang nằm ở ô nào của a[] (-1 nếu không ở trong heap),
 *     nhờ đó decrease-key tìm được đỉnh v trong O(1) thay vì phải dò cả mảng.
 *
 * Độ phức tạp (n = số phần tử): insert, extract-min, decrease-key đều O(log n).
 * Bộ nhớ: 16 byte/ô mảng (khóa 8 + đỉnh 4 + đệm 4) + 4 byte/ô pos = 20 byte mỗi đỉnh.
 * ====================================================================================== */
#ifndef BINARY_HEAP_H
#define BINARY_HEAP_H

#include <stdio.h>
#include "common.h"

typedef struct {
    dist_t  key;   /* khóa (khoảng cách tạm thời trong Dijkstra) */
    int32_t v;     /* đỉnh của đồ thị mang khóa này */
} BHItem;

typedef struct {
    BHItem  *a;      /* mảng heap */
    int32_t *pos;    /* pos[v] = vị trí của đỉnh v trong a[], hoặc -1 nếu v không ở trong heap */
    int32_t  size;   /* số phần tử hiện có */
    int32_t  cap;    /* sức chứa = số đỉnh của đồ thị */
    OpStats *st;     /* bộ đếm phép toán dùng chung (không được NULL) */
} BinaryHeap;

/* Tạo heap rỗng chứa được các đỉnh 0..n-1. Độ phức tạp O(n) (do khởi tạo pos[]). */
void bh_init(BinaryHeap *h, int32_t n, OpStats *st);
void bh_free(BinaryHeap *h);
int  bh_empty(const BinaryHeap *h);

/* Thêm đỉnh v (chưa có trong heap) với khóa key. O(log n). */
void bh_insert(BinaryHeap *h, int32_t v, dist_t key);

/* Lấy ra đỉnh có khóa nhỏ nhất; ghi khóa của nó vào *key_out (nếu không NULL). O(log n).
 * Heap phải khác rỗng. */
int32_t bh_extract_min(BinaryHeap *h, dist_t *key_out);

/* Giảm khóa của đỉnh v (đang ở trong heap) xuống new_key (new_key <= khóa hiện tại). O(log n). */
void bh_decrease_key(BinaryHeap *h, int32_t v, dist_t new_key);

/* Kiểm tra tính đúng đắn của cấu trúc (dùng trong kiểm thử): tính chất heap và tính nhất
 * quán của pos[]. Trả về 0 nếu đúng, khác 0 nếu sai. O(n). */
int bh_check(const BinaryHeap *h);

/* In ảnh chụp heap dạng JSON: {"type":"binary","items":[[v,key],...]} (v là chỉ số từ 0). */
void bh_snapshot_json(const BinaryHeap *h, FILE *f);

#endif /* BINARY_HEAP_H */
