#include "fib_heap.h"
#include <stdlib.h>

#define FIB_MAX_DEGREE 64  // Đủ lớn cho đồ thị tới hàng nghìn tỷ đỉnh vì D(n) <= floor(log_phi(n))

// Chèn nút x vào ngay bên trái nút anchor trong danh sách liên kết kép vòng tròn - O(1)
static inline void fib_list_insert_before(FibNode *anchor, FibNode *x, HeapMetrics *m) {
    x->left = anchor->left;         // Trái của x nối với nút đứng trước anchor
    x->right = anchor;              // Phải của x nối tới anchor
    anchor->left->right = x;        // Nút đứng trước anchor trỏ phải sang x
    anchor->left = x;               // Nút anchor trỏ trái về x
    if (m) m->swaps_or_links++;     // Ghi nhận 1 thao tác nối danh sách
}

// Tách nút x ra khỏi danh sách liên kết kép vòng tròn hiện tại - O(1)
static inline void fib_list_remove(FibNode *x, HeapMetrics *m) {
    x->left->right = x->right;      // Nút bên trái nối thẳng sang nút bên phải
    x->right->left = x->left;       // Nút bên phải nối thẳng về nút bên trái
    x->left = x;                    // Cô lập x thành danh sách vòng 1 phần tử
    x->right = x;
    if (m) m->swaps_or_links++;     // Ghi nhận 1 thao tác gỡ liên kết
}

// Đưa nút x lên danh sách các cây gốc của Heap H - O(1)
static void fib_add_to_root_list(FibHeap *h, FibNode *x, HeapMetrics *m) {
    x->parent = NULL;               // Nút gốc không có nút cha
    if (x->mark) {                  // Nút gốc không bao giờ mang dấu mark = 1
        x->mark = 0;                // Xóa cờ đánh dấu
        h->num_marked--;            // Giảm số nút bị đánh dấu m(H) đi 1
    }
    if (h->min == NULL) {           // Nếu danh sách gốc đang rỗng
        x->left = x;                // Tự trỏ vòng vào chính nó
        x->right = x;
        h->min = x;                 // Đặt min[H] trỏ vào x
    } else {
        fib_list_insert_before(h->min, x, m);  // Chèn x vào cạnh min[H]
    }
    h->num_trees++;                 // Tăng số cây gốc t(H) lên 1
}

// Thủ tục FIB-HEAP-LINK(H, y, x): gắn gốc y làm con của gốc x (khi hai gốc cùng bậc) - O(1)
static void fib_heap_link(FibHeap *h, FibNode *y, FibNode *x, HeapMetrics *m) {
    fib_list_remove(y, m);          // Bước 1: Gỡ y khỏi danh sách các gốc của H
    h->num_trees--;                 // Số cây gốc t(H) giảm đi 1

    y->parent = x;                  // Bước 2: Gán x làm cha của y
    if (x->child == NULL) {         // Nếu x chưa có nút con nào
        x->child = y;               // Đặt y làm đại diện danh sách con của x
        y->left = y;
        y->right = y;
    } else {
        fib_list_insert_before(x->child, y, m); // Nối y vào danh sách vòng các con của x
    }
    x->degree++;                    // Tăng bậc của x thêm 1
    if (y->mark) {                  // Bước 3: Đặt lại mark[y] = FALSE theo đúng CLRS
        y->mark = 0;
        h->num_marked--;
    }
}

