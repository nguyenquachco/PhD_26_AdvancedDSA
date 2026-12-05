#include "fib_heap_pool.h"
#include <stdlib.h>

#define FIB_POOL_MAX_DEGREE 64
#define FIB_NIL (-1)

// Kiểm chứng cứng lúc biên dịch: sizeof(FibNodePool) phải đúng bằng 32 byte
typedef char fib_pool_size_check[(sizeof(FibNodePool) == 32) ? 1 : -1];

// Nối chỉ số x vào ngay bên trái anchor trên mảng liên tục pool[] - O(1)
static inline void pool_list_insert_before(FibNodePool *pool, int32_t anchor, int32_t x, HeapMetrics *m) {
    int32_t left_of_anchor = pool[anchor].left; // Lấy chỉ số nút đứng trước anchor
    pool[x].left = left_of_anchor;              // Liên kết trái của x về nút đứng trước
    pool[x].right = anchor;                     // Liên kết phải của x tới anchor
    pool[left_of_anchor].right = x;             // Nút đứng trước trỏ phải tới x
    pool[anchor].left = x;                      // Anchor trỏ trái về x
    if (m) m->swaps_or_links++;
}

// Gỡ chỉ số x khỏi danh sách liên kết kép vòng tròn trên pool[] - O(1)
static inline void pool_list_remove(FibNodePool *pool, int32_t x, HeapMetrics *m) {
    int32_t l = pool[x].left;
    int32_t r = pool[x].right;
    pool[l].right = r;                          // Nối trực tiếp trái sang phải
    pool[r].left = l;                           // Nối trực tiếp phải về trái
    pool[x].left = x;                           // Cô lập x thành vòng 1 phần tử
    pool[x].right = x;
    if (m) m->swaps_or_links++;
}

// Đưa nút x lên danh sách gốc của FibHeapPool - O(1)
static void pool_add_to_root_list(FibHeapPool *h, int32_t x, HeapMetrics *m) {
    FibNodePool *pool = h->pool;
    pool[x].parent = FIB_NIL;                   // Nút gốc không có cha (-1)
    if (pool[x].mark) {                         // Xóa dấu mark nếu nút vừa chuyển thành gốc
        pool[x].mark = 0;
        h->num_marked--;
    }
    if (h->min_idx == FIB_NIL) {                // Danh sách gốc đang rỗng
        pool[x].left = x;
        pool[x].right = x;
        h->min_idx = x;
    } else {
        pool_list_insert_before(pool, h->min_idx, x, m);
    }
    h->num_trees++;
}

// Gắn gốc y làm con của gốc x (cùng bậc) bằng thao tác chỉ số mảng - O(1)
static void pool_link(FibHeapPool *h, int32_t y, int32_t x, HeapMetrics *m) {
    FibNodePool *pool = h->pool;
    pool_list_remove(pool, y, m);               // Gỡ y khỏi danh sách gốc
    h->num_trees--;

    pool[y].parent = x;                         // Gán cha của y là x
    if (pool[x].child == FIB_NIL) {             // Nếu x chưa có con
        pool[x].child = y;
        pool[y].left = y;
        pool[y].right = y;
    } else {
        pool_list_insert_before(pool, pool[x].child, y, m);
    }
    pool[x].degree++;                           // Tăng bậc của x lên 1
    if (pool[y].mark) {                         // Xóa cờ đánh dấu của y
        pool[y].mark = 0;
        h->num_marked--;
    }
}

