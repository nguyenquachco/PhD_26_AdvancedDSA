# Bước 02 — Đồ thị CSR, đọc/ghi file định dạng chuẩn, thống kê, đồ thị nhỏ

**Mục tiêu:** đọc được mọi file đồ thị (định dạng chuẩn, mục 6 file 00) vào cấu trúc CSR và in thống kê; có các đồ thị nhỏ trong `data/small/`.

**Đọc trước:** `00` mục 3 (D6, D13, D14), mục 6, mục 8.

> Dữ liệu thực **đã được tải và chuẩn hóa sẵn** (mục 4) bằng `tools/prepare_real_data.py`. Bước này **không** cần viết bộ đọc `.mtx`, `.gr`, CSV nào trong C.

## 1. `engine/graph.h / graph.c`

```c
typedef struct { int32_t u, v; dist_t w; } Edge;      /* cạnh vô hướng, chỉ số từ 0 */

typedef struct {
    int32_t  n;          /* số đỉnh */
    int64_t  m;          /* số cạnh VÔ HƯỚNG (mỗi cạnh lưu 2 cung trong CSR) */
    int64_t *offset;     /* n+1 phần tử: cung của đỉnh u nằm ở [offset[u], offset[u+1]) */
    int32_t *adj;        /* 2m phần tử: đỉnh kề */
    dist_t  *w;          /* 2m phần tử: trọng số tương ứng */
    double  *x, *y;      /* tọa độ (có thể NULL) — chỉ dùng để vẽ/sinh */
} Graph;
```

Hàm cần có:

| Hàm | Việc làm | Ghi chú |
|---|---|---|
| `Graph *graph_from_edges(int32_t n, Edge *e, int64_t m)` | Xây CSR bằng **đếm bậc → cộng dồn → điền** (counting sort) | O(n + m). Chú thích từng bước. Mỗi cạnh u–v sinh 2 cung u→v và v→u |
| `int64_t graph_dedup(Graph *g)` | Với mỗi đỉnh, sắp xếp đoạn kề theo đỉnh đích (`qsort`), gộp cung trùng (giữ trọng số nhỏ nhất), nén lại mảng, cập nhật `offset`, `m`. Trả về số cạnh bị loại | Dùng cho đồ thị **sinh ngẫu nhiên** (dữ liệu thực đã sạch). TẠI SAO giữ min: đường ngắn nhất chỉ dùng cạnh nhẹ nhất |
| `size_t graph_bytes(const Graph *g)` | Bộ nhớ CSR (byte) | |
| `void graph_free(Graph *g)` | | |
| `int32_t graph_components(const Graph *g, int32_t *comp_id, int32_t *largest_id, int32_t *largest_size)` | BFS bằng mảng hàng đợi, trả về số thành phần liên thông | Đồ thị sinh ngẫu nhiên vẫn cần kiểm tra; dữ liệu thực đã chỉ còn 1 thành phần |
| `void graph_print_stats_json(const Graph *g, double load_ms, int64_t dup_removed)` | In 1 dòng `GRAPH {...}` | Xem dưới |

**Thống kê `GRAPH` (JSON 1 dòng)** — GUI hiển thị nguyên các trường này:
`n, m, avg_deg (=2m/n), density (=2m/(n(n−1))), deg_min, deg_max, deg_median, w_min, w_max, w_mean, components, largest_comp, dup_removed, graph_mb, load_ms`,
`deg_hist`: mảng đếm theo khoảng lũy thừa 2 `[1], [2–3], [4–7], …` (nhãn `deg_hist_labels`),
`w_hist`: 10 khoảng đều nhau từ `w_min` tới `w_max`.

## 2. `engine/graph_io.h / graph_io.c` — chỉ 2 hàm

- `Graph *graph_load(const char *path, int want_coords)` — đọc **định dạng chuẩn** (`want_coords = 0` bỏ qua n dòng đỉnh để đọc nhanh, tiết kiệm 16 byte/đỉnh; dùng 0 cho `stats` và `bench`):
  1. Dòng 1: `n m`.
  2. `m` dòng `u v d` → mảng `Edge`. Kiểm lỗi: `u, v ∉ [0, n)` → `ERROR dòng X: đỉnh không hợp lệ`; `d < 0` → lỗi (Dijkstra yêu cầu trọng số không âm).
  3. `n` dòng `i name x y` → chỉ lấy `x, y` vào `g->x, g->y` (C **bỏ qua `name`**; GUI tự đọc tên).
  4. Dùng `fgets` (bộ đệm dòng 512 byte) + `strtoll`/`strtod` — nhanh hơn `fscanf` nhiều lần với file USA ~1,5 GB, 53 triệu dòng.
  5. In `PROGRESS <dòng đã đọc> <n+m>` và `LOG Đang đọc ... x%` mỗi 5 triệu dòng.
