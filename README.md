# So sánh Binary Heap và Fibonacci Heap trong thuật toán Dijkstra

Bài tập lớn môn *Cấu trúc dữ liệu và thuật toán nâng cao* — Nhóm 12, lớp Cao học K38A (giảng viên: Đại tá, TS Phạm Văn Việt).
Đề tài: so sánh hiệu quả của Binary Heap và Fibonacci Heap trong tìm đường đi ngắn nhất (Dijkstra) trên các đồ thị có mật độ cạnh khác nhau. Có thêm một biến thể Fibonacci Heap dùng chỉ số 32 bit (nút 32 byte thay vì 48 byte).

## Chạy demo nhanh (máy khác, ít cài đặt nhất)

Chỉ cần **Python 3.10+ bản chuẩn từ python.org** (đã có Tkinter, không cần cài gói nào). Các tệp `bin/*.exe` đã biên dịch sẵn (chỉ phụ thuộc `KERNEL32.dll`, `msvcrt.dll` của Windows) nên **không cần trình biên dịch**.

```
python gui\app.py          (hoặc nhấp đúp run_demo.bat)
```

Phần mềm có 3 tab:
1. **Mô phỏng từng bước** — chọn đồ thị nhỏ (ví dụ giáo trình, đồ thị có cắt dây chuyền, ...), chọn heap, bấm *Chạy mô phỏng*. Có hai mức bước:
   - *Bước lớn* (◀◀ / ▶▶, phím Shift+←/→) = một bước Dijkstra (lấy đỉnh min ra khỏi heap, hoặc xét một cạnh kề);
   - *Bước nhỏ* (◀ / ▶, phím ←/→) = một thao tác trên heap (đặt vào ô mảng, đổi chỗ khi vun lên/vun xuống, đưa con lên danh sách gốc, gom cây, cắt, cắt dây chuyền, đánh dấu, ...).

   Mỗi bước nhỏ có hoạt hình nút di chuyển. Nút đang thao tác có màu cam, kết quả mới màu xanh lá nhấp nháy, nút sẽ thao tác tiếp theo có vòng xanh dương nét đứt nhấp nháy. *Tự chạy* chạy theo bước nhỏ hoặc bước lớn.

   Ô lịch sử giữ toàn bộ thao tác từ lúc bắt đầu mô phỏng, trình bày ba mức:
   - **■ Bước Dijkstra** (đậm, xanh);
   - ▸ thao tác heap (thụt lề);
   - · các bước con của thao tác nhiều bước (thụt sâu hơn).

   Bấm vào một dòng để nhảy tới bước đó. Khi lùi, ô lịch sử tự cuộn tới dòng tương ứng. Chạy lại mô phỏng thì lịch sử được xóa. Cửa sổ còn hiển thị đồ thị và bảng khoảng cách.
2. **Thực nghiệm hiệu năng** — đặt tham số (loại đồ thị, số đỉnh, mật độ/số cạnh, số lần chạy, seed, heap cần so sánh), xem đặc tính đồ thị sinh ra, nhật ký tiến độ và bảng kết quả cập nhật dần.
   - Chạy nhiều cấu hình: các ô N, M, k nhận dãy giá trị cách nhau bằng dấu `;` (ví dụ `10000; 50000; 100000`). Các dãy có nhiều phần tử phải dài bằng nhau; ô chỉ có một giá trị dùng chung cho mọi cấu hình. Với dữ liệu thực, chọn *Chạy tất cả bộ dữ liệu thực*.
   - Các cấu hình chạy lần lượt và ghi chung một file CSV (cột `tag` = `gui_1`, `gui_2`, ...).
   - Ô *Xem cấu hình* chọn cấu hình để xem đặc tính đồ thị và bảng kết quả. Ô *Biểu đồ* chọn chỉ số để so sánh (thời gian, số phép toán, số so sánh, decrease-key, bộ nhớ heap, byte/đỉnh, hằng số C, tăng tốc so với Binary Heap). Biểu đồ hiện mọi cấu hình cùng lúc, nhóm đang xem được tô nền; có tùy chọn thang log.
3. **Kết quả tổng hợp** — xem kết quả thực nghiệm đầy đủ đã chạy sẵn (`results/summary.csv`). Trong biểu đồ đường, mỗi heap có ký hiệu điểm riêng (Binary Heap: vòng tròn, Fibonacci Heap: +, bản pool: × với nét đứt), nên các đường trùng nhau vẫn phân biệt được.

Tab 2 với dữ liệu thực chỉ chọn được các bộ có sẵn trong `resources/` (xem mục dữ liệu bên dưới).

## Biên dịch lại, kiểm thử

Cần gcc hỗ trợ C11 (Windows: `scoop install gcc` hoặc w64devkit; Linux có sẵn).
```
build.bat            (Windows)         sh build.sh   (Linux)
```
Lệnh này biên dịch bốn chương trình C (không được có cảnh báo) rồi chạy hai bộ kiểm thử (phải in `DONE core_tests ok` và `DONE graphtool selftest ok`):

| Chương trình | Ghép từ | Việc làm |
|---|---|---|
| `bin/core_tests.exe` | `core/` | kiểm thử ba heap và Dijkstra |
| `bin/graphtool.exe` | `core/` + `tools/graphlib/` + `tools/graphtool.c` | `gen` sinh đồ thị, `stats` thống kê, `selftest` kiểm thử bộ sinh |
| `bin/benchmark.exe` | `core/` + `tools/graphlib/` + `core/benchmark/benchmark.c` | đo hiệu năng, ghi CSV thô |
| `bin/trace.exe` | `core/` + `tools/graphlib/` + `gui/trace/trace.c` | chạy Dijkstra từng bước, in trạng thái thô (JSON) cho giao diện |

