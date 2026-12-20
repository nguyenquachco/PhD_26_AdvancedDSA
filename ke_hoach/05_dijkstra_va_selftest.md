# Bước 05 — Dijkstra (3 phiên bản + bản ngây thơ) và bộ kiểm thử `dsp selftest`

**Mục tiêu:** 3 hàm Dijkstra cấu trúc giống hệt nhau; một Dijkstra O(n²) không dùng heap làm "đáp án chuẩn"; lệnh `selftest` gom mọi kiểm thử.

## 1. `engine/dijkstra.h / .c`

```c
typedef struct {
    dist_t  *dist;     /* n phần tử: khoảng cách ngắn nhất từ nguồn */
    int32_t *prev;     /* n phần tử: đỉnh liền trước trên đường đi ngắn nhất (-1 nếu không có) */
    uint8_t *state;    /* n phần tử: 0 = CHƯA GẶP, 1 = ĐANG TRONG HEAP, 2 = ĐÃ CHỐT */
    int32_t  reached;  /* số đỉnh đến được */
} SSSPResult;

void   sssp_alloc(SSSPResult *r, int32_t n);   /* cấp phát 1 lần cho mỗi đồ thị, dùng lại giữa các lần chạy */
void   sssp_free(SSSPResult *r);
uint64_t sssp_checksum(const SSSPResult *r, int32_t n);  /* tổng (dist mod 2^64) của các đỉnh đến được + reached */

double dijkstra_bh (const Graph *g, int32_t src, SSSPResult *r, OpStats *st);  /* trả về thời gian ms */
double dijkstra_fh (const Graph *g, int32_t src, SSSPResult *r, OpStats *st);
double dijkstra_fhp(const Graph *g, int32_t src, SSSPResult *r, OpStats *st);
void   dijkstra_naive(const Graph *g, int32_t src, dist_t *dist_out);   /* O(n²), chỉ dùng kiểm thử */
```

**Mã giả chung** (viết y hệt nhau trong cả 3 hàm, chỉ khác tiền tố heap):

```
t0 = now_ms()
Khởi tạo heap H với dung lượng n                // tính vào thời gian: chi phí cấp phát là một phần chi phí của cấu trúc
for v: dist[v] = ∞, prev[v] = -1, state[v] = CHƯA_GẶP
dist[s] = 0; insert(H, s, 0); state[s] = TRONG_HEAP
while H không rỗng:
    u = extract_min(H); state[u] = ĐÃ_CHỐT; reached++
    for mỗi cung (u, v, w):                      // n_relax_scan++
        if state[v] == ĐÃ_CHỐT: continue          // TẠI SAO: dist[v] đã tối ưu (định lý Dijkstra), không thể cải thiện
        nd = dist[u] + w
        if nd < dist[v]:                           // NỚI LỎNG (relax) thành công
            dist[v] = nd; prev[v] = u
            if state[v] == CHƯA_GẶP: insert(H, v, nd); state[v] = TRONG_HEAP
            else:                    decrease_key(H, v, nd)
Giải phóng heap; return now_ms() - t0
```

Chú thích bắt buộc trong mã: bất biến của vòng lặp ("mọi đỉnh ĐÃ CHỐT có dist đúng bằng khoảng cách ngắn nhất"), lý do chèn-khi-gặp (D8), lý do trọng số phải không âm.

`dijkstra_naive`: mảng `dist`, `done`; mỗi vòng tìm đỉnh chưa chốt có dist nhỏ nhất bằng duyệt tuyến tính. Đây cũng là "phương pháp thông thường O(n²)" để nêu trong báo cáo (khó khăn khi n lớn: n = 24 triệu → ~5,7·10^14 phép toán).

## 2. `engine/selftest.c` — hàm `int run_selftest(void)`

Chạy lần lượt, mỗi mục in `LOG [PASS] ...` hoặc `LOG [FAIL] ...`, cuối cùng `DONE selftest ok` (mã thoát 0) hoặc mã thoát 1:

1. Heap ngẫu nhiên: `test_bh_random`, `test_fh_random`, `test_fhp_random` (n = 1 000 và 100 000; 5 seed).
2. Kịch bản cascading cut cho `fh` và `fhp`.
3. **Ví dụ giáo trình**: đọc `data/small/giao_trinh.txt`, nguồn = chỉ số 0 (đỉnh tên "1") → `dist = [0, 3, 2, 8, 10, 13]` với cả 3 heap. (Nếu file không tồn tại thì dựng trực tiếp từ mảng cạnh trong mã — để selftest không phụ thuộc thư mục làm việc.)
4. **Đối chiếu ngẫu nhiên:** 300 đồ thị ngẫu nhiên nhỏ (n ∈ [2, 300], m ngẫu nhiên, trọng số 1..100, có cả đồ thị không liên thông), nguồn ngẫu nhiên → `dist` của 3 heap == `dijkstra_naive`.
5. (Thêm ở bước 06) Kiểm tra tính chất đồ thị đối kháng.

Nối vào `main.c`: `dsp selftest`. Thêm dòng `bin\dsp.exe selftest` vào cuối `build.bat`.

## 3. Kết quả cần đạt
- [ ] `bin\dsp.exe selftest` → tất cả PASS, thời gian < 30 s.
- [ ] Sửa cố ý 1 lỗi (ví dụ bỏ `cascading_cut`) thì selftest phải FAIL ít nhất 1 mục (tự kiểm tra rồi hoàn nguyên) — chứng tỏ kiểm thử có tác dụng.
- [ ] 3 hàm Dijkstra khi đặt cạnh nhau chỉ khác tên kiểu heap và tên hàm heap.

## 4. Lưu ý / bẫy
- `dist[u] + w` có thể tràn nếu `dist[u] = ∞` — không xảy ra vì chỉ duyệt từ đỉnh đã extract (dist hữu hạn), ghi chú điều này.
- Trùng khóa: các heap có thể trả về **đỉnh khác nhau** khi khóa bằng nhau → `prev` có thể khác nhau nhưng `dist` phải giống hệt. Vì vậy checksum chỉ dựa trên `dist` và `reached`.
- `state` dùng `uint8_t` (1 byte/đỉnh) cho gọn.
