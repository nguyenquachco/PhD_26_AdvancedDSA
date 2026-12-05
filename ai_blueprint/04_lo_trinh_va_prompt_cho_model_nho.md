# 04. Lộ trình Triển khai Từng bước, Bộ Prompt Mẫu & 12 Lưu ý Chống Lỗi cho Mô hình AI Nhỏ (Neon)

> **Hướng dẫn sử dụng dành cho Học viên:**
> Các mô hình AI nhỏ (như Neon) hoạt động tốt nhất khi **mỗi lần giao việc chỉ yêu cầu viết 1–2 file nhỏ (< 250 dòng)**, có **đầu vào rõ ràng** (chỉ định đọc file đặc tả nào trong `ai_blueprint/`) và có **lệnh kiểm thử tự động ngay sau mỗi bước**.
> Bạn chỉ cần copy lần lượt từ **Prompt Bước 1** đến **Prompt Bước 8** dưới đây gửi cho mô hình AI nhỏ. Chỉ chuyển sang bước kế tiếp khi lệnh kiểm thử của bước hiện tại báo `OK`.

---

## PHẦN A: 12 "Bẫy Chết Người" Mô hình AI Nhỏ Phải Tránh (Guardrails)

*(Mô hình AI thực thi bắt buộc đọc kỹ 12 quy tắc này trước khi viết dòng code đầu tiên!)*

1. **Bẫy 1 – Cấm tuyệt đối "Lazy Dijkstra" trong Binary Heap:** Không được đẩy thêm bản sao `(new_dist, v)` vào Binary Heap khi giảm khóa. Bắt buộc cài đặt hàm `bin_heap_decrease_key(h, v, new_key)` dùng mảng vị trí `pos[v]` để cập nhật tại chỗ và `sift_up` trong $O(\log V)$.
2. **Bẫy 2 – Vòng lặp vô tận khi duyệt danh sách vòng trong `CONSOLIDATE` (Lỗi kinh điển số 1 của Fibonacci Heap!):**
   - Trong `CONSOLIDATE(H)`, khi duyệt qua từng nút gốc `w` trong danh sách liên kết kép vòng tròn `min[H]`, thủ tục `FIB-HEAP-LINK` sẽ thay đổi con trỏ `left`/`right` của chính các nút gốc đang duyệt! Nếu vừa duyệt bằng `w = w->right` vừa nối cây, chương trình **chắc chắn bị lặp vô tận hoặc bỏ sót nút**!
   - **Cách làm đúng bắt buộc:** Trước vòng lặp hợp nhất, đếm số cây gốc hiện tại `root_count`, lưu toàn bộ con trỏ (hoặc chỉ số) các gốc vào một mảng tạm `FibNode *roots_snapshot[root_count]` (hoặc cấp phát động nếu `root_count` lớn), sau đó duyệt `for (int i = 0; i < root_count; i++)` trên mảng `roots_snapshot` đó!
3. **Bẫy 3 – Vòng lặp vô tận khi đưa các con của `z = min[H]` lên danh sách gốc trong `EXTRACT-MIN`:**
   - Tương tự Bẫy 2, khi tách từng con `x` của `z` để chèn vào danh sách gốc, con trỏ `x->right` bị ghi đè! Bắt buộc lưu trước `next_child = x->right` và lặp đúng `degree[z]` lần (`int deg = z->degree; for (int i = 0; i < deg; i++)`).
4. **Bẫy 4 – Quên cập nhật `parent->child` trong thủ tục `CUT(H, x, y)`:**
   - Nếu `y->child == x`: khi cắt `x` khỏi danh sách con của `y`, nếu `x->right == x` (chỉ còn 1 con) thì phải gán `y->child = NULL` (hoặc `-1`); ngược lại phải gán `y->child = x->right` TRƯỚC khi tháo `x` khỏi vòng tròn! Nếu quên bước này, `y->child` sẽ trỏ nhầm lên danh sách gốc gây hỏng toàn bộ cây!
