# 00 — Phân tích bài toán và các quyết định thiết kế

> File này là "bản đồ" của toàn dự án. **Mọi bước sau đều phải tuân theo các quyết định ở đây.**
> Nếu muốn thay đổi quyết định nào, hãy hỏi người dùng trước (không tự ý đổi).

---

## 1. Hiểu bài toán trong 1 phút

- **Bài toán:** tìm đường đi ngắn nhất từ một đỉnh nguồn `s` tới mọi đỉnh (SSSP) trên đồ thị vô hướng, trọng số không âm, bằng **Dijkstra**.
- **Điểm mấu chốt:** Dijkstra cần một **hàng đợi ưu tiên** với 3 thao tác: `insert`, `extract-min`, `decrease-key`. Hiệu năng của Dijkstra phụ thuộc gần như hoàn toàn vào hàng đợi này.
- **Hai ứng viên:**

| Thao tác | Binary Heap | Fibonacci Heap (khấu hao) |
|---|---|---|
| insert | O(log n) | O(1) |
| extract-min | O(log n) | O(log n) |
| decrease-key | O(log n) | **O(1)** |
| Dijkstra tổng | **O((n + m) log n)** | **O(m + n log n)** |

- Dijkstra gọi tối đa `n` lần extract-min và tối đa `m` lần decrease-key. Vì vậy:
  - Đồ thị **thưa** (m ≈ n): cả hai đều ~ n log n → Binary Heap thắng nhờ hằng số nhỏ, cấu trúc gọn, thân thiện cache.
  - Đồ thị **dày** (m ≫ n log n) **và** có nhiều decrease-key thực sự: Fibonacci Heap có lợi thế về lý thuyết.
- **Phát hiện quan trọng cần đưa vào báo cáo** (để giải thích kết quả, tránh "bất ngờ" khi bảo vệ):
  với đồ thị **ngẫu nhiên** có trọng số ngẫu nhiên, số decrease-key **thực sự** chỉ vào khoảng `n · ln(m/n)` (kết quả của Noshita 1985; Cherkassky–Goldberg–Radzik 1996), **nhỏ hơn rất nhiều so với m**.
  ⇒ Trên đồ thị ngẫu nhiên dày, phần lớn thời gian là *duyệt cạnh* (O(m), như nhau cho cả hai heap), nên Fibonacci Heap **thường không thắng** về thời gian thực tế.
  ⇒ Đó chính là lý do đề bài yêu cầu **đồ thị "cố ý" (đối kháng)**: ép *mọi* cạnh đều gây decrease-key, khi đó Binary Heap phải trả O(log n) cho mỗi cạnh.
- **Ý tưởng nghiên cứu thêm:** Fibonacci Heap dùng **chỉ số 32-bit thay con trỏ 64-bit**, cấp phát liên tục (pool) → nút 48 byte → 32 byte, tốt cho cache. Ta cài **3 cấu trúc** và so sánh cả 3:
  1. `BH` — Binary Heap (mảng + mảng vị trí `pos[]`).
  2. `FH` — Fibonacci Heap kinh điển (con trỏ, `malloc` từng nút).
  3. `FHP` — Fibonacci Heap pool (mảng nút liên tục, chỉ số `int32`).

## 2. Đầu vào / đầu ra

**Đầu vào (5 nhóm đồ thị):**

