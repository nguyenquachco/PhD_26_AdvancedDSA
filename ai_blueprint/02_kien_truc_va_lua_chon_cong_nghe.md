# 02. Tư vấn Môi trường (Windows vs WSL2), Công nghệ Giao diện và Kiến trúc Tổng thể

> Tài liệu này giải đáp hai câu hỏi cốt lõi về lựa chọn hệ điều hành và ngôn ngữ giao diện, đồng thời chốt kiến trúc phần mềm đơn giản nhất để học viên dễ dàng giải thích 100% mã nguồn trước hội đồng chấm thi và để các mô hình AI nhỏ (như Neon) lập trình không gặp lỗi.

---

## 1. Lập trình trực tiếp trên Windows hay trên máy ảo WSL2 cài Ubuntu?

### Khuyến nghị dứt khoát: **Lập trình và chạy trực tiếp trên Windows (Native Windows)**
*(Mã nguồn C vẫn viết chuẩn C11 đa nền tảng để có thể biên dịch trên Linux/WSL2 bất cứ lúc nào nếu thành viên khác trong nhóm cần).*

**5 lý do thực tế dựa trên chính cấu hình máy của bạn và yêu cầu bài tập:**
1. **Độ chính xác khi đo hiệu năng (Benchmark) và bộ nhớ đệm CPU:** Khác với bài tập lớn môn Phân tích dữ liệu lớn (cần cụm 8 container Docker Hadoop/Hive trên WSL2 ngốn 12 GB RAM), bài tập lớn này đo tốc độ thực thi thuật toán ở mức mili-giây / micro-giây và đánh giá hiệu ứng bộ nhớ đệm (CPU Cache). Chạy trực tiếp trên Windows bằng bộ đếm phần cứng `QueryPerformanceCounter` cho kết quả sát phần cứng thật nhất, không bị nhiễu lập lịch ảo hóa Hyper-V của WSL2.
2. **An toàn và sắc nét tuyệt đối khi bảo vệ trước hội đồng:** Ứng dụng giao diện chạy gốc trên Windows mở lên tức thì trong chưa đầy 1 giây bằng 1 cú nhấp đúp (`run_demo.bat`), chữ và hình vẽ sắc nét trên máy chiếu, không lo lỗi X11/WSLg mờ chữ, đơ cửa sổ hay thiếu RAM của máy ảo.
3. **Thuận tiện xuất biểu đồ và biên dịch báo cáo LaTeX:** Máy Windows của bạn đã cài sẵn **TeX Live 2026** (`C:\texlive\2026\bin\windows\xelatex.exe` và `latexmk.exe`). Để mọi thứ trên cùng Windows giúp chụp ảnh màn hình giao diện và xuất file dữ liệu `.dat`/`.csv` đưa thẳng vào thư mục `report/` cực kỳ liền mạch.
4. **100% công cụ bắt buộc ĐÃ CÓ SẴN trên máy Windows hiện tại của bạn:**
   - **Trình biên dịch C 64-bit:** Máy đã có sẵn **MSVC `cl.exe`** (Visual Studio 2019 Professional + Windows 10 SDK `10.0.19041.0`) — đã kiểm tra biên dịch chạy thành công mã C 64-bit (`sizeof(void*) = 8`). Ngoài ra có thể cài thêm `gcc` (MinGW-w64) qua 1 lệnh `winget` nếu muốn dùng cú pháp `gcc`.
   - **Môi trường Giao diện:** Máy đã có sẵn **Python 3.14.10** kèm thư viện chuẩn **`tkinter` (Tk 9.0)** — không cần cài thêm bất kỳ thư viện giao diện ngoài nào.
   - **Biên dịch báo cáo PDF:** Đã có sẵn **TeX Live 2026 (`xelatex`, `latexmk`)**.
5. **Tương thích chéo dễ dàng:** Trong C chỉ cần dùng `#ifdef _WIN32` đúng 10 dòng ở hàm đo thời gian thực (`QueryPerformanceCounter` trên Windows vs `clock_gettime` trên Linux). Toàn bộ thuật toán hoàn toàn không phụ thuộc hệ điều hành.

---

## 2. Lựa chọn Ngôn ngữ & Công nghệ cho Phần Giao diện (UI)

### Khuyến nghị tối ưu: **Python 3 thuần sử dụng thư viện chuẩn `tkinter` (`ttk` + `Canvas` + `ScrolledText`) gọi chương trình C độc lập (`dijkstra_engine.exe`) qua dòng lệnh (`subprocess`) và file JSON/Text**