5. **Bẫy 5 – Không kiểm tra đỉnh đã tối ưu (`settled[v]`) hoặc không còn trong Heap:**
   - Trong Dijkstra, chỉ xét `v` chưa nằm trong tập đã tối ưu (`!settled[v]`). Nếu `dist[v] == INF`, có hai cách cài đặt chuẩn CLRS (thống nhất chọn **Cách CLRS chuẩn như Slide Lecture 12**): Ngay đầu thuật toán, chèn toàn bộ $V$ đỉnh vào Heap với `key[s] = 0` và `key[v != s] = INF`. Khi đó mọi cải thiện khoảng cách đều đi qua `DECREASE-KEY` đồng nhất cho cả hai loại Heap!
6. **Bẫy 6 – Lỗi JSON không hợp lệ với số vô cực `inf` / `nan` trong C:**
   - Hàm `fprintf(f, "%g", key)` trong C khi gặp `INFINITY` sẽ in chữ `inf` làm `json.load()` của Python báo lỗi cú pháp! Luôn dùng `INF = 1e18` (số thực hữu hạn rất lớn) và in `1e18` khi `key >= 1e17`.
7. **Bẫy 7 – Tương thích cả trình biên dịch `gcc` lẫn `MSVC cl.exe` trên Windows:**
   - Không dùng mảng độ dài biến (VLA `int arr[n];` – vì `MSVC cl.exe` không hỗ trợ VLA của C99!). Luôn dùng mảng tĩnh đủ lớn (như `FibNode *A[64];`) hoặc `malloc`/`calloc` rồi `free`.
   - Không dùng `<sys/time.h>` trần trụi mà không có `#ifdef _WIN32` (vì MSVC không có `<sys/time.h>`). Trên `_WIN32`, dùng `<windows.h>` với `QueryPerformanceCounter`.
8. **Bẫy 8 – Lỗi hiển thị tiếng Việt trong cửa sổ Console / Subprocess trên Windows:**
   - Trong `main.c`, trên `_WIN32` gọi `SetConsoleOutputCP(65001);` ở đầu `main()`.
   - Trong Python `subprocess.run(..., encoding="utf-8", errors="replace")`, luôn chỉ định rõ `encoding="utf-8"` (không để mặc định `cp1252` của Windows!).
9. **Bẫy 9 – Cấm trộn lẫn code ghi JSON Trace vào vòng lặp Benchmark:**
   - Hàm chạy Benchmark (`dijkstra_binary`, `dijkstra_fib_ptr`, `dijkstra_fib_pool`) chỉ đếm biến nguyên trong `HeapMetrics` (chi phí vài chu kỳ CPU, công bằng cho cả 3 cấu trúc), **tuyệt đối không ghi chuỗi hay cấp phát JSON**. Việc ghi JSON từng bước chỉ nằm riêng trong `src/tracer.c` dành cho đồ thị nhỏ $V \le 20$.
10. **Bẫy 10 – Treo giao diện Tkinter khi chạy Benchmark đồ thị lớn ($V = 3000$):**
    - Khi người dùng bấm nút `"Chạy So sánh (Benchmark)"`, gọi `subprocess.run` trong một `threading.Thread(..., daemon=True)` và cập nhật kết quả lên `ScrolledText` qua `root.after(0, callback)` để cửa sổ không bị báo *"Not Responding"* trong vài giây tính toán.
11. **Bẫy 11 – Quên kiểm chứng tự động kết quả đường đi ngắn nhất (`Verification`):**
    - Sau mỗi lần chạy Benchmark trong C, bắt buộc so sánh mảng `dist_bin[v]`, `dist_fib_ptr[v]` và `dist_fib_pool[v]` cho mọi $v \in [0, V-1]$ (`fabs(d1 - d2) < 1e-6`). Nếu lệch dù chỉ 1 đỉnh phải báo `[ERROR]` ngay lập tức! Đây chính là lưới an toàn giúp phát hiện mọi lỗi cài đặt con trỏ của AI nhỏ.
