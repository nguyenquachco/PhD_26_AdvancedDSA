/* ======================================================================================
 * anyheap.h — Lớp bọc "heap bất kỳ" cho các chương trình KHÔNG đo hiệu năng (kiểm thử, ghi vết).
 *
 * Gói ba loại heap vào một struct AnyHeap; các hàm any_*() chọn đúng cài đặt bằng switch.
 * Chỉ dùng trong selftest.c và trace.c. Các hàm Dijkstra dùng để ĐO (dijkstra.c) gọi thẳng
 * từng heap, KHÔNG đi qua lớp này, để phép đo không bị chi phí gián tiếp làm lệch.
 * ====================================================================================== */
#ifndef ANYHEAP_H
#define ANYHEAP_H

#include <stdio.h>
#include "binary_heap.h"
#include "fib_heap.h"
#include "fib_heap_pool.h"

typedef enum { KIND_BH, KIND_FH, KIND_FHP } Kind;

typedef struct {
    Kind        kind;
    BinaryHeap  bh;
    FibHeap     fh;
    FibHeapPool fhp;
} AnyHeap;

static inline const char *kind_name(Kind k) {
    return k == KIND_BH ? "Binary Heap" : k == KIND_FH ? "Fibonacci Heap (con tro)" : "Fibonacci Heap (pool)";
}

static inline void any_init(AnyHeap *a, Kind k, int32_t n, OpStats *st) {
    a->kind = k;
    switch (k) {
        case KIND_BH:  bh_init(&a->bh, n, st); break;
        case KIND_FH:  fh_init(&a->fh, n, st); break;
        default:       fhp_init(&a->fhp, n, st); break;
    }
}
static inline void any_free(AnyHeap *a) {
    switch (a->kind) {
        case KIND_BH:  bh_free(&a->bh); break;
        case KIND_FH:  fh_free(&a->fh); break;
        default:       fhp_free(&a->fhp); break;
    }
}
static inline void any_insert(AnyHeap *a, int32_t v, dist_t key) {
    switch (a->kind) {
        case KIND_BH:  bh_insert(&a->bh, v, key); break;
        case KIND_FH:  fh_insert(&a->fh, v, key); break;
        default:       fhp_insert(&a->fhp, v, key); break;
    }
}
static inline int32_t any_extract(AnyHeap *a, dist_t *key) {
    switch (a->kind) {
        case KIND_BH:  return bh_extract_min(&a->bh, key);
        case KIND_FH:  return fh_extract_min(&a->fh, key);
        default:       return fhp_extract_min(&a->fhp, key);
    }
}
static inline void any_decrease(AnyHeap *a, int32_t v, dist_t key) {
    switch (a->kind) {
        case KIND_BH:  bh_decrease_key(&a->bh, v, key); break;
        case KIND_FH:  fh_decrease_key(&a->fh, v, key); break;
        default:       fhp_decrease_key(&a->fhp, v, key); break;
    }
}
static inline int any_empty(const AnyHeap *a) {
    switch (a->kind) {
        case KIND_BH:  return bh_empty(&a->bh);
        case KIND_FH:  return fh_empty(&a->fh);
        default:       return fhp_empty(&a->fhp);
    }
}
static inline int any_check(const AnyHeap *a) {
    switch (a->kind) {
        case KIND_BH:  return bh_check(&a->bh);
        case KIND_FH:  return fh_check(&a->fh);
        default:       return fhp_check(&a->fhp);
    }
}
static inline int32_t any_size(const AnyHeap *a) {
    switch (a->kind) {
        case KIND_BH:  return a->bh.size;
        case KIND_FH:  return a->fh.size;
        default:       return a->fhp.size;
    }
}

/* Truy cập cấu trúc cây của Fibonacci Heap theo số hiệu đỉnh (chỉ dùng cho kịch bản cascade). */
static inline int32_t any_parent(AnyHeap *a, int32_t v) {
    if (a->kind == KIND_FH) return a->fh.node_of[v]->parent ? a->fh.node_of[v]->parent->vertex : -1;
    return a->fhp.nodes[v].parent;
}
static inline int any_degree(AnyHeap *a, int32_t v) {
    return a->kind == KIND_FH ? a->fh.node_of[v]->degree : a->fhp.nodes[v].degree;
}
static inline int32_t any_first_child(AnyHeap *a, int32_t v) {
    if (a->kind == KIND_FH) return a->fh.node_of[v]->child->vertex;
    return a->fhp.nodes[v].child;
}
static inline int32_t any_right_sibling(AnyHeap *a, int32_t v) {
    if (a->kind == KIND_FH) return a->fh.node_of[v]->right->vertex;
    return a->fhp.nodes[v].right;
}
static inline dist_t any_key(AnyHeap *a, int32_t v) {
    return a->kind == KIND_FH ? a->fh.node_of[v]->key : a->fhp.nodes[v].key;
}


/* In ảnh chụp cấu trúc heap dạng JSON (xem bh_snapshot_json / fh_snapshot_json). */
static inline void any_snapshot(const AnyHeap *a, FILE *f) {
    switch (a->kind) {
        case KIND_BH:  bh_snapshot_json(&a->bh, f); break;
        case KIND_FH:  fh_snapshot_json(&a->fh, f); break;
        default:       fhp_snapshot_json(&a->fhp, f); break;
    }
}

#endif /* ANYHEAP_H */
