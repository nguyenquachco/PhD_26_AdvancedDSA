# Bước 09 — Giao diện đồ họa (Python + Tkinter, chỉ thư viện chuẩn)

**Mục tiêu:** phần mềm demo 3 tab: (1) mô phỏng từng bước trên đồ thị nhỏ; (2) chạy thực nghiệm với tham số tùy chọn, hiển thị đặc tính đồ thị và log tiến độ; (3) xem kết quả tổng hợp.

**Nguyên tắc:** GUI **không** cài lại thuật toán; mọi tính toán do `bin/dsp` làm (D4, D5). Mỗi file ≤ ~400 dòng, chú thích tiếng Việt. Chia thành 3 phiên làm việc: 09a → 09b → 09c.

## 09a. `gui/engine_runner.py` + `gui/app.py` + `gui/draw.py` (phần biểu đồ)

**`engine_runner.py`**
- `find_engine()` → đường dẫn `bin/dsp.exe` (Windows) / `bin/dsp`; không có → trả `None`, GUI hiện hộp thoại hướng dẫn chạy `build.bat`.
- `class EngineJob`: chạy `subprocess.Popen([...], stdout=PIPE, stderr=STDOUT, text=True, encoding="utf-8", errors="replace", bufsize=1, creationflags=CREATE_NO_WINDOW trên Windows)`; 1 **luồng (thread)** đọc từng dòng và đẩy `(loại, nội_dung)` vào `queue.Queue`; phương thức `stop()` → `terminate()`.
- Phân tích tiền tố: `LOG`, `PROGRESS a b`, `GRAPH {json}`, `RUN {json}`, `DONE`, `ERROR`; dòng khác coi như `LOG`.
- TẠI SAO dùng thread + queue: Tkinter chỉ được cập nhật từ luồng chính; luồng đọc không được chạm vào widget. Luồng chính dùng `root.after(100, poll)` để lấy hàng đợi.

**`app.py`**: cửa sổ 1280×800, `ttk.Notebook` 3 tab, thanh trạng thái dưới cùng (đường dẫn engine, phiên bản). Chạy được bằng `python gui\app.py` hoặc nhấp đúp `run_demo.bat` (`@start "" pythonw gui\app.py`).

**`draw.py` (phần biểu đồ)** — hàm vẽ trên `tk.Canvas`, không dùng matplotlib:
- `draw_bar_chart(canvas, labels, series: dict[name → list], colors, title, y_label, log_scale=False)` — cột nhóm, có trục, vạch chia, chú giải.
- `draw_line_chart(canvas, x, series, ..., log_x=False, log_y=False)` — đường có điểm đánh dấu.
- `draw_histogram(canvas, bin_labels, counts, title)`.
- Màu cố định cho 3 heap (dùng thống nhất cả GUI và báo cáo): BH = xanh dương `#1f77b4`, FH = cam `#ff7f0e`, FHP = xanh lá `#2ca02c`.

## 09b. `gui/tab_bench.py` — Tab 2 "Thực nghiệm hiệu năng"

```
┌─ Tham số ───────────────────────────────┐┌─ Đặc tính đồ thị ──────────────────────┐
│ Loại đồ thị: (•) Ngẫu nhiên mô phỏng    ││ Số đỉnh n          50 000              │
│              ( ) Đối kháng đầy đủ       ││ Số cạnh m          1 600 000            │
│              ( ) Đối kháng dải          ││ Bậc TB / min / max 64 / 12 / 131       │
│              ( ) Dữ liệu thực [road-NY_264346 ▼] ││ Mật độ    0,128 %                │
│ Số đỉnh N   [50000 ]                    ││ Trọng số min/TB/max ...                │
│ Mật độ      [Trung bình d=64 ▼] → M     ││ Thành phần liên thông 1                │
│ Số cạnh M   [1600000]                   ││ Bộ nhớ đồ thị     38,4 MB              │
│ k (dải)     [100]                       ││ [Histogram bậc] [Histogram trọng số]   │
│ Số lần chạy [100]  Seed [2026]          │└────────────────────────────────────────┘
│ [x] Sinh lại đồ thị mỗi lần chạy        │┌─ Kết quả ──────────────────────────────┐
│ Heap: [x] Binary [x] Fibonacci [x] Fib-pool│ Treeview: Heap | Thời gian TB±CI (ms) | │
│ Ước tính bộ nhớ: ~0,1 GB / 15,7 GB RAM  ││ extract | decrease | so sánh | đổi chỗ │
│ [ Chạy ] [ Dừng ] [ Mở thư mục kết quả ]││ link | cut | cascade | bộ nhớ heap | C │
└─────────────────────────────────────────┘│ + biểu đồ cột thời gian 3 heap         │
┌─ Nhật ký ────────────────────────────────────────────────────────────────────────┐
│ [09:12:01] Sinh đồ thị lần 37/100 ... 1,2 s                                       │
│ [09:12:03] [run 37/100] BH 340,1 ms | FH 410,7 ms | FHP 300,2 ms | còn ~2 phút 10 s│
│ ███████████████████░░░░░░░░░░░ 37%                                                │
└──────────────────────────────────────────────────────────────────────────────────┘
```