12. **Bẫy 12 – Giữ code Python cực kỳ phẳng và dễ giải thích:**
    - Không dùng metaclass, decorator phức tạp, async/await hay thư viện ngoài trong `ui/`. Chỉ dùng hàm và một lớp `App` cơ bản quản lý giao diện, có chú thích tiếng Việt ngắn gọn ở đầu mỗi hàm để học viên đọc là giải thích được ngay.

---

## PHẦN B: Lộ trình 8 Bước & Bộ Prompt Giao việc cho Mô hình AI Nhỏ (Neon)

### Bước 1: Tạo khung dự án, script biên dịch đa trình biên dịch (`build.bat`), bộ đo thời gian & đồ thị (`common.h`, `metrics`, `graph`)

**Copy Prompt sau gửi cho AI nhỏ:**
```text
Hãy đọc kỹ 3 file thiết kế trong thư mục `ai_blueprint/`:
- `ai_blueprint/02_kien_truc_va_lua_chon_cong_nghe.md`
- `ai_blueprint/03_dac_ta_ky_thuat_c_va_json.md`
- `ai_blueprint/04_lo_trinh_va_prompt_cho_model_nho.md` (đặc biệt là 12 quy tắc chống lỗi ở Phần A).

Thực hiện Bước 1 của dự án:
1. Tạo các file header và mã nguồn C chuẩn (tương thích cả GCC lẫn MSVC cl.exe, tuyệt đối không dùng VLA):
   - `include/common.h` & `include/metrics.h` & `src/metrics.c`: định nghĩa hằng `INF = 1e18`, `EPS = 1e-9`, hàm đo thời gian `now_ms()` dùng `QueryPerformanceCounter` trên `_WIN32` và `clock_gettime` trên Linux, cùng struct `HeapMetrics` và hàm khởi tạo/tính tổng phép toán cơ bản.
   - `include/graph.h` & `src/graph.c`: cài đặt `Graph` dạng Forward Star (`head`, `next`, `edges`), hàm đọc đồ thị từ file text, hàm tính thống kê đồ thị (bậc min/max/trung bình, trọng số min/max/trung bình, mật độ), và đủ 4 bộ sinh đồ thị đúng theo mục 3 của `03_dac_ta_ky_thuat_c_va_json.md` (`sparse_road`, `medium_random`, `dense_random`, `dense_adversarial`).
2. Tạo tạm `src/main.c` để test sinh thử 4 dạng đồ thị với V=100 và in thống kê ra màn hình.
3. Tạo script `build.bat` ở thư mục gốc: tự động kiểm tra:
   - Nếu có `gcc` trong PATH thì biên dịch bằng `gcc -O2 -Wall -std=c11 -Iinclude src\*.c -o bin\dijkstra_engine.exe`
   - Nếu chưa thấy trong PATH của phiên IDE hiện tại, kiểm tra đường dẫn WinGet đã cài sẵn: `C:\Users\QuachDaiHiep\AppData\Local\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\mingw64\bin\gcc.exe`
   - Nếu vẫn không có thì dự phòng gọi `vcvars64.bat` của Visual Studio 2019 và biên dịch bằng `cl /nologo /O2 /utf-8 /Iinclude src\*.c /Fe:bin\dijkstra_engine.exe`.
4. Chạy `build.bat` và chạy `bin\dijkstra_engine.exe` để xác nhận biên dịch sạch 0 lỗi và 4 bộ sinh đồ thị hoạt động đúng.
```

---

### Bước 2: Cài đặt `Binary Heap` chuẩn (có mảng ánh xạ `pos[]`) và kiểm thử độc lập