### Bảng so sánh các phương án giao diện

| Phương án | Số ngôn ngữ phải hiểu | Thư viện cài thêm | Độ dễ giải thích từng dòng code trước hội đồng | Độ an toàn khi giao cho AI nhỏ (Neon) code | Đánh giá |
|---|---|---|---|---|---|
| **Python `tkinter` + gọi file `.exe` C qua `subprocess`/JSON** | **C + Python cơ bản** | **0 thư viện** (có sẵn trong Python) | **10/10** – Chỉ gồm lệnh vẽ hình tròn `create_oval`, đoạn thẳng `create_line`, chữ `create_text` và ô `ScrolledText` | **10/10** – Không bao giờ lỗi con trỏ giữa C và Python, không lệch phiên bản thư viện | **TỐI ƯU NHẤT** |
| Python `tkinter`/`PySide6` gắn C qua `ctypes` (`.dll`) | C + Python + FFI `ctypes` | 0 (hoặc PySide6) | **6/10** – Phải giải thích ép kiểu con trỏ `POINTER(Structure)`, cấp phát/giải phóng bộ nhớ xuyên ngôn ngữ | **5/10** – AI nhỏ rất hay gây lỗi `Segmentation Fault` / lệch byte alignment 64-bit khi truyền cây Fibonacci qua `ctypes` | Không nên |
| Python `PySide6` (Qt) | C + Python OOP Qt | Đã có sẵn PySide6 | **6/10** – Phải giải thích cơ chế `Signal/Slot`, `QGraphicsScene`, `QGraphicsItem`, kế thừa lớp phức tạp | **6/10** – AI nhỏ hay nhầm API giữa PyQt5 và PySide6 | Hơi nặng |
| Web (HTML/CSS/JS + Flask) | C + Python + HTML + CSS + JS (5 thứ!) | Flask/FastAPI | **4/10** – Rất dễ bị trừ điểm nếu thầy hỏi sâu cơ chế bất đồng bộ `fetch/async`, DOM, thư viện vẽ JS | **5/10** – Nhiều tầng giao tiếp dễ đứt gãy | Rủi ro cao |
| Đồ họa thuần C (Win32 API / SDL2 / Raylib / GTK) | C + API đồ họa phức tạp | Cần cài SDK đồ họa | **3/10** – Code quản lý cửa sổ/font tiếng Việt dài gấp 5 lần code thuật toán, rất khó giải thích | **3/10** – AI nhỏ cực dễ viết lỗi biên dịch hoặc treo cửa sổ | Rất rủi ro |

### Tại sao giao tiếp qua `dijkstra_engine.exe` (CLI + JSON/Text) tốt hơn hẳn nhúng `.dll` (`ctypes`)?
1. **Phần C độc lập tuyệt đối 100%:** Nếu thầy chấm thi yêu cầu *"Em tắt giao diện đi, chạy riêng code C trên cửa sổ lệnh cho thầy xem"*, bạn mở cmd gõ `bin\dijkstra_engine.exe bench ...` là chạy ngay lập tức!
2. **Đo Benchmark chính xác tuyệt đối (Zero UI Overhead):** Ở chế độ Benchmark (Tab 2), chương trình C tự sinh đồ thị lớn trong RAM, chạy thuật toán tốc độ tối đa, tự kiểm tra đối chiếu kết quả `dist[]` giữa Binary Heap và Fibonacci Heap để đảm bảo đúng 100%, rồi in bảng thống kê ra `stdout`. Python chỉ đọc `stdout` và đổ nguyên văn vào ô `ScrolledText` (giống hệt cửa sổ Console như bạn muốn!).
3. **Biến bài toán Mô phỏng từng bước phức tạp thành siêu đơn giản:**
   - Ở chế độ Demo từng bước (Tab 1) với đồ thị nhỏ ($V \le 15$), chương trình C chạy thuật toán trong `< 5 ms` và xuất ra file `trace.json` chứa danh sách các **"bức ảnh chụp trạng thái" (Step Snapshots)** sau mỗi thao tác của thuật toán (cả trạng thái Đồ thị, Binary Heap và Fibonacci Heap).
   - Bên Python dùng `json.load()` (có sẵn) đọc thành một mảng `steps[]`.
   - Nhờ vậy, nút **`Bước tiếp >>`** chỉ là `idx += 1`, nút **`<< Bước trước` (Tua lùi để giảng lại cho thầy xem!)** chỉ là `idx -= 1`, nút **`Tự động chạy`** chỉ là hàm hẹn giờ `after(ms)`! Hoàn toàn không cần giữ trạng thái con trỏ phức tạp giữa Python và C!