Hành vi:
- "Dữ liệu thực": combobox liệt kê các file `resources/*_<n>.txt` hiện có (kèm số đỉnh, dung lượng); khi chọn, hiện ngay thống kê đọc từ `.info.json` (nguồn, đơn vị trọng số, số lỗi đã lọc) mà không cần nạp file. Có thêm nút "Chọn tệp khác..." cho file định dạng chuẩn bất kỳ.
- Chọn "Mật độ" (Thưa d=4 / TB thấp d=16 / TB d=64 / Dày d=256 / Rất dày d=1024 / Cực dày d=4000 / Tự nhập) → tự điền M = d·N/2, chặn ≤ 10^8.
- Loại "Đối kháng đầy đủ" → khóa ô M, hiển thị m = n(n−1)/2; chặn n ≤ 14 142. Loại "dải" → bật ô k.
- **Ước tính bộ nhớ** ≈ `40·M + 120·N` byte; lấy RAM máy bằng `ctypes` (`GlobalMemoryStatusEx` trên Windows; nơi khác bỏ qua). Nếu > 70 % RAM → hộp thoại cảnh báo trước khi chạy.
- Nút Chạy: kiểm tra hợp lệ (N ≥ 2, M ≥ N, runs ≥ 1) → gọi `dsp bench ... --out results/gui/<thời_gian>.csv`. Khi chạy: khóa các ô tham số, bật nút Dừng.
- `GRAPH` → cập nhật bảng đặc tính + 2 histogram. `RUN` → cộng dồn vào bảng kết quả (tính trung bình, CI ngay trong GUI bằng `statistics`). `PROGRESS` → thanh tiến độ. `LOG` → thêm dòng có giờ vào ô nhật ký, tự cuộn xuống. `ERROR` → tô đỏ + hộp thoại.
- Kết quả: cột "C" = hằng số `C_ops` như bước 08.

## 09c. `gui/tab_demo.py` — Tab 1 "Mô phỏng từng bước" và `gui/tab_results.py` — Tab 3

**Tab 1:**

```
[Đồ thị: (Giáo trình 6 đỉnh ▼)] [Mở tệp...] [Sinh ngẫu nhiên: n[8] m[14] seed[1] (Sinh)]
[Heap: (•) Binary ( ) Fibonacci ( ) Fib-pool]  [Nguồn: 1] [Đích: (không)]  [▶ Chạy mô phỏng]
┌── Đồ thị (Canvas) ─────────────────────┐┌── Cấu trúc heap (Canvas) ───────────────┐
│  đỉnh tô màu theo trạng thái,          ││ BH: cây nhị phân + mảng                │
│  nhãn d=..., cạnh đang xét màu cam,    ││ FH: danh sách gốc, cây con, nút đánh   │
│  cây đường đi ngắn nhất tô đậm         ││     dấu tô xám, mũi tên "min"          │
└────────────────────────────────────────┘└────────────────────────────────────────┘
[⏮] [◀ Lùi] [Tiến ▶] [⏭]  [▶▶ Tự chạy]  Tốc độ [—o———]   Bước 7 / 23
┌── Bảng dist / prev / trạng thái (Treeview) ─┐┌── Nhật ký thao tác bước hiện tại ─────┐
│ Đỉnh | d | Đỉnh trước | Trạng thái          ││ extract-min → 3 (key 2)                │
│ ...                                          ││ xét cạnh 3–2 (w=2): 5 → 4, decrease-key│
└──────────────────────────────────────────────┘│ cut(2) khỏi cha 4 ; mark(4)            │
 Thống kê đồ thị: n, m, bậc TB, mật độ, trọng số min/max     └────────────────────────────────────────┘
 Bộ đếm hiện tại: insert / extract / decrease / so sánh / link / cut / cascade
```