**Copy Prompt sau gửi cho AI nhỏ:**
```text
Hãy đọc lại `ai_blueprint/03_dac_ta_ky_thuat_c_va_json.md` (Mục 2.2) và Phần A của `ai_blueprint/04_lo_trinh_va_prompt_cho_model_nho.md`.

Thực hiện Bước 2:
1. Viết `include/binary_heap.h` và `src/binary_heap.c`:
   - Cài đặt đầy đủ `bin_heap_create`, `bin_heap_free`, `bin_heap_is_empty`, `bin_heap_insert`, `bin_heap_extract_min`, `bin_heap_decrease_key` (bắt buộc dùng mảng `pos[v]` đạt O(log V), cập nhật `pos[]` ở mọi lần swap trong `sift_up` và `sift_down`).
   - Ghi nhận chính xác số phép toán vào `HeapMetrics *metrics` (nếu `metrics != NULL`): `inserts`, `extract_mins`, `decrease_keys`, `key_comparisons`, `swaps_or_links`, `bytes_per_node`, `peak_memory_bytes`.
   - Thêm chú thích tiếng Việt rõ ràng giải thích vai trò của từng hàm và công thức chỉ số cha/con để dễ bảo vệ đồ án.
2. Viết hàm kiểm thử đơn vị (unit test) cho Binary Heap với 1000 phần tử ngẫu nhiên (Insert, Decrease-Key nhiều lần, Extract-Min kiểm tra thứ tự tăng dần nghiêm ngặt), biên dịch bằng `build.bat` và chạy xác nhận PASS 100%.
```

---

### Bước 3: Cài đặt `Fibonacci Heap` chuẩn dùng Con trỏ (48 bytes/node) và `Fibonacci Heap` cải tiến dùng Mảng chỉ số (32 bytes/node)

**Copy Prompt sau gửi cho AI nhỏ:**
```text
Hãy đọc kỹ Slide thuật toán trong `ai_blueprint/01_phan_tich_yeu_cau_va_ly_thuyet.md` (Mục 2.2), đặc tả struct trong `ai_blueprint/03_dac_ta_ky_thuat_c_va_json.md` (Mục 2.3 & 2.4) và các Bẫy 2, 3, 4, 7 trong `ai_blueprint/04_lo_trinh_va_prompt_cho_model_nho.md`.

Thực hiện Bước 3:
1. Viết `include/fib_heap.h` và `src/fib_heap.c` (bản dùng con trỏ 64-bit theo chuẩn CLRS / Lecture 9):
   - Cài đặt các hàm: `fib_heap_create`, `fib_heap_free`, `fib_heap_insert`, `fib_heap_minimum`, `fib_heap_extract_min`, `fib_heap_consolidate` (nhớ chụp mảng gốc tạm trước khi lặp!), `fib_heap_link`, `fib_heap_decrease_key`, `fib_heap_cut` (nhớ cập nhật `y->child` trước khi tháo `x`!), `fib_heap_cascading_cut`, và `fib_heap_potential` trả về `t(H) + 2*m(H)`.
   - Ghi nhận đầy đủ các bộ đếm vào `HeapMetrics *metrics`.
2. Viết `include/fib_heap_pool.h` và `src/fib_heap_pool.c` (bản cải tiến dùng mảng liên tục và chỉ số `int32_t`, `-1` là NIL, `sizeof(FibNodePool) == 32` byte đúng theo ý tưởng nghiên cứu thêm trong `Problems.md`).
3. Viết hàm kiểm thử gắt gao (stress test) với 2000 nút: thực hiện xen kẽ Insert, hàng nghìn lần Decrease-Key kích hoạt Cut & Cascading-Cut, và Extract-Min; đối chiếu kết quả rút ra từng bước giữa `BinaryHeap`, `FibHeap` và `FibHeapPool` phải khớp nhau 100% và `sizeof(FibNodePool) == 32`. Biên dịch bằng `build.bat` và chạy kiểm tra!
```

---

### Bước 4: Cài đặt Thuật toán `Dijkstra`, Chế độ `bench` và `suite` trong `dijkstra.c` & `main.c`