| Nhóm | Mô tả | Kích thước |
|---|---|---|
| G1. Ngẫu nhiên "mô phỏng thực tế" (`geo`) | Điểm ngẫu nhiên trên mặt phẳng, nối láng giềng gần + ít cạnh xa + cạnh ngẫu nhiên bù cho đủ M | N ≥ 50 000, M ≤ 10^8 |
| G2. Đối kháng đầy đủ (`adv`) | Đúng công thức trong `Problems.md` (đồ thị đầy đủ) | n ≤ 14 142 (vì m = n(n−1)/2 ≤ 10^8) |
| G3. Đối kháng dải (`band`) | Cùng công thức nhưng chỉ nối i với j ≤ i + k → mở rộng lên N lớn | N = 100 000, m ≈ N·k ≤ 10^8 |
| G4. Dữ liệu thực | Mạng đường bộ Mỹ của **9th DIMACS Challenge – Shortest Paths** (trọng số = độ dài thật, đơn vị 0,1 m), 8 bộ phủ 4 khoảng kích thước: < 1 triệu (NY, COL), 1–3 triệu (CAL, LKS), 3–10 triệu (E, W), > 10 triệu (CTR, USA) đỉnh; + openflights (đồ thị trung bình). Đã tải và chuẩn hóa sẵn bằng `tools/prepare_real_data.py` — danh sách & số liệu: bước 02, mục 4 | 264 nghìn → 23,9 triệu đỉnh |
| G5. Đồ thị nhỏ để demo | đồ thị giáo trình (6 đỉnh) + thưa/trung bình/dày 6–12 đỉnh + đối kháng n = 8 | 6–12 đỉnh |

> Ghi chú số liệu openflights: đề viết "gần 30 nghìn cạnh" nhưng sau khi gộp các tuyến trùng thành cạnh vô hướng chỉ còn 18 858. Báo cáo ghi **số đo thật** và giải thích (nhiều hãng bay cùng một tuyến, tuyến đi/về).

**Đầu ra:** với mỗi cấu hình đồ thị × mỗi heap, tổng hợp trên **≥ 100 lần chạy**:
thời gian (ms), số lần insert / extract-min / decrease-key, số phép so sánh khóa, số phép "biến đổi cấu trúc" (BH: số lần đổi chỗ; FH: link, cut, cascading-cut, số gốc phải duyệt khi consolidate), bộ nhớ heap (byte, đếm chính xác), bộ nhớ đồ thị, bộ nhớ đỉnh của tiến trình, và **hằng số C** ước lượng trong Big-O.

## 3. Các quyết định thiết kế (và lý do — dùng luôn khi bảo vệ)