// Thủ tục CONSOLIDATE(H): hợp nhất mọi cặp cây gốc cùng bậc sao cho bậc các gốc đôi một khác nhau
static void fib_heap_consolidate(FibHeap *h, HeapMetrics *m) {
    FibNode *A[FIB_MAX_DEGREE];     // Mảng phụ A[d] lưu gốc có bậc d đã gặp
    for (int i = 0; i < FIB_MAX_DEGREE; i++) {
        A[i] = NULL;                // Khởi tạo toàn bộ bảng bậc bằng NULL
    }

    int root_count = h->num_trees;  // Lấy tổng số cây hiện đang nằm ở danh sách gốc
    if (root_count <= 0 || h->min == NULL) return;

    // Chụp trước danh sách con trỏ gốc vào mảng tạm để tránh lặp vô tận khi FIB-HEAP-LINK sửa con trỏ
    FibNode *stack_buf[256];
    FibNode **roots = (root_count <= 256)
                          ? stack_buf
                          : (FibNode **)malloc((size_t)root_count * sizeof(FibNode *));
    FibNode *curr = h->min;
    for (int i = 0; i < root_count; i++) {
        roots[i] = curr;            // Lưu lần lượt từng gốc trước khi biến đổi cấu trúc
        curr = curr->right;
    }

    // Duyệt qua từng gốc w đã chụp để ghép các cây trùng bậc
    for (int i = 0; i < root_count; i++) {
        FibNode *x = roots[i];      // Xét gốc x hiện tại
        int d = (int)x->degree;     // Lấy bậc hiện tại d của x
        if (m) m->consolidates++;   // Đếm 1 bước xử lý trong CONSOLIDATE

        while (d < FIB_MAX_DEGREE && A[d] != NULL) { // Đã có một gốc y khác mang cùng bậc d
            FibNode *y = A[d];
            if (m) m->key_comparisons++;             // So sánh khóa giữa x và y
            if (x->key > y->key) {                   // Đảm bảo x luôn là gốc có khóa nhỏ hơn
                FibNode *tmp = x;
                x = y;
                y = tmp;
            }
            fib_heap_link(h, y, x, m);               // Gắn gốc khóa lớn (y) làm con gốc khóa nhỏ (x)
            A[d] = NULL;                             // Ô bậc d trở thành trống
            d++;                                     // Bậc mới của x tăng thêm 1, tiếp tục kiểm tra
            if (m) m->consolidates++;
        }
        if (d < FIB_MAX_DEGREE) {
            A[d] = x;                                // Ghi nhận x là cây duy nhất có bậc d
        }
    }

    if (roots != stack_buf) {
        free(roots);                // Giải phóng mảng tạm nếu cấp phát động
    }

    // Xây dựng lại danh sách gốc vòng tròn và tìm lại con trỏ min[H] từ mảng A[]
    h->min = NULL;
    h->num_trees = 0;
    for (int i = 0; i < FIB_MAX_DEGREE; i++) {
        if (A[i] != NULL) {
            FibNode *node = A[i];
            node->parent = NULL;
            if (h->min == NULL) {
                node->left = node;
                node->right = node;
                h->min = node;
            } else {
                fib_list_insert_before(h->min, node, m);
                if (m) m->key_comparisons++;
                if (node->key < h->min->key) {       // Cập nhật min[H] nếu tìm thấy gốc nhỏ hơn
                    h->min = node;
                }
            }
            h->num_trees++;
        }
    }
}

// Thủ tục CUT(H, x, y): cắt liên kết giữa con x và cha y, đưa x lên danh sách gốc - O(1)
static void fib_heap_cut(FibHeap *h, FibNode *x, FibNode *y, HeapMetrics *m) {
    if (m) m->cuts++;               // Đếm 1 lần cắt nút

    // Bắt buộc cập nhật y->child TRƯỚC khi gỡ x để tránh y->child trỏ nhầm lên danh sách gốc
    if (y->child == x) {
        y->child = (x->right == x) ? NULL : x->right;
    }
    fib_list_remove(x, m);          // Tháo x khỏi danh sách con của y
    y->degree--;                    // Giảm bậc của nút cha y đi 1

    fib_add_to_root_list(h, x, m);  // Đưa x lên danh sách gốc (tự đặt p[x]=NULL, mark[x]=0)
}

