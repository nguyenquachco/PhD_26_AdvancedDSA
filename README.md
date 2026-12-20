# So sánh Binary Heap và Fibonacci Heap trong thuật toán Dijkstra

Bài tập lớn môn *Cấu trúc dữ liệu và thuật toán nâng cao* — Nhóm 12, lớp Cao học K38A (giảng viên: Đại tá, TS Phạm Văn Việt).
Đề tài: so sánh hiệu quả của Binary Heap và Fibonacci Heap trong tìm đường đi ngắn nhất (Dijkstra) trên các đồ thị có mật độ cạnh khác nhau. Có thêm một biến thể Fibonacci Heap dùng chỉ số 32 bit (nút 32 byte thay vì 48 byte).

## Chạy demo nhanh (máy khác, ít cài đặt nhất)

Chỉ cần **Python 3.10+ bản chuẩn từ python.org** (đã có Tkinter, không cần cài gói nào). Tệp `bin/dsp.exe` đã biên dịch sẵn (chỉ phụ thuộc `KERNEL32.dll`, `msvcrt.dll` của Windows) nên **không cần trình biên dịch**.

```
python gui\app.py          (hoặc nhấp đúp run_demo.bat)
```

Phần mềm có 3 tab:
1. **Mô phỏng từng bước** — chọn đồ thị nhỏ (ví dụ giáo trình, đồ thị có cắt dây chuyền, ...), chọn heap, bấm *Chạy mô phỏng* rồi dùng Tiến/Lùi hoặc Tự chạy. Hiển thị đồ thị, cấu trúc heap, bảng khoảng cách, nhật ký thao tác bằng lời.
2. **Thực nghiệm hiệu năng** — đặt tham số (loại đồ thị, số đỉnh, mật độ/số cạnh, số lần chạy, seed, heap cần so sánh), xem đặc tính đồ thị sinh ra, nhật ký tiến độ và bảng kết quả cập nhật dần.
3. **Kết quả tổng hợp** — xem kết quả thực nghiệm đầy đủ đã chạy sẵn (`results/summary.csv`).

Tab 2 với dữ liệu thực chỉ chọn được các bộ có sẵn trong `resources/` (xem mục dữ liệu bên dưới).

## Biên dịch lại, kiểm thử

Cần gcc hỗ trợ C11 (Windows: `scoop install gcc` hoặc w64devkit; Linux có sẵn).
```
build.bat            (Windows)         sh build.sh   (Linux)
```
Lệnh này biên dịch `engine/*.c` thành `bin/dsp.exe` (không được có cảnh báo) rồi chạy `dsp selftest` (phải in `DONE selftest ok`).

Các lệnh của lõi: `dsp selftest | stats | gen | trace | bench` (xem `dsp --help`).

## Dữ liệu

Đồ thị lớn không đưa vào kho mã (tới 1,5 GB). Tạo lại bằng:
```
python tools\prepare_real_data.py --all      (tải ~1,3 GB từ bản lưu Internet Archive của 9th DIMACS Challenge, chuẩn hóa)
```
Mọi đồ thị dùng một định dạng văn bản chuẩn: dòng 1 `n m`; `m` dòng `u v d` (đỉnh từ 0); `n` dòng `i tên x y`. Các đồ thị nhỏ nằm sẵn ở `data/small/`; thông tin các bộ dữ liệu thực ở `ke_hoach/du_lieu_thuc.md` và `resources/*.info.json`.

## Tái lập thực nghiệm và báo cáo

```
python tools\run_experiments.py              35 cấu hình x 100 lần, ~3 giờ 15 phút, cần >= 8 GB RAM (dừng/chạy tiếp được)
python tools\run_experiments.py --quick      3 lần mỗi cấu hình (~6 phút)
python tools\aggregate.py                    -> results\summary.csv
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
Giao diện tự tìm `bin/dsp.exe` và dữ liệu trong thư mục giải nén của PyInstaller (`engine_runner.app_root`).

## Kết quả chính (trên máy thực nghiệm: Intel Core i7-12700H, Windows 11, gcc 15.2.0)

| Loại đồ thị | Nhanh nhất | Mức chênh |
|---|---|---|
| Đường bộ thật (8 bộ, 264 nghìn – 23,9 triệu đỉnh), đồ thị thưa | Binary Heap | 1,6 – 2,9 lần |
| Ngẫu nhiên rất dày (tới 10^8 cạnh) | Binary Heap (gần ngang) | FH chậm hơn 3% – 20% |
| Đối kháng (mọi cạnh dư gây giảm khóa) | Fibonacci Heap | 1,6 – 1,95 lần |

Chi tiết, lý giải và đánh giá năm giả thuyết ở báo cáo và `results/NHAN_XET.md`.

## Cấu trúc thư mục

```
engine/      lõi C: đồ thị CSR, Binary Heap, Fibonacci Heap (con trỏ và chỉ số 32 bit), Dijkstra, bộ sinh đồ thị, bench, trace, selftest
gui/         giao diện Tkinter 3 tab (chỉ thư viện chuẩn của Python)
tools/       công cụ Python: chuẩn hóa dữ liệu, chạy/tổng hợp thực nghiệm
data/small/  các đồ thị nhỏ để minh họa
resources/   dữ liệu thực đã chuẩn hóa (tệp .txt lớn không có trong kho)
results/     kết quả thô (raw/), tổng hợp (summary.csv, regression.csv), nhận xét (NHAN_XET.md)
ke_hoach/    kế hoạch thực hiện, nhật ký tiến độ (TIEN_DO.md), hỏi đáp bảo vệ (hoi_dap_bao_ve.md)
```
