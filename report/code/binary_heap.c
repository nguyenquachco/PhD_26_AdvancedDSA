#include "binary_heap.h"
#include <stdlib.h>

// Hoán đổi hai phần tử tại chỉ số i và j trong mảng data[], đồng thời cập nhật pos[]
static inline void bin_swap(BinaryHeap *h, int i, int j, HeapMetrics *m) {
    BinHeapNode tmp = h->data[i];       // Lưu tạm phần tử ở vị trí i
    h->data[i] = h->data[j];            // Đưa phần tử j về vị trí i
    h->data[j] = tmp;                   // Đưa phần tử tạm (cũ ở i) về vị trí j

    h->pos[h->data[i].vertex] = i;      // Cập nhật vị trí mới cho đỉnh vừa chuyển tới ô i
    h->pos[h->data[j].vertex] = j;      // Cập nhật vị trí mới cho đỉnh vừa chuyển tới ô j

    if (m) m->swaps_or_links++;         // Tăng bộ đếm số lần hoán đổi phục vụ đo hiệu năng
}

// Vun đống ngược lên trên (Sift-Up / Bubble-Up): khôi phục tính chất Min-Heap khi khóa giảm - O(log V)
static void bin_sift_up(BinaryHeap *h, int idx, HeapMetrics *m) {
    while (idx > 0) {                               // Lặp khi nút hiện tại chưa leo tới gốc (chỉ số 0)
        int parent = (idx - 1) >> 1;                // Tính chỉ số nút cha: (idx - 1) / 2
        if (m) m->key_comparisons++;                // Ghi nhận 1 phép so sánh khóa
        if (h->data[idx].key < h->data[parent].key) {
            bin_swap(h, idx, parent, m);            // Nút con nhỏ hơn nút cha -> đổi chỗ lên trên
            idx = parent;                           // Tiếp tục kiểm tra ở vị trí cha mới
        } else {
            break;                                  // Đã thỏa thứ tự Min-Heap -> dừng sớm
        }
    }
}

// Vun đống xuôi xuống dưới (Sift-Down / Heapify): khôi phục Min-Heap sau khi rút gốc - O(log V)
static void bin_sift_down(BinaryHeap *h, int idx, HeapMetrics *m) {
    while (1) {
        int left = (idx << 1) + 1;                  // Chỉ số con trái: 2 * idx + 1
        int right = left + 1;                       // Chỉ số con phải: 2 * idx + 2
        int smallest = idx;                         // Giả sử nút hiện tại có khóa nhỏ nhất

        if (left < h->size) {                       // Kiểm tra nếu có con trái
            if (m) m->key_comparisons++;            // Ghi nhận 1 phép so sánh khóa
            if (h->data[left].key < h->data[smallest].key) {
                smallest = left;                    // Con trái nhỏ hơn -> cập nhật ứng viên nhỏ nhất
            }
        }
        if (right < h->size) {                      // Kiểm tra nếu có con phải
            if (m) m->key_comparisons++;            // Ghi nhận 1 phép so sánh khóa
            if (h->data[right].key < h->data[smallest].key) {
                smallest = right;                   // Con phải nhỏ hơn -> cập nhật ứng viên nhỏ nhất
            }
        }
        if (smallest != idx) {                      // Nếu một trong hai con nhỏ hơn nút cha
            bin_swap(h, idx, smallest, m);          // Đổi chỗ nút hiện tại với con nhỏ hơn
            idx = smallest;                         // Tiếp tục đẩy xuống tầng tiếp theo
        } else {
            break;                                  // Nút hiện tại đã nhỏ hơn cả hai con -> dừng
        }
    }
}

// Khởi tạo Binary Min-Heap rỗng với sức chứa capacity (bằng V)
BinaryHeap *bin_heap_create(int capacity, HeapMetrics *m) {
    BinaryHeap *h = (BinaryHeap *)malloc(sizeof(BinaryHeap));
    if (!h) return NULL;

    h->data = (BinHeapNode *)malloc((size_t)capacity * sizeof(BinHeapNode));
    h->pos = (int *)malloc((size_t)capacity * sizeof(int));
    if (!h->data || !h->pos) {
        bin_heap_free(h);
        return NULL;
    }

    h->size = 0;                                    // Ban đầu Heap chưa có phần tử nào
    h->capacity = capacity;                         // Lưu sức chứa tối đa
    for (int i = 0; i < capacity; i++) {
        h->pos[i] = -1;                             // Đánh dấu mọi đỉnh đều chưa nằm trong Heap
    }

    if (m) {
        // Mỗi đỉnh chiếm 1 ô BinHeapNode (16B) + 1 ô int trong pos[] (4B) = 20 byte
        m->bytes_per_node = sizeof(BinHeapNode) + sizeof(int);
        size_t total_mem = sizeof(BinaryHeap)
                         + (size_t)capacity * sizeof(BinHeapNode)
                         + (size_t)capacity * sizeof(int);
        if (total_mem > m->peak_memory_bytes) {
            m->peak_memory_bytes = total_mem;
        }
    }
    return h;
}