Mỗi chương trình có `--help`.

## Dữ liệu

Đồ thị lớn không đưa vào kho mã (tới 1,5 GB). Tạo lại bằng:
```
python tools\prepare_real_data.py --all      (tải ~1,3 GB từ bản lưu Internet Archive của 9th DIMACS Challenge, chuẩn hóa)
```
Mọi đồ thị dùng một định dạng văn bản chuẩn: dòng 1 `n m`; `m` dòng `u v d` (đỉnh từ 0); `n` dòng `i tên x y`. Các đồ thị nhỏ nằm sẵn ở `data/small/`; thông tin các bộ dữ liệu thực ở `ke_hoach/du_lieu_thuc.md` và `resources/*.info.json`.

## Tái lập thực nghiệm và báo cáo

```
python benchmark\run_experiments.py              35 cấu hình x 100 lần, ~3 giờ 15 phút, cần >= 8 GB RAM (dừng/chạy tiếp được)
python benchmark\run_experiments.py --quick      3 lần mỗi cấu hình (~6 phút)
python benchmark\aggregate.py                    -> results\summary.csv, results\regression.csv
python gui\report_export\results_tables.py       -> bảng .tex và số liệu biểu đồ .dat cho báo cáo
```
Kết quả đầy đủ và nhận xét: `results/NHAN_XET.md`.

## Đóng gói thành một tệp .exe (tùy chọn, cho máy không có Python)

*Chưa được kiểm tra trên máy khác — cần thử trước khi bảo vệ.* Trên máy đóng gói (cài PyInstaller vào môi trường ảo của dự án):
```
.venv\Scripts\pip install pyinstaller
.venv\Scripts\pyinstaller --onefile --windowed --name DemoDijkstraHeap --paths gui ^
    --add-data "bin;bin" --add-data "data;data" --add-data "results/summary.csv;results" ^
    --add-data "resources/openflights_3188.txt;resources" --add-data "resources/openflights_3188.info.json;resources" ^
    gui\app.py
```
Giao diện tự tìm `bin/benchmark.exe`, `bin/trace.exe`, `bin/graphtool.exe` và dữ liệu trong thư mục giải nén của PyInstaller (`engine_runner.app_root`).

## Kết quả chính (trên máy thực nghiệm: Intel Core i7-12700H, Windows 11, gcc 15.2.0)

| Loại đồ thị | Nhanh nhất | Mức chênh |
|---|---|---|
| Đường bộ thật (8 bộ, 264 nghìn – 23,9 triệu đỉnh), đồ thị thưa | Binary Heap | 1,6 – 2,9 lần |
| Ngẫu nhiên rất dày (tới 10^8 cạnh) | Binary Heap (gần ngang) | FH chậm hơn 3% – 20% |
| Đối kháng (mọi cạnh dư gây giảm khóa) | Fibonacci Heap | 1,6 – 1,95 lần |

Chi tiết, lý giải và đánh giá năm giả thuyết ở báo cáo và `results/NHAN_XET.md`.

## Cấu trúc thư mục

Mã nguồn chia bốn phần. Phần `core/` là nội dung môn học, nhóm tự viết, chú thích chi tiết từng bước; ba phần còn lại là phần hỗ trợ (được phép dùng công cụ/AI, nhóm nắm cách làm, có chú thích các bước).

```
core/                  PHẦN 1 - LÕI (C): cấu trúc dữ liệu và thuật toán của môn học
  common.h/.c            kiểu dist_t, bộ đếm thao tác, cấp phát có kiểm tra, "chuông báo" sự kiện heap
  graph.h/.c             đồ thị CSR, xây từ danh sách cạnh
  data_structures/       Binary Heap, Fibonacci Heap (con trỏ), Fibonacci Heap (chỉ số 32 bit), any_heap.h
  algorithms/            Dijkstra (ba phiên bản, mỗi phiên bản một loại heap)
  benchmark/             benchmark.c: đo hiệu năng ba heap, ghi CSV thô (bin/benchmark.exe)
  tests/                 kiểm thử tự động của lõi
benchmark/             PHẦN 2 - ĐÁNH GIÁ HIỆU NĂNG (Python): run_experiments.py (gọi bin/benchmark.exe),
                       experiments.json (35 cấu hình), aggregate.py (thống kê -> results/summary.csv)
tools/                 PHẦN 3 - CÔNG CỤ: graphlib/ (đọc/ghi file, sinh đồ thị, khử cạnh trùng, thống kê,
                       tiện ích), graphtool.c, prepare_real_data.py (làm sạch, chuẩn hóa dữ liệu thực),
                       make_small_graphs.py, find_demo_case.py
gui/                   PHẦN 4 - GIAO DIỆN VÀ TRÌNH BÀY: giao diện Tkinter 3 tab, trace/trace.c (chạy từng
                       bước cho Tab 1), report_export/ (bảng, hình cho báo cáo từ kết quả thô)
bin/                   bốn chương trình đã biên dịch
data/small/            các đồ thị nhỏ để minh họa
resources/   dữ liệu thực đã chuẩn hóa (tệp .txt lớn không có trong kho)
results/     kết quả thô (raw/), tổng hợp (summary.csv, regression.csv), nhận xét (NHAN_XET.md)
ke_hoach/    kế hoạch thực hiện, nhật ký tiến độ (TIEN_DO.md), hỏi đáp bảo vệ (hoi_dap_bao_ve.md)
```