**Copy Prompt sau gửi cho AI nhỏ:**
```text
Hãy đọc kỹ `ai_blueprint/03_dac_ta_ky_thuat_c_va_json.md` (Mục 1, 3, 4) và Bẫy 5, 8, 9, 11 trong `ai_blueprint/04_lo_trinh_va_prompt_cho_model_nho.md`.

Thực hiện Bước 4:
1. Viết `include/dijkstra.h` và `src/dijkstra.c`:
   - Cài đặt 3 hàm chạy thuật toán Dijkstra thuần túy (không vướng bất kỳ lệnh ghi file/JSON nào):
     + `dijkstra_binary_heap(const Graph *g, int src, double *dist, int *parent, HeapMetrics *m)`
     + `dijkstra_fib_heap_ptr(const Graph *g, int src, double *dist, int *parent, HeapMetrics *m)`
     + `dijkstra_fib_heap_pool(const Graph *g, int src, double *dist, int *parent, HeapMetrics *m)`
   - Cả 3 hàm đều khởi tạo chèn toàn bộ V đỉnh vào Heap (`key[src] = 0`, `key[v != src] = INF`) theo đúng mã giả CLRS/Lecture 12 để so sánh công bằng số phép toán.
   - Viết hàm `verify_distances(int V, const double *d1, const double *d2)` kiểm tra sai lệch `< 1e-6`.
2. Cập nhật `src/main.c` hỗ trợ hoàn chỉnh 2 lệnh CLI:
   - `dijkstra_engine.exe bench <graph_type> <V> <density_or_deg> <num_sources> <seed> [csv_path]`
   - `dijkstra_engine.exe suite <output_csv_path>`
   Bảng in ra `stdout` phải căn cột thẳng hàng, rõ ràng kiểu cửa sổ Console tiếng Việt UTF-8 (`SetConsoleOutputCP(65001)`), hiển thị đầy đủ: thống kê đồ thị đầu vào, kích thước byte mỗi node, kiểm chứng đúng đắn `[OK]`, thời gian trung bình (ms), bộ nhớ đỉnh (KB), số phép Insert / Extract-Min / Decrease-Key / Cuts / Cascading-Cuts / Tổng bước cơ bản / Hệ số hằng C.
3. Biên dịch và chạy thử trên cả 4 dạng đồ thị (`sparse_road`, `medium_random`, `dense_random`, `dense_adversarial`) với V=1000 để xác nhận kết quả khớp 100%.
```

---

### Bước 5: Cài đặt Bộ Ghi Vết Từng Bước (`src/tracer.c`) cho Chế độ Mô phỏng Đồ thị Nhỏ

**Copy Prompt sau gửi cho AI nhỏ:**
```text
Hãy đọc kỹ Mục 4, 5 và 6 trong `ai_blueprint/03_dac_ta_ky_thuat_c_va_json.md` và Bẫy 6 trong `ai_blueprint/04_lo_trinh_va_prompt_cho_model_nho.md`.

Thực hiện Bước 5:
1. Viết `include/tracer.h` và `src/tracer.c` tách biệt hoàn toàn với code benchmark:
   - Cài đặt hàm `run_dijkstra_trace_json(const Graph *g, int src, int target, const char *json_path)`.
   - Chạy mô phỏng từng bước cho Binary Heap (`binary_trace`) và Fibonacci Heap (`fib_trace`), ghi lại các bước chi tiết (`INIT`, `EXTRACT_MIN`, `CONSOLIDATE`, `RELAX_FAIL`, `DECREASE_KEY`, `CUT_AND_CASCADE`, `FINISH`) kèm chuỗi mô tả tiếng Việt rõ ràng `op_detail` (lưu ý: hiển thị tên đỉnh dạng `1..V` tức `v + 1` trong lời giải thích tiếng Việt để khớp với Slide bài giảng, trong khi chỉ số mảng trong JSON giữ `0..V-1`).
   - Đảm bảo JSON hợp lệ 100% (không in `inf`, dùng `1e18` cho vô cực; thoát ký tự chuỗi an toàn).
2. Nối lệnh `dijkstra_engine.exe trace <input_graph_txt> <src> <target> <output_json>` vào `src/main.c`.
3. Tạo 2 file đồ thị test trong `bin/`:
   - Đồ thị 6 đỉnh 9 cạnh từ Slide Bài giảng 12 (Mục 6 Preset 1) -> kiểm tra đường đi ngắn nhất từ đỉnh 0 đến 5 ra đúng `13`!
   - Đồ thị 10 đỉnh kích hoạt Cascading-Cut (Mục 6 Preset 4) -> dùng lệnh Python `python -c "import json; d=json.load(open('bin/test_trace.json', encoding='utf-8')); ..."` kiểm tra JSON đọc thành công và có bước `m_marked > 0` cũng như có bước `CASCADING-CUT`!
```