- Danh sách đồ thị có sẵn = các file trong `data/small/` (Giáo trình, Thưa, Trung bình, Dày, Đối kháng 8, Cascade demo). Dữ liệu thực **không** đưa vào Tab 1 (quá lớn cho trace).
- "Sinh ngẫu nhiên" gọi `dsp gen --type small ... --out data/small/_tam.txt` rồi nạp.
- Nạp đồ thị: GUI tự đọc file định dạng chuẩn (Python) để vẽ và tính thống kê nhỏ. **Mọi chỗ hiển thị đỉnh dùng cột `name`** (giáo trình: "1".."6"), ô "Nguồn"/"Đích" cũng chọn theo tên; khi gọi `dsp` thì đổi sang chỉ số từ 0. Tọa độ dùng để vẽ (co giãn vừa canvas); nếu mọi tọa độ bằng 0 → bố trí đỉnh trên vòng tròn. **Tọa độ có trục y hướng LÊN** (vĩ độ) nên khi vẽ trên Canvas phải lật trục y.
- "Chạy mô phỏng": gọi `dsp trace` (chạy nhanh, đọc hết đầu ra), tách thành danh sách bước theo `snapshot`; Tiến/Lùi chỉ là đổi chỉ số bước rồi vẽ lại (không chạy lại engine).
- Chú giải màu cố định ở góc canvas. Kết thúc: hiện đường đi từ nguồn tới đích (nếu chọn) bằng `prev`.
- Vẽ cây FH: mỗi cây được vẽ đệ quy, bề rộng cây = tổng bề rộng các cây con; các gốc xếp ngang từ trái sang phải theo thứ tự danh sách gốc.

**Tab 3 "Kết quả tổng hợp":** nút "Nạp results/summary.csv" (tự nạp khi mở nếu có) → combobox chọn nhóm (E2…E6) → bảng (Treeview) + biểu đồ đường/cột (thời gian, số phép toán, bộ nhớ; tùy chọn trục log). TẠI SAO cần tab này: thực nghiệm đầy đủ mất nhiều giờ, khi bảo vệ chỉ cần mở kết quả đã chạy sẵn, còn Tab 2 dùng để chạy minh họa trực tiếp với quy mô vừa phải.

## Đóng gói cho máy không có Python (làm ở bước 12)
`pyinstaller --onefile --windowed --name DemoDijkstraHeap --add-data "bin;bin" --add-data "data;data" gui\app.py` — chỉ cài PyInstaller trên máy build (`.venv`), máy chạy không cần gì. `find_engine()` phải tìm cả trong `sys._MEIPASS` khi chạy dạng đóng gói.

## Kết quả cần đạt
- [ ] `python gui\app.py` mở được trên máy chỉ có Python chuẩn (thử trong `.venv` trống không cài gói nào).
- [ ] Tab 1: chạy đồ thị giáo trình với FH, tiến/lùi đủ các bước, kết quả cuối d = [0,3,2,8,10,13]; `cascade_demo.txt` thấy được sự kiện cascade trên hình.
- [ ] Tab 2: N = 50 000, d = 64, 10 lần → log chạy dần, thanh tiến độ chạy, bảng đặc tính & kết quả cập nhật; nút Dừng dừng ngay.
- [ ] Tab 3 hiển thị `summary.csv`.
- [ ] Chụp ảnh màn hình mỗi tab (PNG, cắt gọn) vào `report/images/` cho báo cáo.

## Lưu ý / bẫy
- Không gọi `subprocess.run` (chặn) trên luồng chính cho lệnh `bench` → giao diện bị "đơ".
- Treeview với hàng nghìn dòng chậm: chỉ hiển thị bảng tổng hợp, không đổ từng dòng RUN.
- Font tiếng Việt: dùng font mặc định của hệ thống ("Segoe UI" trên Windows) — đủ dấu.
- Độ phân giải cao (HiDPI) trên Windows: gọi `ctypes.windll.shcore.SetProcessDpiAwareness(1)` trong `try/except` để chữ không bị mờ.