| # | Quyết định | Lý do |
|---|---|---|
| D1 | **Lõi tính toán viết bằng C (C11)**, chỉ dùng thư viện chuẩn C + 1 hàm Windows API đo bộ nhớ | Đề yêu cầu C/C++; C thuần dễ đọc, không có "phép màu" của STL; đo tốc độ/bộ nhớ chính xác |
| D2 | Biên dịch tĩnh `gcc -O2 -std=c11 -static`, **không** dùng `-march=native` | File `.exe` chạy được trên máy khác (máy thầy) mà không cần DLL; `-march=native` có thể làm exe crash trên CPU cũ |
| D3 | **Giao diện bằng Python + Tkinter** (có sẵn trong bộ cài Python chuẩn), **chỉ dùng thư viện chuẩn**; biểu đồ tự vẽ trên `Canvas` | Không cần `pip install` gì. Có thêm bản đóng gói `.exe` (PyInstaller, chỉ cần trên máy build) cho máy không có Python |
| D4 | GUI ↔ lõi C giao tiếp qua **tiến trình con + dòng văn bản trên stdout** (tiền tố `LOG`, `PROGRESS`, `GRAPH`, `RUN`, `DONE`, `ERROR`; dữ liệu dạng JSON 1 dòng) | Đơn giản nhất, không cần thư viện liên kết; log tiến độ hiện ngay trên GUI |
| D5 | Mô phỏng từng bước: lõi C chạy lệnh `trace` và **xuất toàn bộ sự kiện + ảnh chụp trạng thái heap** ra JSON; GUI chỉ "phát lại" | Minh họa đúng *chính mã C* được đánh giá (không viết lại heap bằng Python) → chứng minh tính đúng đắn của cài đặt |
| D6 | Đồ thị lưu dạng **CSR** (mảng `offset`, `adj`, `w`), đỉnh `int32`, trọng số và khoảng cách `int64` | CSR gọn, duyệt kề nhanh; `int64` vì trọng số đồ thị đối kháng lên tới ~2n³ (n = 14 000 → 5,5·10^12, vượt `int32`) |
| D7 | Ba hàm Dijkstra **viết riêng** cho 3 heap (`dijkstra_bh`, `dijkstra_fh`, `dijkstra_fhp`) có cấu trúc giống hệt nhau | Không dùng con trỏ hàm/macro template → dễ đọc, dễ đối chiếu, không có chi phí gọi gián tiếp làm sai lệch so sánh |
| D8 | Dijkstra **chèn đỉnh khi gặp lần đầu** (không chèn sẵn n đỉnh với khóa ∞) | Cách phổ biến trong thực tế, ít thao tác hơn; mỗi lần nới lỏng thành công là *hoặc* insert *hoặc* decrease-key → đếm rõ ràng |
| D9 | Bộ đếm phép toán **luôn bật** (tăng biến `uint64_t`) | Đơn giản, một bản exe duy nhất; chi phí rất nhỏ và áp dụng cho mọi heap — ghi rõ trong mục "hạn chế của phép đo" |
| D10 | Bộ sinh số ngẫu nhiên tự viết (**SplitMix64**), mọi thứ có `seed` | Kết quả tái lập được trên mọi máy/hệ điều hành (không dùng `rand()` vì khác nhau giữa các trình biên dịch) |
| D11 | Mỗi lần chạy: **cùng đồ thị, cùng đỉnh nguồn** cho cả 3 heap; xoay vòng thứ tự chạy heap theo số thứ tự lần chạy | So sánh cặp (paired), loại bỏ thiên lệch do cache "ấm" |
| D12 | Sau mỗi lần chạy, **so sánh mảng khoảng cách** của 3 heap (checksum); lệch → dừng và báo lỗi | Bảo đảm mọi con số so sánh đều đến từ cài đặt đúng |
| D13 | Dữ liệu đường bộ lấy từ **DIMACS 9** (có độ dài thật) thay cho các bộ `.mtx` không trọng số (roadNet-CA, great-britain-osm, road-usa — **không dùng nữa**). Mọi dữ liệu thực được tiền xử lý **một lần** bằng `tools/prepare_real_data.py` (lọc lỗi, giữ thành phần liên thông lớn nhất) | Trọng số phản ánh thực tế; lõi C chỉ cần đọc 1 định dạng duy nhất |
| D14 | **Một định dạng chuẩn duy nhất** cho mọi file đồ thị (mục 6), đỉnh **đánh số từ 0** trong file và trong C. Giao diện và hình báo cáo hiển thị đỉnh bằng cột `name` (đồ thị giáo trình: name = "1".."6") | Một bộ đọc duy nhất, không phải cộng/trừ 1; vẫn khớp cách đánh số của giáo trình khi hiển thị |
| D15 | Báo cáo **XeLaTeX**, dùng lại preamble của `resources/sample_report/main.tex`; biểu đồ bằng **pgfplots** đọc file `.dat`; hình đồ thị/heap bằng **TikZ** (một phần sinh tự động từ trace) | Biên dịch được trên Overleaf, không cần matplotlib; hình minh họa khớp đúng với chương trình |
| D16 | Python công cụ (chuyển đổi dữ liệu, chạy thực nghiệm, tổng hợp) **chỉ dùng thư viện chuẩn** (`csv`, `json`, `statistics`, `subprocess`) | Không cần cài thêm gói |

## 4. Kiến trúc và cấu trúc thư mục đích