// Thủ tục CASCADING-CUT(H, y): kiểm tra đánh dấu nút cha y, nếu y mất con thứ 2 thì cắt tiếp lên gốc
static void fib_heap_cascading_cut(FibHeap *h, FibNode *y, HeapMetrics *m) {
    FibNode *z = y->parent;         // Lấy nút cha z của y
    while (z != NULL) {             // Chỉ xử lý khi y chưa phải là nút gốc
        if (!y->mark) {             // Nếu y chưa từng mất con (mark == FALSE)
            y->mark = 1;            // Đánh dấu y (tô đen) và dừng vòng lặp
            h->num_marked++;        // Tăng số nút bị đánh dấu m(H) lên 1
            break;
        } else {                    // Nếu y đã từng mất con trước đó (mark == TRUE)
            if (m) m->cascading_cuts++; // Ghi nhận 1 lần cắt dây chuyền
            fib_heap_cut(h, y, z, m);   // Cắt y khỏi cha z đưa lên danh sách gốc
            y = z;                      // Tiếp tục kiểm tra ngược lên nút cha z
            z = y->parent;
        }
    }
}

// Khởi tạo Fibonacci Heap rỗng (MAKE-FIB-HEAP) - O(1)
FibHeap *fib_heap_create(int capacity, HeapMetrics *m) {
    FibHeap *h = (FibHeap *)calloc(1, sizeof(FibHeap));
    if (!h) return NULL;
    h->nodes_by_v = (FibNode **)calloc((size_t)capacity, sizeof(FibNode *));
    if (!h->nodes_by_v) {
        free(h);
        return NULL;
    }
    h->capacity = capacity;

    if (m) {
        m->bytes_per_node = sizeof(FibNode);
        size_t base_mem = sizeof(FibHeap) + (size_t)capacity * sizeof(FibNode *);
        if (base_mem > m->peak_memory_bytes) {
            m->peak_memory_bytes = base_mem;
        }
    }
    return h;
}

// Giải phóng toàn bộ các nút còn lại và cấu trúc quản lý Heap
void fib_heap_free(FibHeap *h) {
    if (!h) return;
    if (h->nodes_by_v) {
        for (int i = 0; i < h->capacity; i++) {
            if (h->nodes_by_v[i] != NULL) {
                free(h->nodes_by_v[i]);
            }
        }
        free(h->nodes_by_v);
    }
    free(h);
}

int fib_heap_is_empty(const FibHeap *h) {
    return (!h || h->n == 0);
}

// Tính giá trị hàm thế năng Phi(H) = t(H) + 2 * m(H) theo Slide Bài giảng 9
int fib_heap_potential(const FibHeap *h) {
    if (!h) return 0;
    return h->num_trees + 2 * h->num_marked;
}

// Thủ tục FIB-HEAP-INSERT(H, x): chèn lười nút mới trực tiếp vào danh sách gốc - O(1)
FibNode *fib_heap_insert(FibHeap *h, int vertex, double key, HeapMetrics *m) {
    if (!h || vertex < 0 || vertex >= h->capacity) return NULL;
    if (m) m->inserts++;

    FibNode *x = (FibNode *)malloc(sizeof(FibNode)); // Cấp phát động 1 nút 48 byte trên Heap RAM
    if (!x) return NULL;
    x->key = key;
    x->vertex = vertex;
    x->degree = 0;
    x->mark = 0;
    x->parent = NULL;
    x->child = NULL;
    x->left = x;
    x->right = x;

    h->nodes_by_v[vertex] = x;      // Lưu con trỏ để Decrease-Key truy cập trực tiếp trong O(1)

    if (h->min == NULL) {
        h->min = x;                 // Heap đang rỗng -> x là gốc nhỏ nhất duy nhất
    } else {
        fib_list_insert_before(h->min, x, m); // Nối x vào danh sách gốc
        if (m) m->key_comparisons++;
        if (x->key < h->min->key) { // Cập nhật min[H] nếu khóa của x nhỏ hơn
            h->min = x;
        }
    }
    h->n++;                         // Tăng tổng số nút n(H)
    h->num_trees++;                 // Tăng số cây gốc t(H)

    if (m) {
        // Cộng thêm ~16 byte metadata của trình cấp phát động malloc trên hệ thống 64-bit
        size_t cur_mem = sizeof(FibHeap)
                       + (size_t)h->capacity * sizeof(FibNode *)
                       + (size_t)h->n * (sizeof(FibNode) + 16);
        if (cur_mem > m->peak_memory_bytes) {
            m->peak_memory_bytes = cur_mem;
        }
    }
    return x;
}

