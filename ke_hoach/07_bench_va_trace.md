# Bước 07 — Lệnh `bench` (đo hiệu năng) và `trace` (chạy từng bước)

**Mục tiêu:** hoàn thiện giao diện dòng lệnh mà GUI và script thực nghiệm sẽ gọi.

## 1. Tổng hợp các lệnh của `dsp`

| Lệnh | Mục đích |
|---|---|
| `dsp selftest` | chạy toàn bộ kiểm thử |
| `dsp stats --input F` | thống kê đồ thị từ file |
| `dsp gen --type T --n N [--m M] [--k K] [--seed S] [--wmax W] --out F` | sinh đồ thị nhỏ/vừa ra file |
| `dsp trace --input F --heap bh\|fh\|fhp --source S [--target T]` | xuất sự kiện từng bước (đồ thị ≤ 50 đỉnh) |
| `dsp bench --type geo\|adv\|band\|file [--input F] --n N --m M --k K --runs R --seed S --heaps bh,fh,fhp [--regen 1] --out results/raw/TAG.csv --tag TAG` | đo hiệu năng |

## 2. Lệnh `bench` — quy trình (chú thích đúng các bước này trong `main.c`, tách hàm `run_bench`)

```
1. Đọc tham số; in LOG cấu hình.
2. Nếu type = file: nạp đồ thị 1 lần; tính thành phần liên thông lớn nhất (LCC).
   Nếu type = adv/band: sinh 1 lần (đồ thị tất định); nguồn cố định = chỉ số 0 (đỉnh 1 của công thức).
   Nếu type = geo: sinh đồ thị với seed_run = seed + run (nếu --regen 1 thì sinh lại MỖI lần chạy).
3. In GRAPH {...} (lần đầu và mỗi khi sinh lại — GUI cập nhật bảng đặc tính).
4. sssp_alloc 3 bộ kết quả (1 cho mỗi heap).
5. for run = 0 .. R-1:
     a. (geo + regen) sinh lại đồ thị.
     b. Chọn nguồn: geo → ngẫu nhiên đều; file → ngẫu nhiên trong LCC (dữ liệu thực: mọi đỉnh); adv/band → 0.
     c. Thứ tự heap = xoay vòng danh sách heaps theo run (run%3) — TẠI SAO: tránh heap nào cũng luôn chạy sau và hưởng cache "ấm".
     d. Với mỗi heap: stats_reset; t = dijkstra_X(...); ghi 1 dòng CSV; in RUN {...}.
     e. So sánh checksum giữa các heap; khác nhau → ERROR + thoát mã 3.
     f. In PROGRESS run+1 R và LOG "[run 37/100] sinh 1.2s | BH 340.1ms | FH 410.7ms | FHP 300.2ms | còn ~2m10s".
6. In DONE + tổng thời gian.
```

- Mở file CSV ở chế độ **append**; nếu file mới thì ghi dòng tiêu đề (cột theo mục 6 file 00). `fflush` sau mỗi dòng → dừng giữa chừng vẫn giữ dữ liệu.
- `graph_bytes`, `heap_bytes_peak` (từ OpStats), `proc_peak_mb` (từ `peak_rss_mb()`) ghi vào mỗi dòng.
- Ước tính thời gian còn lại (ETA) = thời gian trung bình mỗi lần chạy × số lần còn lại.

**Định dạng các dòng stdout cho GUI** (mỗi dòng 1 thông điệp, luôn `fflush`):

```
LOG <văn bản tự do>
PROGRESS <đã xong> <tổng>
GRAPH {"n":50000,"m":100000,"avg_deg":4.0, ...}
RUN {"run":0,"heap":"bh","time_ms":12.3,"n_insert":...,"n_decrease":...,...}
DONE <văn bản>
ERROR <văn bản>
```

## 3. Lệnh `trace` — cho Tab 1 GUI và hình trong báo cáo