// Hợp nhất các cây gốc cùng bậc trên mảng liên tục pool[]
static void pool_consolidate(FibHeapPool *h, HeapMetrics *m) {
    FibNodePool *pool = h->pool;
    int32_t A[FIB_POOL_MAX_DEGREE];             // Bảng bậc lưu chỉ số gốc theo từng bậc
    for (int i = 0; i < FIB_POOL_MAX_DEGREE; i++) {
        A[i] = FIB_NIL;
    }

    int root_count = h->num_trees;
    if (root_count <= 0 || h->min_idx == FIB_NIL) return;

    // Chụp danh sách chỉ số các gốc hiện tại trước khi nối cây
    int32_t stack_buf[256];
    int32_t *roots = (root_count <= 256)
                         ? stack_buf
                         : (int32_t *)malloc((size_t)root_count * sizeof(int32_t));
    int32_t curr = h->min_idx;
    for (int i = 0; i < root_count; i++) {
        roots[i] = curr;
        curr = pool[curr].right;
    }

    for (int i = 0; i < root_count; i++) {
        int32_t x = roots[i];
        int d = (int)pool[x].degree;
        if (m) m->consolidates++;

        while (d < FIB_POOL_MAX_DEGREE && A[d] != FIB_NIL) {
            int32_t y = A[d];
            if (m) m->key_comparisons++;
            if (pool[x].key > pool[y].key) {    // Giữ x là nút có khóa nhỏ hơn
                int32_t tmp = x;
                x = y;
                y = tmp;
            }
            pool_link(h, y, x, m);              // Gắn y làm con x
            A[d] = FIB_NIL;
            d++;
            if (m) m->consolidates++;
        }
        if (d < FIB_POOL_MAX_DEGREE) {
            A[d] = x;
        }
    }

    if (roots != stack_buf) {
        free(roots);
    }

    // Tái lập danh sách gốc và xác định lại chỉ số min_idx
    h->min_idx = FIB_NIL;
    h->num_trees = 0;
    for (int i = 0; i < FIB_POOL_MAX_DEGREE; i++) {
        if (A[i] != FIB_NIL) {
            int32_t node = A[i];
            pool[node].parent = FIB_NIL;
            if (h->min_idx == FIB_NIL) {
                pool[node].left = node;
                pool[node].right = node;
                h->min_idx = node;
            } else {
                pool_list_insert_before(pool, h->min_idx, node, m);
                if (m) m->key_comparisons++;
                if (pool[node].key < pool[h->min_idx].key) {
                    h->min_idx = node;
                }
            }
            h->num_trees++;
        }
    }
}

// Cắt nút x khỏi cha y trên mảng pool[] và đưa x lên danh sách gốc
static void pool_cut(FibHeapPool *h, int32_t x, int32_t y, HeapMetrics *m) {
    FibNodePool *pool = h->pool;
    if (m) m->cuts++;

    if (pool[y].child == x) {                   // Cập nhật child của cha y trước khi gỡ x
        pool[y].child = (pool[x].right == x) ? FIB_NIL : pool[x].right;
    }
    pool_list_remove(pool, x, m);               // Tách x khỏi danh sách con của y
    pool[y].degree--;                           // Giảm bậc của y

    pool_add_to_root_list(h, x, m);             // Đưa x lên danh sách gốc
}

// Cắt dây chuyền ngược lên tổ tiên nếu nút cha đã bị đánh dấu trước đó
static void pool_cascading_cut(FibHeapPool *h, int32_t y, HeapMetrics *m) {
    FibNodePool *pool = h->pool;
    int32_t z = pool[y].parent;
    while (z != FIB_NIL) {
        if (!pool[y].mark) {                    // Lần đầu mất con -> chỉ đánh dấu rồi dừng
            pool[y].mark = 1;
            h->num_marked++;
            break;
        } else {                                // Lần hai mất con -> cắt dây chuyền
            if (m) m->cascading_cuts++;
            pool_cut(h, y, z, m);
            y = z;
            z = pool[y].parent;
        }
    }
}

// Cấp phát toàn bộ V nút trong đúng 1 khối nhớ liên tục duy nhất (calloc)
FibHeapPool *fib_pool_create(int capacity, HeapMetrics *m) {
    FibHeapPool *h = (FibHeapPool *)calloc(1, sizeof(FibHeapPool));
    if (!h) return NULL;

    h->pool = (FibNodePool *)calloc((size_t)capacity, sizeof(FibNodePool));
    if (!h->pool) {
        free(h);
        return NULL;
    }
    h->min_idx = FIB_NIL;
    h->capacity = capacity;

    if (m) {
        m->bytes_per_node = sizeof(FibNodePool);
        size_t total_mem = sizeof(FibHeapPool) + (size_t)capacity * sizeof(FibNodePool);
        if (total_mem > m->peak_memory_bytes) {
            m->peak_memory_bytes = total_mem;
        }
    }
    return h;
}