---

## 3. Sơ đồ Kiến trúc và Tổ chức Thư mục Dự án

```text
FinalProject/
├── Problems.md                     # Đề bài gốc và định hướng báo cáo
├── build.bat                       # Script tự động tìm gcc hoặc MSVC cl.exe để biên dịch C -> bin/dijkstra_engine.exe
├── run_demo.bat                    # Script biên dịch (nếu chưa có) và mở ngay giao diện Python
│
├── include/                        # Các file header (.h) tách biệt rõ ràng từng module C
│   ├── common.h                    # Hằng số INF, kiểu dữ liệu, bộ đo thời gian đa nền tảng
│   ├── metrics.h                   # Struct đếm số phép toán và bộ nhớ tiêu thụ
│   ├── graph.h                     # Struct đồ thị danh sách kề + bộ sinh 4 dạng đồ thị + thống kê đầu vào
│   ├── binary_heap.h               # Struct & nguyên mẫu hàm Binary Min-Heap (có mảng pos[])
│   ├── fib_heap.h                  # Struct & nguyên mẫu hàm Fibonacci Heap chuẩn (dùng con trỏ 48-byte/node)
│   ├── fib_heap_pool.h             # Struct & nguyên mẫu hàm Fibonacci Heap cải tiến (mảng chỉ số 32-byte/node)
│   ├── dijkstra.h                  # Nguyên mẫu hàm Dijkstra cho từng loại Heap + hàm kiểm chứng kết quả
│   └── tracer.h                    # Bộ ghi lịch sử từng bước ra JSON cho đồ thị nhỏ (tách khỏi benchmark)
│
├── src/                            # Mã nguồn C11 thuần (PHẦN CHẤM ĐIỂM CHÍNH)
│   ├── metrics.c
│   ├── graph.c
│   ├── binary_heap.c
│   ├── fib_heap.c
│   ├── fib_heap_pool.c
│   ├── dijkstra.c
│   ├── tracer.c
│   └── main.c                      # Điểm vào CLI hỗ trợ lệnh: bench, trace, export_suite
│
├── ui/                             # Giao diện Python 3 chuẩn (Tkinter - ĐƠN GIẢN, DỄ GIẢI THÍCH)
│   ├── app.py                      # Cửa sổ chính gồm 2 Tab (Mô phỏng từng bước & So sánh Benchmark)
│   ├── visualizer.py               # Các hàm vẽ Canvas thuần túy (vẽ Đồ thị, vẽ Binary Heap, vẽ Fibonacci Heap)
│   └── presets.py                  # Các đồ thị mẫu cỡ nhỏ (gồm đồ thị Slide Lecture 12 & đồ thị Cascading-Cut)
│
├── bin/                            # Chứa file thực thi sau biên dịch (dijkstra_engine.exe) và file tạm trace.json
├── results/                        # Chứa file CSV / .dat kết quả thực nghiệm để đưa vào báo cáo LaTeX
├── report/                         # Báo cáo LaTeX (kế thừa mẫu samples/report/ của Học viện KTQS)
└── ai_blueprint/                   # Thư mục lưu hồ sơ phân tích và hướng dẫn chi tiết cho mô hình AI nhỏ
```

### Nguyên tắc Vàng trong Tổ chức File
- **Mỗi file `.c` và `.py` đều dưới 300 dòng, chỉ làm đúng 1 nhiệm vụ duy nhất.**
- Khi hội đồng hỏi về **Binary Heap**, mở đúng `src/binary_heap.c` (~120 dòng).
- Khi hội đồng hỏi về **Fibonacci Heap chuẩn**, mở đúng `src/fib_heap.c` (~220 dòng).
- Khi hội đồng hỏi về **cải tiến bộ nhớ 32-byte & cache**, mở đúng `src/fib_heap_pool.c` (~220 dòng).
- Khi hội đồng hỏi về **Dijkstra**, mở đúng `src/dijkstra.c` (~150 dòng).
- Khi hội đồng hỏi về **cách giao diện vẽ cây/đồ thị**, mở đúng `ui/visualizer.py` (~220 dòng chỉ toàn lệnh `create_oval`, `create_line`, `create_text`).