```
FinalProject/
├── CLAUDE.md                 quy tắc chung cho mọi phiên làm việc của AI
├── Problems.md               đề bài (không sửa)
├── ke_hoach/                 bộ kế hoạch này
├── engine/                   LÕI C — cấu trúc dữ liệu và thuật toán
│   ├── common.h / common.c   kiểu dữ liệu, bộ đếm, đồng hồ, RNG SplitMix64, đo bộ nhớ
│   ├── graph.h / graph.c     đồ thị CSR: xây từ danh sách cạnh, khử cạnh trùng, thống kê, thành phần liên thông
│   ├── graph_io.h / .c       đọc/ghi file đồ thị định dạng chuẩn (mục 6)
│   ├── graph_gen.h / .c      sinh đồ thị: geo, adv, band, small
│   ├── binary_heap.h / .c    Binary Heap
│   ├── fib_heap.h / .c       Fibonacci Heap (con trỏ)
│   ├── fib_heap_pool.h / .c  Fibonacci Heap (pool, chỉ số 32-bit)
│   ├── dijkstra.h / .c       3 phiên bản Dijkstra + Dijkstra O(n²) "ngây thơ" làm chuẩn đối chiếu
│   ├── trace.h / trace.c     chạy từng bước cho đồ thị nhỏ, xuất JSON
│   ├── selftest.c            kiểm thử tự động (lệnh `dsp selftest`)
│   └── main.c                giao diện dòng lệnh: selftest | stats | gen | trace | bench
├── build.bat / build.sh      biên dịch → bin/dsp.exe (Windows) hoặc bin/dsp
├── bin/                      file thực thi đã biên dịch sẵn (được commit để máy thầy không cần gcc)
├── data/
│   └── small/                đồ thị nhỏ demo (*.txt, định dạng chuẩn)
├── resources/                dữ liệu gốc + dữ liệu thực ĐÃ CHUẨN HÓA
│   ├── raw/dimacs9/          file .gr.gz/.co.gz tải về (không commit)
│   ├── road-<VÙNG>_<n>.txt   đồ thị đường bộ chuẩn hóa (+ .info.json)
│   └── openflights_<n>.txt   đồ thị đường bay chuẩn hóa (+ .info.json)
├── tools/                    script Python (thư viện chuẩn)
│   ├── prepare_real_data.py  ĐÃ CÓ: tải + lọc lỗi + chuẩn hóa dữ liệu thực
│   ├── run_experiments.py    chạy toàn bộ thực nghiệm, có thể dừng/chạy tiếp
│   ├── aggregate.py          tổng hợp CSV → bảng LaTeX + file .dat cho pgfplots + summary.csv
│   ├── trace_to_tikz.py      chuyển trace JSON → hình TikZ cho báo cáo
│   └── find_demo_case.py     tìm đồ thị nhỏ có cascading cut để demo
├── gui/                      giao diện Tkinter
│   ├── app.py                điểm khởi động (3 tab)
│   ├── engine_runner.py      gọi bin/dsp, đọc stdout theo luồng, đẩy vào hàng đợi
│   ├── draw.py               vẽ đồ thị, vẽ heap, vẽ biểu đồ cột/đường/histogram trên Canvas
│   ├── tab_demo.py           Tab 1: mô phỏng từng bước
│   ├── tab_bench.py          Tab 2: thực nghiệm + đặc tính đồ thị + log tiến độ
│   └── tab_results.py        Tab 3: xem kết quả tổng hợp
├── results/
│   ├── raw/                  CSV thô, mỗi dòng = 1 (lần chạy × heap)
│   └── summary.csv           kết quả tổng hợp
├── run_demo.bat              nhấp đúp để mở GUI
└── report/                   báo cáo LaTeX (main.tex, chapters/, figures/, plot/, tables/, code/, images/)
```

Luồng dữ liệu:

```
 DIMACS 9 (.gr.gz/.co.gz), openflights.CSV ──(tools/prepare_real_data.py)──► resources/*_<n>.txt
            │                                                          │
            ▼                                                          ▼
   bin/dsp bench ... ──► results/raw/*.csv ──(tools/aggregate.py)──► results/summary.csv
            ▲   │                                                     report/plot/*.dat, report/tables/*.tex
            │   └─ stdout: LOG/PROGRESS/GRAPH/RUN ──► GUI Tab 2 (log, thanh tiến độ, thống kê)
   GUI ─────┘
   bin/dsp trace ... ──► JSON sự kiện ──► GUI Tab 1 (phát lại từng bước)
                                     └──(tools/trace_to_tikz.py)──► report/figures/*.tex
```