FibNode *fib_heap_minimum(const FibHeap *h) {
    return h ? h->min : NULL;
}

// Thủ tục FIB-HEAP-EXTRACT-MIN(H): rút nút nhỏ nhất và hợp nhất cây - O(log V) khấu hao
int fib_heap_extract_min(FibHeap *h, double *out_key, HeapMetrics *m) {
    if (!h || h->min == NULL) {
        if (out_key) *out_key = DIST_INF;
        return -1;
    }
    if (m) m->extract_mins++;

    FibNode *z = h->min;            // Lấy nút gốc nhỏ nhất z = min[H]
    int min_v = z->vertex;
    if (out_key) *out_key = z->key;

    // Đưa từng nút con của z lên danh sách gốc (lưu next_c trước vì con trỏ right sẽ bị đổi!)
    if (z->child != NULL) {
        int deg = (int)z->degree;
        FibNode *c = z->child;
        for (int i = 0; i < deg; i++) {
            FibNode *next_c = c->right;
            fib_add_to_root_list(h, c, m);
            c = next_c;
        }
        z->child = NULL;
        z->degree = 0;
    }

    // Gỡ nút z khỏi danh sách gốc
    FibNode *right_of_z = z->right;
    fib_list_remove(z, m);
    h->num_trees--;
    h->n--;
    h->nodes_by_v[min_v] = NULL;    // Xóa đăng ký tra cứu của đỉnh đã rút

    if (z == right_of_z || h->n == 0) {
        h->min = NULL;              // Heap trở thành rỗng
        h->num_trees = 0;
    } else {
        h->min = right_of_z;        // Tạm trỏ min[H] sang gốc kế cận
        fib_heap_consolidate(h, m); // Gọi hợp nhất các cây cùng bậc và cập nhật min[H] chuẩn
    }

    free(z);                        // Giải phóng vùng nhớ của nút z đã tách ra
    return min_v;
}

// Thủ tục FIB-HEAP-DECREASE-KEY(H, v, new_key): giảm khóa nút - O(1) khấu hao
void fib_heap_decrease_key(FibHeap *h, int vertex, double new_key, HeapMetrics *m) {
    if (!h || vertex < 0 || vertex >= h->capacity) return;
    FibNode *x = h->nodes_by_v[vertex];     // Tra cứu trực tiếp nút x trong O(1)
    if (!x || new_key >= x->key) return;    // Bỏ qua nếu nút không tồn tại hoặc khóa không giảm

    if (m) m->decrease_keys++;              // Đếm 1 lần gọi Decrease-Key
    x->key = new_key;                       // Gán giá trị khóa mới nhỏ hơn
    FibNode *y = x->parent;                 // Kiểm tra nút cha y của x

    if (y != NULL) {                        // Nếu x không phải là nút gốc
        if (m) m->key_comparisons++;
        if (x->key < y->key) {              // Vi phạm tính chất Min-Heap với cha y
            fib_heap_cut(h, x, y, m);       // Cắt x khỏi y đưa lên danh sách gốc
            fib_heap_cascading_cut(h, y, m);// Kiểm tra cắt dây chuyền ngược lên tổ tiên của y
        }
    }

    if (h->min != NULL) {                   // Cập nhật con trỏ min[H] nếu x trở thành nhỏ nhất
        if (m) m->key_comparisons++;
        if (x->key < h->min->key) {
            h->min = x;
        }
    }
}
