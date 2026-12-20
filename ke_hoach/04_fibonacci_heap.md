# Bước 04 — Fibonacci Heap: bản con trỏ (`fib_heap`) và bản pool chỉ số (`fib_heap_pool`)

**Mục tiêu:** cài 2 phiên bản Fibonacci Heap **cùng cấu trúc hàm, cùng chú thích**, khác nhau duy nhất ở cách tham chiếu nút (con trỏ 64-bit vs chỉ số 32-bit), để báo cáo đặt 2 đoạn mã cạnh nhau.

**Tài liệu gốc:** CLRS (Introduction to Algorithms, 3rd ed.) chương 19; slide `Lecture 9-FiboHeaps.ppt`, `Lecture 12-Prim_Fheap.ppt`.

> Làm **bản con trỏ trước**, kiểm thử pass rồi mới "dịch" sang bản pool. Không làm song song.

## 1. Bản con trỏ — `engine/fib_heap.h / .c`

```c
typedef struct FibNode {
    dist_t key;                         /* 8 byte */
    struct FibNode *parent, *child;     /* 16 byte: cha, MỘT con bất kỳ */
    struct FibNode *left, *right;       /* 16 byte: anh em trong danh sách vòng đôi */
    int32_t vertex;                     /* 4 byte: đỉnh của đồ thị */
    uint8_t degree;                     /* 1 byte: số con (≤ log_φ n < 64) */
    uint8_t mark;                       /* 1 byte: đã mất 1 con kể từ khi thành con của cha hiện tại */
} FibNode;                              /* 46 byte → làm tròn 48 byte */
_Static_assert(sizeof(FibNode) == 48, "FibNode phai 48 byte");

typedef struct {
    FibNode  *min;       /* nút có khóa nhỏ nhất (nằm trong danh sách gốc) */
    int32_t   size;      /* số nút đang có */
    FibNode **node_of;   /* node_of[v] = nút của đỉnh v (NULL nếu không ở trong heap) — cần cho decrease-key */
    FibNode **scratch;   /* mảng tạm n phần tử để chép danh sách gốc khi consolidate */
    OpStats  *st;
} FibHeap;
```

- Mỗi nút được **`malloc` riêng khi insert, `free` khi extract** — đúng cách cài kinh điển (đây là "đối chứng" cho ý tưởng pool).
- Bộ nhớ ghi nhận: `48` byte/nút đang sống (+ ghi chú: `malloc` thực tế còn tốn thêm ~16 byte quản lý/nút, không đếm được chính xác — nêu trong báo cáo), `8·n` cho `node_of`, `8·n` cho `scratch`.

### Các hàm (và chú thích "TẠI SAO" bắt buộc)

| Hàm | Các bước | Độ phức tạp |
|---|---|---|
| `fh_init(h, n, st)`, `fh_free(h)` | `fh_free` phải giải phóng các nút còn lại (duyệt đệ quy hoặc theo `node_of`) | |
| `static list_insert(a, x)` | chèn x vào bên phải a trong danh sách vòng | O(1) |
| `static list_remove(x)` | gỡ x khỏi danh sách vòng, x tự trỏ về chính nó | O(1) |
| `fh_insert(h, v, key)` | tạo nút, chèn vào danh sách gốc, cập nhật `min` | O(1) — TẠI SAO "lười": không sắp xếp gì, dồn việc cho extract-min |
| `fh_extract_min(h, &key)` | (1) lấy `z = min`; (2) chuyển **mọi con** của z lên danh sách gốc (parent = NULL, mark = 0); (3) gỡ z khỏi danh sách gốc; (4) nếu heap rỗng → min = NULL, ngược lại `consolidate`; (5) `free(z)` | O(log n) khấu hao |
| `static consolidate(h)` | (1) **chép danh sách gốc ra `scratch`** rồi mới xử lý; (2) mảng `A[64]` = NULL; (3) với mỗi gốc x: d = degree(x); while A[d] ≠ NULL: y = A[d]; nếu key(y) < key(x) đổi x,y; `link(y, x)`; A[d] = NULL; d++ ; A[d] = x; (4) dựng lại danh sách gốc từ A[], tìm min | TẠI SAO chép: `link` gỡ nút khỏi danh sách gốc trong lúc đang duyệt → con trỏ duyệt bị hỏng. TẠI SAO `A[64]`: bậc tối đa ≤ log_φ n ≈ 1,44·log₂ n < 64 với mọi n < 2^32 |
| `static link(h, y, x)` | gỡ y khỏi danh sách gốc, cho y làm con của x, `x->degree++`, `y->mark = 0`; `n_link++` | O(1) |
| `fh_decrease_key(h, v, k)` | x = node_of[v]; gán key; nếu x có cha y và key(x) < key(y): `cut(x, y)`, `cascading_cut(y)`; cập nhật min | O(1) khấu hao |
| `static cut(h, x, y)` | gỡ x khỏi danh sách con của y (`y->degree--`, sửa `y->child` nếu cần), đưa x lên danh sách gốc, `x->parent = NULL`, `x->mark = 0`; `n_cut++` | O(1) |
| `static cascading_cut(h, y)` | z = y->parent; nếu z ≠ NULL: nếu `!y->mark` → `y->mark = 1`; ngược lại `cut(y, z)`, `n_cascade++`, `cascading_cut(z)` | TẠI SAO đánh dấu: cho phép mỗi nút mất **tối đa 1 con** trước khi bị cắt → bảo đảm cây bậc k có ≥ F(k+2) nút → bậc tối đa O(log n). Viết bằng **vòng lặp** thay vì đệ quy để tránh tràn ngăn xếp |
| `fh_snapshot_json(h, f)` | in `{"type":"fib","min":v,"roots":[cây,...]}`, mỗi cây `{"v":..,"key":..,"mark":0/1,"children":[...]}` (v là chỉ số từ 0) | cho trace |