## 5. Quy ước chung cho mã C (bắt buộc)

1. **Chú thích tiếng Việt có dấu**, mã định danh (tên hàm, biến) tiếng Anh.
2. Mỗi file bắt đầu bằng khối chú thích: *file này làm gì, chứa những hàm nào, liên quan tới file nào*.
3. Mỗi hàm có khối chú thích: *mục đích, tham số, giá trị trả về, độ phức tạp*.
4. Trong thân hàm, **chú thích theo từng bước** (`/* Bước 1: ... */`). Những chỗ quan trọng thêm dòng **`/* TẠI SAO: ... */`** giải thích lý do (ví dụ: vì sao phải sao chép danh sách gốc trước khi consolidate, vì sao cascading-cut cần đánh dấu).
5. Không tối ưu "mẹo" khó hiểu. Ưu tiên rõ ràng hơn nhanh hơn vài phần trăm. Không dùng macro phức tạp.
6. Tên tiền tố thống nhất: `bh_` (binary heap), `fh_` (fib con trỏ), `fhp_` (fib pool), `graph_`, `gen_`, `dijkstra_`.
7. Không biến toàn cục, trừ cờ `g_trace` (bật ghi sự kiện cho lệnh `trace`).
8. Mỗi `malloc` phải kiểm tra `NULL` và báo lỗi rõ ràng (`ERROR không đủ bộ nhớ khi ...`).
9. `printf` ra stdout xong **phải `fflush(stdout)`** ở các dòng giao tiếp với GUI (nếu không GUI sẽ không thấy log cho tới khi chương trình kết thúc).

## 6. Định dạng dữ liệu chung

**Định dạng chuẩn của file đồ thị `.txt`** — dùng cho MỌI đồ thị (thực, nhỏ, sinh ra). Không có dòng chú thích; thông tin mô tả để ở file `.info.json` đi kèm (nếu có).

```
n m                ← dòng 1: số đỉnh, số cạnh
u v d              ← m dòng: cạnh VÔ HƯỚNG u–v (đánh số từ 0, u < v), trọng số nguyên d ≥ 1
...
i name x y         ← n dòng: chỉ số đỉnh i (0..n−1, tăng dần), tên (không chứa dấu cách,
...                   "-" nếu không có), tọa độ x y (số thực; dữ liệu thực: kinh độ, vĩ độ)
```

Ví dụ (đồ thị giáo trình): dòng cạnh `0 2 2` là cạnh giữa đỉnh tên "1" và đỉnh tên "3", trọng số 2; dòng đỉnh `0 1 0.0 1.0`.
Tên file dữ liệu thực: `resources/<tên_bộ>_<n>.txt` (ví dụ `resources/road-NY_264346.txt`).

**CSV kết quả thô** (`results/raw/<tag>.csv`), một dòng cho mỗi (lần chạy, heap):

```
tag,graph_type,run,seed,n,m,avg_deg,source,reached,heap,time_ms,
n_insert,n_extract,n_decrease,n_relax_scan,n_compare,n_move,n_link,n_cut,n_cascade,n_root_scan,
heap_bytes_peak,graph_bytes,proc_peak_mb,dist_checksum
```

## 7. Giả thuyết cần kiểm chứng (ghi trong báo cáo, kết luận theo **số đo thật**)

