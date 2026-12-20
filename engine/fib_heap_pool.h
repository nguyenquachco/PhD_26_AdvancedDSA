/* ======================================================================================
 * fib_heap_pool.h — Fibonacci Heap dùng CHỈ SỐ 32-bit thay con trỏ, nút cấp phát liên tục.
 *
 * Đây là "ý tưởng nghiên cứu thêm" của đề bài. Thuật toán GIỐNG HỆT fib_heap.h; chỉ khác
 * cách lưu nút:
 *   - Bản con trỏ: mỗi nút malloc riêng, 4 con trỏ x 8 byte  -> nút 48 byte.
 *   - Bản này: cấp phát MỘT mảng n nút ngay từ đầu, nút của đỉnh v nằm ở nodes[v];
 *     tham chiếu giữa các nút là chỉ số int32 (4 byte)       -> nút 32 byte (giảm 1/3).
 *
 * Lợi ích dự kiến:
 *   (1) Bộ nhớ nhỏ hơn: 32 byte/nút thay vì 48 (chưa kể ~16 byte quản lý của malloc).
 *   (2) Không gọi malloc/free cho từng nút -> nhanh hơn.
 *   (3) Nút nằm liền nhau trong bộ nhớ, 2 nút vừa 1 dòng cache 64 byte -> ít "cache miss".
 *   (4) Không cần mảng node_of[] vì nút của đỉnh v chính là nodes[v].
 * Nhược điểm: phải dành chỗ cho n nút ngay cả khi heap lúc nào cũng nhỏ.
 * ====================================================================================== */
#ifndef FIB_HEAP_POOL_H
#define FIB_HEAP_POOL_H

#include <stdio.h>
#include "common.h"

#define FHP_NIL (-1)   /* "con trỏ rỗng" của chỉ số */

typedef struct {
    dist_t  key;                          /* 8 byte: khóa */
    int32_t parent, child, left, right;   /* 16 byte: chỉ số các nút liên quan, FHP_NIL nếu không có */
    uint8_t degree;                       /* 1 byte: số con */
    uint8_t mark;                         /* 1 byte: đã mất một con */
} FibPoolNode;                            /* 26 byte -> bộ biên dịch làm tròn lên 32 byte */

_Static_assert(sizeof(FibPoolNode) == 32, "FibPoolNode phai dung 32 byte");

typedef struct {
    FibPoolNode *nodes;   /* n nút, nodes[v] là nút của đỉnh v; chỉ hợp lệ khi v đang ở trong heap */
    int32_t      min;     /* chỉ số nút min, FHP_NIL nếu rỗng */
    int32_t      size;
    int32_t      cap;
    int32_t     *scratch; /* mảng tạm cap phần tử cho consolidate */
    OpStats     *st;
} FibHeapPool;

void    fhp_init(FibHeapPool *h, int32_t n, OpStats *st);
void    fhp_free(FibHeapPool *h);
int     fhp_empty(const FibHeapPool *h);
void    fhp_insert(FibHeapPool *h, int32_t v, dist_t key);
int32_t fhp_extract_min(FibHeapPool *h, dist_t *key_out);
void    fhp_decrease_key(FibHeapPool *h, int32_t v, dist_t new_key);
int     fhp_check(const FibHeapPool *h);
void    fhp_snapshot_json(const FibHeapPool *h, FILE *f);

#endif /* FIB_HEAP_POOL_H */