void fib_pool_free(FibHeapPool *h) {
    if (!h) return;
    free(h->pool);                              // Chỉ cần 1 lệnh free duy nhất thay vì V lệnh!
    free(h);
}

int fib_pool_is_empty(const FibHeapPool *h) {
    return (!h || h->n == 0);
}

// Chèn đỉnh vertex trực tiếp vào ô pool[vertex] (không cần malloc từng nút!) - O(1)
void fib_pool_insert(FibHeapPool *h, int vertex, double key, HeapMetrics *m) {
    if (!h || vertex < 0 || vertex >= h->capacity) return;
    if (m) m->inserts++;

    FibNodePool *pool = h->pool;
    int32_t x = (int32_t)vertex;                // Dùng chính chỉ số đỉnh làm chỉ số trong mảng
    pool[x].key = key;
    pool[x].vertex = x;
    pool[x].parent = FIB_NIL;
    pool[x].child = FIB_NIL;
    pool[x].left = x;
    pool[x].right = x;
    pool[x].degree = 0;
    pool[x].mark = 0;
    pool[x].in_heap = 1;

    if (h->min_idx == FIB_NIL) {
        h->min_idx = x;
    } else {
        pool_list_insert_before(pool, h->min_idx, x, m);
        if (m) m->key_comparisons++;
        if (pool[x].key < pool[h->min_idx].key) {
            h->min_idx = x;
        }
    }
    h->n++;
    h->num_trees++;
}

// Rút nút nhỏ nhất và gọi pool_consolidate - O(log V) khấu hao
int fib_pool_extract_min(FibHeapPool *h, double *out_key, HeapMetrics *m) {
    if (!h || h->min_idx == FIB_NIL) {
        if (out_key) *out_key = DIST_INF;
        return -1;
    }
    if (m) m->extract_mins++;

    FibNodePool *pool = h->pool;
    int32_t z = h->min_idx;
    if (out_key) *out_key = pool[z].key;

    if (pool[z].child != FIB_NIL) {             // Đưa toàn bộ con của z lên danh sách gốc
        int deg = (int)pool[z].degree;
        int32_t c = pool[z].child;
        for (int i = 0; i < deg; i++) {
            int32_t next_c = pool[c].right;
            pool_add_to_root_list(h, c, m);
            c = next_c;
        }
        pool[z].child = FIB_NIL;
        pool[z].degree = 0;
    }

    int32_t right_of_z = pool[z].right;
    pool_list_remove(pool, z, m);               // Gỡ z khỏi danh sách gốc
    pool[z].in_heap = 0;                        // Đánh dấu đỉnh z đã rời khỏi Heap
    h->num_trees--;
    h->n--;

    if (z == right_of_z || h->n == 0) {
        h->min_idx = FIB_NIL;
        h->num_trees = 0;
    } else {
        h->min_idx = right_of_z;
        pool_consolidate(h, m);                 // Hợp nhất cây cùng bậc
    }
    return (int)z;
}

// Giảm khóa đỉnh vertex trực tiếp trên ô pool[vertex] - O(1) khấu hao
void fib_pool_decrease_key(FibHeapPool *h, int vertex, double new_key, HeapMetrics *m) {
    if (!h || vertex < 0 || vertex >= h->capacity) return;
    FibNodePool *pool = h->pool;
    int32_t x = (int32_t)vertex;                // Không cần mảng con trỏ tra cứu phụ!
    if (!pool[x].in_heap || new_key >= pool[x].key) return;

    if (m) m->decrease_keys++;
    pool[x].key = new_key;
    int32_t y = pool[x].parent;

    if (y != FIB_NIL) {                         // Kiểm tra vi phạm thứ tự đống với cha y
        if (m) m->key_comparisons++;
        if (pool[x].key < pool[y].key) {
            pool_cut(h, x, y, m);               // Cắt x lên gốc
            pool_cascading_cut(h, y, m);        // Cắt dây chuyền nếu cần
        }
    }

    if (h->min_idx != FIB_NIL) {                // Cập nhật chỉ số min_idx nếu x nhỏ nhất
        if (m) m->key_comparisons++;
        if (pool[x].key < pool[h->min_idx].key) {
            h->min_idx = x;
        }
    }
}