// Giải phóng toàn bộ bộ nhớ cấp phát cho Binary Heap
void bin_heap_free(BinaryHeap *h) {
    if (!h) return;
    free(h->data);
    free(h->pos);
    free(h);
}

// Kiểm tra Heap có rỗng hay không
int bin_heap_is_empty(const BinaryHeap *h) {
    return (!h || h->size == 0);
}

// Kiểm tra đỉnh vertex có đang nằm trong Heap hay không nhờ mảng pos[] trong O(1)
int bin_heap_contains(const BinaryHeap *h, int vertex) {
    if (!h || vertex < 0 || vertex >= h->capacity) return 0;
    return h->pos[vertex] != -1;
}

// Chèn đỉnh mới (vertex, key) vào cuối mảng rồi gọi Sift-Up - O(log V)
void bin_heap_insert(BinaryHeap *h, int vertex, double key, HeapMetrics *m) {
    if (!h || h->size >= h->capacity) return;       // Tránh tràn mảng nếu vượt sức chứa
    if (m) m->inserts++;                            // Đếm 1 lần gọi Insert

    int idx = h->size++;                            // Lấy vị trí cuối mảng và tăng kích thước lên 1
    h->data[idx].vertex = vertex;                   // Gán chỉ số đỉnh tại ô cuối
    h->data[idx].key = key;                         // Gán khóa khoảng cách ban đầu
    h->pos[vertex] = idx;                           // Ghi nhận vị trí hiện tại của đỉnh trong mảng

    bin_sift_up(h, idx, m);                         // Vun ngược lên để giữ đúng tính chất Min-Heap
}

// Rút và trả về nút có khóa nhỏ nhất tại gốc (data[0]) - O(log V)
BinHeapNode bin_heap_extract_min(BinaryHeap *h, HeapMetrics *m) {
    BinHeapNode res = {-1, DIST_INF};
    if (!h || h->size == 0) return res;             // Trả về rỗng nếu Heap không còn phần tử
    if (m) m->extract_mins++;                       // Đếm 1 lần gọi Extract-Min

    res = h->data[0];                               // Lưu lại nút nhỏ nhất ở gốc để trả về
    h->pos[res.vertex] = -1;                        // Đánh dấu đỉnh gốc đã rời khỏi Heap

    h->size--;                                      // Giảm kích thước Heap đi 1
    if (h->size > 0) {                              // Nếu Heap vẫn còn phần tử
        h->data[0] = h->data[h->size];              // Đưa phần tử lá cuối cùng lên thay thế gốc
        h->pos[h->data[0].vertex] = 0;              // Cập nhật lại vị trí mới (= 0) cho phần tử đó
        if (m) m->swaps_or_links++;                 // Tính 1 thao tác di chuyển phần tử
        bin_sift_down(h, 0, m);                     // Vun xuôi xuống để khôi phục thứ tự Min-Heap
    }
    return res;
}

// Giảm khóa của đỉnh vertex xuống giá trị mới new_key - O(log V)
void bin_heap_decrease_key(BinaryHeap *h, int vertex, double new_key, HeapMetrics *m) {
    if (!h || vertex < 0 || vertex >= h->capacity) return;
    int idx = h->pos[vertex];                       // Tra cứu vị trí của đỉnh trong O(1) qua pos[]
    if (idx < 0 || idx >= h->size) return;          // Bỏ qua nếu đỉnh không nằm trong Heap
    if (new_key >= h->data[idx].key) return;        // Chỉ giảm khi khóa mới thực sự nhỏ hơn

    if (m) m->decrease_keys++;                      // Đếm 1 lần gọi Decrease-Key thực sự
    h->data[idx].key = new_key;                     // Cập nhật khóa mới tại chỗ
    bin_sift_up(h, idx, m);                         // Vun ngược lên trên vì khóa vừa giảm
}
