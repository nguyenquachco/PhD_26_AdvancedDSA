// ======================================================================================
// core/data_structures/any_heap.h — "Heap bất kỳ": dùng chung MỘT giao diện cho cả ba heap.
//
// MỤC ĐÍCH
//   Các chương trình KHÔNG đo hiệu năng (kiểm thử core/tests, chương trình minh họa từng bước
//   gui/trace) muốn viết một đoạn mã chạy được với cả ba heap. any_heap_t gói ba loại heap vào một
//   struct, mỗi hàm any_*() dùng lệnh switch để gọi đúng hàm của loại heap đang chọn.
//
// KHÔNG dùng trong phép đo: Dijkstra để đo (core/algorithms/dijkstra.c) gọi THẲNG từng heap,
// để thời gian đo không bị cộng thêm chi phí của lệnh switch.
//
// Các hàm viết "static inline" ngay trong file .h: mỗi file .c include file này có bản sao riêng
// của các hàm (static), và trình biên dịch được phép chép thẳng thân hàm vào chỗ gọi (inline).
// ======================================================================================
#ifndef ANY_HEAP_H
#define ANY_HEAP_H

#include "binary_heap.h"
#include "fib_heap.h"
#include "fib_heap_pool.h"

// Ba loại heap.
typedef enum { KIND_BH, KIND_FH, KIND_FHP } heap_kind_t;

// Chỉ một trong ba trường bh / fh / fhp được dùng, tùy theo kind.
typedef struct {
    heap_kind_t     kind;
    binary_heap_t   bh;
    fib_heap_t      fh;
    fib_heap_pool_t fhp;
} any_heap_t;

// Tên đầy đủ của loại heap, dùng khi in thông báo.
static inline const char *any_kind_name(heap_kind_t k) {
    return k == KIND_BH ? "Binary Heap" : k == KIND_FH ? "Fibonacci Heap (con tro)" : "Fibonacci Heap (pool)";
}

// any_init — tạo heap rỗng loại k cho n đỉnh, đếm vào st (ý nghĩa tham số như bh_init).
static inline void any_init(any_heap_t *a, heap_kind_t k, int32_t n, op_stats_t *st) {
    a->kind = k;
    switch (k) {
        case KIND_BH:  bh_init(&a->bh, n, st); break;
        case KIND_FH:  fh_init(&a->fh, n, st); break;
        default:       fhp_init(&a->fhp, n, st); break;
    }
}

static inline void any_free(any_heap_t *a) {
    switch (a->kind) {
        case KIND_BH:  bh_free(&a->bh); break;
        case KIND_FH:  fh_free(&a->fh); break;
        default:       fhp_free(&a->fhp); break;
    }
}

static inline void any_insert(any_heap_t *a, int32_t v, dist_t key) {
    switch (a->kind) {
        case KIND_BH:  bh_insert(&a->bh, v, key); break;
        case KIND_FH:  fh_insert(&a->fh, v, key); break;
        default:       fhp_insert(&a->fhp, v, key); break;
    }
}

static inline int32_t any_extract(any_heap_t *a, dist_t *key_out) {
    switch (a->kind) {
        case KIND_BH:  return bh_extract_min(&a->bh, key_out);
        case KIND_FH:  return fh_extract_min(&a->fh, key_out);
        default:       return fhp_extract_min(&a->fhp, key_out);
    }
}

static inline void any_decrease(any_heap_t *a, int32_t v, dist_t new_key) {
    switch (a->kind) {
        case KIND_BH:  bh_decrease_key(&a->bh, v, new_key); break;
        case KIND_FH:  fh_decrease_key(&a->fh, v, new_key); break;
        default:       fhp_decrease_key(&a->fhp, v, new_key); break;
    }
}

static inline int any_empty(const any_heap_t *a) {
    switch (a->kind) {
        case KIND_BH:  return bh_empty(&a->bh);
        case KIND_FH:  return fh_empty(&a->fh);
        default:       return fhp_empty(&a->fhp);
    }
}

static inline int32_t any_size(const any_heap_t *a) {
    switch (a->kind) {
        case KIND_BH:  return bh_size(&a->bh);
        case KIND_FH:  return fh_size(&a->fh);
        default:       return fhp_size(&a->fhp);
    }
}

// ---- Đọc trạng thái nút của hai bản Fibonacci Heap (KHÔNG dùng với Binary Heap) ----

// any_fib_min — đỉnh của nút min (-1 nếu rỗng).
static inline int32_t any_fib_min(const any_heap_t *a) {
    return a->kind == KIND_FH ? fh_min_vertex(&a->fh) : fhp_min_vertex(&a->fhp);
}

// any_fib_node — đọc nút của đỉnh v (v phải đang ở trong heap).
static inline void any_fib_node(const any_heap_t *a, int32_t v, fib_node_view_t *out) {
    if (a->kind == KIND_FH) fh_get_node(&a->fh, v, out);
    else                    fhp_get_node(&a->fhp, v, out);
}

#endif // ANY_HEAP_H