Đếm `n_compare` ở: so sánh với min khi insert/cuối consolidate/decrease-key, so sánh x–y trong consolidate, so sánh với cha trong decrease-key. Đếm `n_root_scan` = số gốc trong `scratch` mỗi lần consolidate.

## 2. Bản pool — `engine/fib_heap_pool.h / .c`

```c
#define NIL (-1)
typedef struct {
    dist_t  key;                       /* 8 byte */
    int32_t parent, child, left, right;/* 16 byte: CHỈ SỐ trong mảng nodes[], NIL = -1 */
    uint8_t degree, mark;              /* 2 byte */
} FibPoolNode;                         /* 26 byte → làm tròn 32 byte */
_Static_assert(sizeof(FibPoolNode) == 32, "FibPoolNode phai 32 byte");

typedef struct {
    FibPoolNode *nodes;   /* n nút cấp phát MỘT LẦN, liên tục; nút i ⟷ đỉnh i (không cần trường vertex, không cần node_of) */
    int32_t      min;     /* chỉ số nút min, NIL nếu rỗng */
    int32_t      size;
    int32_t     *scratch; /* n phần tử */
    OpStats     *st;
} FibHeapPool;
```

- **TẠI SAO bỏ được `vertex` và `node_of`:** chỉ số nút chính là số hiệu đỉnh.
- **TẠI SAO nhanh hơn (giả thuyết H4):** (1) nút 32 byte → 2 nút/dòng cache 64 byte thay vì 1,33; (2) không gọi `malloc/free` cho từng nút; (3) bộ nhớ liên tục → bộ nạp trước (prefetch) của CPU hiệu quả hơn.
- Bộ nhớ: `32·n` (nodes) + `4·n` (scratch) = **36 byte/đỉnh** (so với ≥ 64 của bản con trỏ).
- Hàm: `fhp_init, fhp_free, fhp_empty, fhp_insert, fhp_extract_min, fhp_decrease_key, fhp_snapshot_json` — **giữ nguyên thứ tự hàm, tên biến, chú thích như bản con trỏ**, chỉ đổi `x->left` thành `N[x].left` (với `FibPoolNode *N = h->nodes;`) và `NULL` thành `NIL`.
- `fhp_insert` không cấp phát: chỉ khởi tạo `nodes[v]` (left = right = v, parent = child = NIL, degree = mark = 0).

## 3. Kiểm thử

- `test_fh_random(seed, n, ops)` và `test_fhp_random(...)`: giống `test_bh_random` (bước 03) — đối chiếu với mô hình ngây thơ.
- `fh_check(h)` / `fhp_check(h)` (gọi định kỳ): với mọi nút — `left->right == x`, `right->left == x`; tính chất heap (key(con) ≥ key(cha)); `degree` = số con thực tế; `min` thực sự nhỏ nhất trong danh sách gốc; tổng số nút = `size`.
- Kiểm thử đặc biệt **cascading cut**: dựng kịch bản cố định: insert 1..16, extract-min (tạo cây bậc 4 qua consolidate), sau đó decrease-key các nút sâu để buộc ít nhất 1 cascading cut; assert `n_cascade ≥ 1` và `fh_check` đúng.

## 4. Kết quả cần đạt
- [ ] 2 static_assert đúng (48 và 32 byte).
- [ ] Kiểm thử ngẫu nhiên pass cho cả 2 bản, 5 seed, n = 1 000 và 100 000, 200 000 thao tác.
- [ ] Kịch bản cascading cut pass.
- [ ] Hai file `.c` có thể đặt cạnh nhau, hàm tương ứng cùng thứ tự, chú thích giống nhau.

## 5. Lưu ý / bẫy (lỗi hay gặp nhất)
1. Quên cập nhật `y->child` khi cắt đúng nút mà `y->child` đang trỏ tới (phải trỏ sang anh em khác, hoặc NULL nếu y hết con).
2. Khi chuyển con của `z` lên danh sách gốc trong extract-min: lưu `next` **trước** khi chèn vì chèn sẽ đổi `right`.
3. `min` trỏ vào nút đã bị `free` → luôn tìm lại min sau consolidate.
4. Extract-min khi heap chỉ có 1 nút và nút đó không có con.
5. `degree` kiểu `uint8_t`: an toàn vì ≤ 45 với n ≤ 2^31; nêu lý do trong chú thích.
6. Bản pool: chỉ số `int32_t` đủ cho n ≤ 2 147 483 647 (road-USA 24 triệu đỉnh — dư).
7. Không dùng đệ quy cho `cascading_cut` và `fh_free` (cây có thể sâu) — dùng vòng lặp / ngăn xếp tự quản.
