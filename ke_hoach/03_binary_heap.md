# Bước 03 — Binary Heap (`engine/binary_heap.h / .c`)

**Mục tiêu:** cài Binary Heap tối thiểu có `decrease-key`, chú thích chi tiết, kèm bộ đếm và kiểm thử ngẫu nhiên.

## 1. Thiết kế

```c
typedef struct { dist_t key; int32_t v; } BHItem;   /* 16 byte (8 + 4 + 4 đệm) */

typedef struct {
    BHItem  *a;      /* mảng heap, gốc ở a[0]; con của i là 2i+1, 2i+2; cha là (i-1)/2 */
    int32_t *pos;    /* pos[v] = vị trí của đỉnh v trong a[], -1 nếu v không ở trong heap */
    int32_t  size;   /* số phần tử hiện có */
    int32_t  cap;    /* = n (số đỉnh) */
    OpStats *st;     /* bộ đếm dùng chung */
} BinaryHeap;
```

**TẠI SAO cần `pos[]`:** `decrease-key(v)` phải biết `v` đang nằm ở đâu trong mảng; không có `pos[]` thì phải tìm tuyến tính O(n). Chi phí: thêm 4 byte/đỉnh, và mỗi lần đổi chỗ phải cập nhật `pos` của 2 phần tử.

**TẠI SAO lưu `key` cùng `v` trong `BHItem`:** khi so sánh cha–con chỉ cần đọc 1 vùng nhớ liên tục (thân thiện cache) thay vì nhảy sang mảng `dist[]`.

Bộ nhớ: `16·n` (a) + `4·n` (pos) = **20 byte/đỉnh** — gọi `stats_alloc` khi cấp phát.

## 2. Hàm

| Hàm | Mô tả | Độ phức tạp |
|---|---|---|
| `void bh_init(BinaryHeap *h, int32_t n, OpStats *st)` | cấp phát, `pos[] = -1` | O(n) |
| `void bh_free(BinaryHeap *h)` | | |
| `int bh_empty(const BinaryHeap *h)` | | O(1) |
| `void bh_insert(BinaryHeap *h, int32_t v, dist_t key)` | đặt ở cuối, `sift_up` | O(log n) |
| `int32_t bh_extract_min(BinaryHeap *h, dist_t *key_out)` | lấy a[0], đưa phần tử cuối lên gốc, `sift_down` | O(log n) |
| `void bh_decrease_key(BinaryHeap *h, int32_t v, dist_t new_key)` | gán khóa mới, `sift_up` từ `pos[v]` | O(log n) |
| `static void swap_items(BinaryHeap *h, int32_t i, int32_t j)` | đổi chỗ + cập nhật `pos` + `n_move++` | O(1) |
| `static void sift_up(BinaryHeap *h, int32_t i)` | khi khóa a[i] < khóa cha: đổi chỗ, đi lên | ≤ ⌊log₂n⌋ bước |
| `static void sift_down(BinaryHeap *h, int32_t i)` | chọn con nhỏ hơn; nếu nhỏ hơn a[i] thì đổi chỗ, đi xuống | ≤ ⌊log₂n⌋ bước |
| `void bh_snapshot_json(const BinaryHeap *h, FILE *f)` | in `{"type":"binary","items":[[v,key],...]}` (v là chỉ số từ 0; GUI đổi sang tên đỉnh) | dùng cho trace |

Đếm: mỗi lần so sánh 2 khóa `n_compare++`; mỗi lần đổi chỗ `n_move++`; `n_insert/n_extract/n_decrease` tăng trong các hàm public tương ứng.

**Chọn cách đổi chỗ (swap) thay vì kỹ thuật "lỗ hổng" (hole)** — đơn giản, dễ giải thích; ghi trong báo cáo rằng kỹ thuật "hole" có thể giảm ~1/2 số lần ghi nhưng không đổi độ phức tạp.

## 3. Chú thích bắt buộc trong mã (ví dụ cho `sift_up`)

```c
/* sift_up: đẩy phần tử ở vị trí i đi lên cho tới khi thỏa tính chất heap.
 * Tính chất heap (min-heap): khóa của mỗi nút <= khóa của các con nó.
 * Khi khóa a[i] vừa bị GIẢM (insert hoặc decrease-key), chỉ có thể vi phạm với CHA của i,
 * TẠI SAO: các con của i vốn >= khóa cũ của i > khóa mới, nên phía dưới vẫn đúng.
 * Mỗi vòng lặp đi lên 1 tầng; cây có ⌊log2 n⌋ tầng ⇒ O(log n). */
```

## 4. Kiểm thử (đưa vào `selftest.c` ở bước 05, nhưng viết hàm ngay bây giờ)

`int test_bh_random(uint64_t seed, int n, int ops)`:
- Mô hình đối chiếu "ngây thơ": mảng `ref_key[v]` + cờ `in[v]`; `extract_min` duyệt tuyến tính.
- Lặp `ops` = 200 000 thao tác ngẫu nhiên: 40% insert (đỉnh chưa có), 30% decrease-key (giảm khóa ngẫu nhiên), 30% extract-min. Mỗi extract-min: **khóa** trả về phải bằng min của mô hình (đỉnh có thể khác nếu trùng khóa → so khóa, rồi kiểm `ref_key[v] == key`).
- Sau mỗi 1 000 thao tác gọi `bh_check(h)`: kiểm tra tính chất heap trên toàn mảng và `pos[a[i].v] == i`.
- Trả về 0 nếu đúng.

## 5. Kết quả cần đạt
- [ ] Biên dịch không cảnh báo.
- [ ] `test_bh_random` pass với 5 seed khác nhau, n = 1 000 và n = 100 000.
- [ ] Mã có chú thích đầu file, đầu hàm, từng bước, có ít nhất 3 chỗ `TẠI SAO`.

## 6. Lưu ý / bẫy
- `decrease_key` với khóa mới **lớn hơn** khóa cũ là lỗi lập trình → `assert` hoặc in `ERROR` và thoát.
- `(i-1)/2` với `i = 0` cho 0 trong C (không âm) nhưng vòng lặp phải dừng ở `i > 0`.
- Khi extract phần tử cuối cùng (size = 1) đừng `sift_down`.
- Đặt `pos[v] = -1` cho đỉnh vừa bị lấy ra.