- **H1 (thưa):** BH nhanh hơn FH; FHP nằm giữa. Bộ nhớ heap/đỉnh: BH ≈ 20 byte, FHP ≈ 36 (nút 32 + scratch 4), FH ≈ 64 (nút 48 + `node_of` 8 + scratch 8, chưa kể ~16 byte quản lý của `malloc`).
- **H2 (dày ngẫu nhiên):** số decrease-key ≪ m (≈ n·ln(m/n)); thời gian bị chi phối bởi duyệt cạnh; chênh lệch giữa các heap thu hẹp; FH khó thắng.
- **H3 (đối kháng):** số decrease-key đúng bằng m − (n − 1) (đã kiểm chứng bằng mô phỏng, xem bước 06); số đổi chỗ của BH tăng theo m·log n nhưng hằng số nhỏ (~0,37·log₂ n mỗi decrease-key); FH/FHP có số phép toán cấu trúc ít hơn; về thời gian **chưa chắc** FH thắng — phải đo.
- **H4 (pool):** FHP nhanh hơn FH và tiết kiệm ~1/3 bộ nhớ nút (nhờ nút 32 byte, liên tục trong bộ nhớ).
- **H5 (hằng số):** tỉ số `ops / mô_hình_lý_thuyết` hội tụ về một hằng số khi n tăng → xác nhận Big-O và cho giá trị C.

> **Tuyệt đối không bịa hoặc "chỉnh" số liệu cho khớp giả thuyết.** Nếu kết quả trái giả thuyết thì giải thích nguyên nhân — đó cũng là một kết quả có giá trị.

## 8. Ví dụ trong giáo trình (Lecture 12 – "Ứng dụng đống Fibonacci", slide 5–9)

Đồ thị vô hướng 6 đỉnh, tìm đường từ đỉnh 1. Cạnh và bố cục được **đọc trực tiếp từ hình trên slide 5** (vị trí các đường và nhãn trọng số trong file pptx) và đối chiếu với các bước slide 6–9. Khoảng cách cuối: **d = [0, 3, 2, 8, 10, 13]**:

```
1–2: 5   1–3: 2   2–3: 1   2–4: 5   3–4: 9
3–5: 11  4–5: 2   4–6: 8   5–6: 3
```

Kiểm tra với slide: chọn 1 → key(3)=2, key(2)=5; chọn 3 (d=2) → key(2)=3, key(4)=11, key(5)=13; chọn 2 (d=3) → key(4)=8; chọn 4 (d=8) → key(5)=10, key(6)=16; chọn 5 (d=10) → key(6)=13; chọn 6. Thứ tự chốt 1, 3, 2, 4, 5, 6 và khoảng cách 13 khớp slide. ✔ (Bản kế hoạch đầu có 2–3 = 2, 2–4 = 4 và d(2) = 4 là SUY ĐOÁN SAI, đã sửa.)
Trong file `data/small/giao_trinh.txt` (định dạng chuẩn) đỉnh "k" có chỉ số k−1, ví dụ cạnh 1–3 ghi là `0 2 2`.
Tọa độ trong `giao_trinh.txt` lấy theo vị trí hình tròn trên slide, **trục y hướng LÊN** (như vĩ độ) — khi vẽ trên Canvas (y hướng xuống) phải lật trục y.

## 9. Ngân sách thời gian chạy (máy i7-12700H, 16 GB RAM — ước lượng, ghi lại số thật)

| Thực nghiệm | Ước lượng |
|---|---|
| Thưa, tăng quy mô (6 cấu hình × 100 lần) | ~30–60 phút |
| Quét mật độ N=50k và N=200k (≈11 cấu hình × 100 lần, tới 10^8 cạnh) | ~2–4 giờ |
| Đối kháng đầy đủ + dải | ~1–2 giờ |
| Dữ liệu thực (9 bộ × 100 nguồn) | ~1,5–2 giờ (CTR và USA chiếm phần lớn) |

Bộ nhớ đỉnh với M = 10^8: ~4 GB (danh sách cạnh 1,6 GB + CSR 2,4 GB). Máy 8 GB vẫn chạy được nhưng nên đóng ứng dụng khác. GUI phải ước lượng và cảnh báo trước khi chạy.