---

### Bước 6: Xây dựng Giao diện Python `tkinter` – Tab 1 (Mô phỏng Từng bước Đồ thị + 2 Heap)

**Copy Prompt sau gửi cho AI nhỏ:**
```text
Hãy đọc kỹ `ai_blueprint/02_kien_truc_va_lua_chon_cong_nghe.md` (Mục 2 & 3), `ai_blueprint/03_dac_ta_ky_thuat_c_va_json.md` (Mục 5 & 6) và Bẫy 8, 10, 12 trong `ai_blueprint/04_lo_trinh_va_prompt_cho_model_nho.md`.

Thực hiện Bước 6 (chỉ dùng thư viện chuẩn Python 3: `tkinter`, `ttk`, `scrolledtext`, `json`, `subprocess`, `math`, `os`, `threading` – KHÔNG cài thêm bất kỳ thư viện ngoài nào):
1. Tạo `ui/presets.py`: chứa đủ 4 đồ thị mẫu (Preset 1: Ví dụ Slide Bài giảng 12 - 6 đỉnh; Preset 2: Đồ thị thưa 8 đỉnh; Preset 3: Đồ thị dày 7 đỉnh; Preset 4: Kịch bản kích hoạt Mark & Cascading-Cut 10 đỉnh) kèm tọa độ `(x, y)` bố trí thoáng đẹp, cộng thêm chức năng sinh ngẫu nhiên đồ thị nhỏ (5–12 đỉnh) hoặc sửa/nhập danh sách cạnh trực tiếp.
2. Tạo `ui/visualizer.py`: viết các hàm vẽ trên `tkinter.Canvas` cực kỳ rõ ràng, có chú thích tiếng Việt từng phần:
   - `draw_graph(...)`: vẽ cạnh (có trọng số, tô đậm mũi tên cây đường đi ngắn nhất `parent[v]`, tô màu đỏ/cam cạnh đang xét `active_edge`), vẽ đỉnh (màu xám = chưa xét, xanh dương nhạt = trong Heap, vàng cam = đỉnh `u` vừa Extract-Min, xanh lá = đã tối ưu `settled`), hiển thị nhãn khoảng cách `d=...` ngay tại mỗi đỉnh.
   - `draw_binary_heap(...)`: vẽ cả **cây nhị phân** VÀ **thanh mảng `data[]` + bảng `pos[]`** ở phía dưới, tô sáng các ô đang so sánh/đổi chỗ (`highlight_indices`).
   - `draw_fib_heap(...)`: vẽ danh sách các cây gốc (có mũi tên chỉ rõ con trỏ `min[H]`), vẽ các nút con theo bậc, **tô màu đen chữ trắng (hoặc viền kép nổi bật) cho các nút bị đánh dấu `mark == 1`**, và hiển thị thanh thông số `n(H)`, `t(H)`, `m(H)` và hàm thế năng `Φ(H) = t(H) + 2m(H)` ở góc trên!
3. Tạo `ui/app.py` với Tab 1 `"1. Mô phỏng Từng bước (Step-by-Step)"`:
   - Bố cục chia khung trực quan: Bên trái là Đồ thị + Khung điều khiển & Giải thích bước hiện tại; Bên phải chia trên/dưới hiển thị đồng thời **Binary Heap** (ở trên) và **Fibonacci Heap** (ở dưới), kèm các nút điều khiển (`|< Đầu`, `<< Bước trước`, `Tự động chạy / Tạm dừng`, `Bước tiếp >>`, `Cuối >|`, thanh trượt tốc độ và thanh trượt nhảy bước; cho phép khóa đồng bộ theo lượt đỉnh hoặc bước vi mô của từng Heap).
4. Tạo `run_demo.bat` để chạy kiểm tra không có lỗi cú pháp hay ngoại lệ khi nạp cả 4 Preset.
```