- Chỉ chấp nhận n ≤ 50 (nếu lớn hơn: `ERROR trace chỉ dành cho đồ thị nhỏ`).
- Cài trong `trace.c` hàm `dijkstra_trace(g, src, target, heap_kind)` — bản Dijkstra **giống mã giả bước 05** nhưng sau **mỗi thao tác** ghi 1 dòng JSON ra stdout.
- Heap ghi sự kiện bên trong (link, cut, cascading cut, đổi chỗ) qua hàm `trace_event(const char *json)` — chỉ hoạt động khi cờ toàn cục `g_trace = 1`. Trong các hàm heap: `if (g_trace) trace_event(...)` (chi phí 1 phép so sánh, chấp nhận được).

**Các loại sự kiện** (đỉnh là chỉ số từ 0; GUI và `trace_to_tikz.py` đổi sang tên đỉnh khi hiển thị; tham số `--source`, `--target` cũng là chỉ số từ 0):

```json
{"ev":"init","n":6,"heap":"fh","source":1}
{"ev":"insert","v":1,"key":0}
{"ev":"extract","v":1,"key":0}
{"ev":"scan","u":1,"v":2,"w":5,"old":null,"new":5,"result":"insert"}     // result: insert | decrease | skip_done | no_improve
{"ev":"decrease","v":2,"old":5,"new":4}
{"ev":"swap","a":2,"b":4}                  // chỉ BH
{"ev":"link","parent":3,"child":5}         // chỉ FH
{"ev":"cut","v":6,"from":4}                // chỉ FH
{"ev":"cascade","v":4,"from":2}            // chỉ FH
{"ev":"mark","v":4}                        // chỉ FH
{"ev":"snapshot","heap":{...},"dist":[0,4,2,null,...],"prev":[0,3,1,...],"state":[2,1,2,0,...]}
{"ev":"done","dist":[...],"prev":[...],"ops":{...}}
```

- Sau mỗi `insert`, `extract`, `decrease` (sau khi heap đã ổn định) → in 1 `snapshot`. GUI coi mỗi snapshot là **một bước** để tiến/lùi; các sự kiện giữa 2 snapshot hiển thị trong ô log của bước đó.
- `--target T`: dừng khi extract được T (giống slide giáo trình: "tìm đường từ đỉnh 1 đến đỉnh 6" = `--source 0 --target 5`).

## 4. Kết quả cần đạt
- [ ] `dsp trace --input data\small\giao_trinh.txt --heap fh --source 0` in chuỗi sự kiện; `done` có dist = [0,3,2,8,10,13]; có ít nhất 1 sự kiện `link`.
- [ ] `dsp bench --type geo --n 50000 --m 100000 --runs 5 --seed 1 --heaps bh,fh,fhp --regen 1 --out results\raw\thu.csv --tag thu` → 15 dòng CSV + tiêu đề, log tiến độ hiển thị dần (không dồn cục cuối).
- [ ] `dsp bench --type file --input resources\road-CAL_1890815.txt --runs 3 ...` chạy được; `reached` = n (dữ liệu thực đã chỉ còn thành phần liên thông lớn nhất).
- [ ] `dsp bench --type adv --n 2000 --runs 3 ...` → `n_decrease` = m − (n−1) = 1 997 001 với cả 3 heap.

## 5. Lưu ý / bẫy
- Kiểm tra stdout thật sự "chảy" dần: chạy `dsp bench ... | more` hoặc từ Python `subprocess` — nếu thấy log xuất hiện một lần ở cuối là quên `fflush`.
- Trên Windows, stdout chuyển sang pipe sẽ bị đệm toàn phần → có thể gọi `setvbuf(stdout, NULL, _IOLBF, 0)` đầu `main` (Windows coi `_IOLBF` như `_IOFBF`, nên **vẫn phải `fflush`**).
- In số thực trong JSON dùng `%.3f`; giá trị ∞ in `null`.
- Tiếng Việt có dấu trong `LOG`: in UTF-8; GUI đọc bằng `encoding="utf-8", errors="replace"`. Trong CSV chỉ dùng ASCII.