- `int graph_save(const Graph *g, const char *path, char **names)` — ghi định dạng chuẩn (dùng cho `dsp gen`); `names == NULL` → ghi tên là `i+1` (để GUI hiển thị đỉnh đánh số từ 1 như giáo trình).

## 3. Lệnh `dsp stats --input <file>`
Đọc đồ thị, in `LOG`, `GRAPH {...}`, `DONE`. Thêm vào `main.c`.

## 4. Dữ liệu thực đã chuẩn hóa (ĐÃ LÀM — chỉ dùng)

Công cụ: `tools/prepare_real_data.py` (Python, thư viện chuẩn). Tải từ Internet Archive (trang gốc DIMACS 9 đã ngừng hoạt động), lọc lỗi theo 5 bước B1–B5 (xem docstring đầu file), ghi `resources/<tên>_<n>.txt` + `resources/<tên>_<n>.info.json` (nguồn, đơn vị, số lỗi mỗi loại, thống kê bậc/trọng số, khung tọa độ).

Chạy lại (nếu máy khác chưa có): `python tools\prepare_real_data.py --all` (tải ~1,2 GB, xử lý ~30–60 phút).

**Danh sách** (bảng đầy đủ số liệu: `ke_hoach/du_lieu_thuc.md`):

| Khoảng kích thước | File | Nguồn |
|---|---|---|
| < 1 triệu đỉnh | `road-NY_*.txt`, `road-COL_*.txt` | DIMACS 9: New York City, Colorado |
| 1–3 triệu | `road-CAL_*.txt`, `road-LKS_*.txt` | California & Nevada, Great Lakes |
| 3–10 triệu | `road-E_*.txt`, `road-W_*.txt` | Miền Đông, miền Tây nước Mỹ |
| > 10 triệu | `road-CTR_*.txt`, `road-USA_*.txt` | Miền Trung, toàn nước Mỹ |
| Đồ thị trung bình | `openflights_*.txt` | `resources/openflights.CSV` |

Trọng số: đường bộ = độ dài đoạn đường (**0,1 m**), openflights = khoảng cách (**km**). Các file `.mtx` cũ (roadNet-CA, great-britain-osm, road-usa) **không dùng nữa** (không có trọng số).

## 5. Đồ thị nhỏ `data/small/` (định dạng chuẩn, có tọa độ để vẽ đẹp)

| File | Nội dung |
|---|---|
| `giao_trinh.txt` | Ví dụ giáo trình 6 đỉnh, 9 cạnh (mục 8 file 00, đã xác minh với slide). Tên đỉnh "1".."6", tọa độ bố trí giống slide |
| `nho_thua.txt` | 8 đỉnh, ~10 cạnh (gần như cây + vài vòng) |
| `nho_trung_binh.txt` | 10 đỉnh, ~20 cạnh |
| `nho_day.txt` | 12 đỉnh, ~50 cạnh |
| `doi_khang_8.txt` | Sinh bằng `dsp gen --type adv --n 8` ở bước 06 (đầy đủ 28 cạnh) |
| `cascade_demo.txt` | Tìm ở bước 08 bằng `tools/find_demo_case.py` (đồ thị nhỏ có cascading cut) |

Trọng số đồ thị nhỏ: số nguyên 1–20 cho dễ tính tay. **Đã tạo sẵn** `giao_trinh`, `nho_thua`, `nho_trung_binh`, `nho_day` bằng `tools/make_small_graphs.py` (tất định). Tên đỉnh "1", "2", … (hoặc "A", "B", …).

## 6. Kết quả cần đạt
- [ ] `bin\dsp.exe stats --input data\small\giao_trinh.txt` → n = 6, m = 9.
- [ ] `stats` trên `resources\road-NY_264346.txt` → n, m khớp file `.info.json`; thời gian đọc < 2 s.
- [ ] `stats` trên `road-USA_*.txt` chạy được; in `load_ms`, `proc_peak_mb` (ghi lại để đưa vào báo cáo); n, m, w_min, w_max khớp `.info.json`.
- [ ] `stats` trên `openflights_*.txt` khớp `.info.json`.

## 7. Lưu ý / bẫy
- `offset` phải là `int64_t`: 2m có thể tới 2·10^8 (vẫn < 2^31, nhưng dùng 64-bit cho an toàn và rõ ràng).
- File USA ~1,5 GB: **không** đọc toàn bộ vào bộ nhớ dưới dạng chuỗi; đọc từng dòng.
- `graph_from_edges` cần mảng `Edge` (16 byte/cạnh). Giải phóng mảng cạnh ngay sau khi xây xong CSR.
- `qsort` trong `graph_dedup` cần sắp xếp **cặp (adj, w)** cùng nhau → sao chép đoạn kề ra mảng tạm kiểu `struct {int32_t v; dist_t w;}`, sắp xếp, ghi lại.
- Tên đỉnh có thể là `-`; tọa độ có thể âm (kinh độ phía Tây).