---

### Bước 7: Hoàn thiện Giao diện Python `tkinter` – Tab 2 (So sánh Hiệu năng Benchmark & Console)

**Copy Prompt sau gửi cho AI nhỏ:**
```text
Thực hiện Bước 7 để hoàn thiện Tab 2 `"2. Thực nghiệm & So sánh Hiệu năng (Benchmark)"` trong `ui/app.py`:
1. Phía trên là bảng tham số thí nghiệm thân thiện:
   - Chọn loại đồ thị (`sparse_road`, `medium_random`, `dense_random`, `dense_adversarial`, hoặc `"Chạy tất cả 4 dạng để đối chiếu"`).
   - Nhập số đỉnh `V` (ví dụ 200..4000), mật độ cạnh / bậc trung bình, số đỉnh xuất phát lấy trung bình (`num_sources`), `seed`.
   - Các nút: `"Chạy Benchmark Đơn"`, `"Chạy Bộ Thực nghiệm Tổng hợp (Suite -> CSV)"`, `"Xóa màn hình Console"`.
2. Phía dưới chia 2 phần rõ ràng:
   - Bên trái (chiếm ~65%): Ô văn bản `ScrolledText` nền tối chữ sáng font monospace (`Consolas`) hiển thị toàn bộ kết quả chạy từ `dijkstra_engine.exe` giống hệt cửa sổ Console (có thanh cuộn, copy được text).
   - Bên phải (chiếm ~35%): Một `tkinter.Canvas` vẽ biểu đồ cột/đường trực quan so sánh ngay **Thời gian chạy (ms)**, **Số phép toán cơ bản** và **Bộ nhớ đỉnh (KB)** giữa `Binary Heap`, `FibHeap (Con trỏ 48B)` và `FibHeap (Mảng chỉ số 32B)` mà không cần thư viện vẽ ngoài!
3. Chạy thử lệnh gọi ngầm trong luồng phụ (`threading.Thread`) để đảm bảo giao diện mượt mà, không treo cửa sổ.
```

---

### Bước 8: Chạy Thực nghiệm Đầy đủ & Soạn thảo Báo cáo Khoa học bằng LaTeX (`report/`)

**Copy Prompt sau gửi cho AI nhỏ:**
```text
Hãy đọc kỹ:
- `Problems.md` (dòng 26–48: cấu trúc báo cáo yêu cầu)
- `ai_blueprint/05_dan_y_bao_cao_latex_va_bao_ve.md`
- Mẫu định dạng LaTeX của Học viện Kỹ thuật Quân sự trong `samples/report/main.tex`.

Thực hiện Bước 8:
1. Chạy `bin\dijkstra_engine.exe suite results/benchmark_suite.csv` để thu thập số liệu thực nghiệm thật 100% trên máy tính này cho cả 4 họ đồ thị ở nhiều quy mô đỉnh `V`. Tạo các file dữ liệu `.dat` trong `report/plot/` từ số liệu thật đó.
2. Xây dựng bộ mã nguồn LaTeX hoàn chỉnh trong thư mục `report/` (`main.tex`, `latexmkrc`, `chapters/mo_dau.tex`, `chuong1.tex`..`chuong4.tex`, `ket_luan.tex`, `tai_lieu.tex`, `phu_luc.tex`) dùng `xelatex`, gói `pgfplots` vẽ biểu đồ trực tiếp từ số liệu thực nghiệm và `tikz` vẽ sơ đồ cấu trúc Binary Heap / Fibonacci Heap / Kiến trúc phần mềm.
   - Đảm bảo điền đúng thông tin Nhóm 12 – Lớp Cao học K38A từ `Problems.md` và copy `resources/Images/logo.png` vào `report/images/logo.png`.
3. Biên dịch bằng `latexmk -xelatex main.tex` (có sẵn tại `C:\texlive\2026\bin\windows`) và kiểm tra 0 lỗi biên dịch, không tràn lề (overfull hbox lớn), bảng biểu và công thức toán học hiển thị chuẩn xác, sẵn sàng upload lên Overleaf!
```
