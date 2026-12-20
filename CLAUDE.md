# CLAUDE.md — Quy tắc chung cho dự án BTL "Binary Heap vs Fibonacci Heap trong Dijkstra"

Đề bài: `Problems.md`. Kế hoạch từng bước: `ke_hoach/README.md` (đọc `ke_hoach/00_phan_tich_va_thiet_ke.md` trước mọi việc).

## TRẠNG THÁI HIỆN TẠI (cập nhật 2026-12-06 tối)

**DỰ ÁN ĐÃ HOÀN THÀNH các bước 01–12 (trừ phần đóng gói .exe và commit git — chờ quyết định của người dùng).**
- Mã nguồn 4 phần (tái cấu trúc 2026-12-20, xem mục "Cấu trúc mã nguồn"): `core/`, `benchmark/`, `tools/`, `gui/`; dữ liệu thực (`resources/`), dữ liệu thực (`resources/`), thực nghiệm đầy đủ 35 cấu hình x 100 lần (`results/`, nhận xét ở `results/NHAN_XET.md`), báo cáo LaTeX biên dịch sạch (`report/main.pdf`, 86 trang, thân báo cáo ~43 trang gồm mở đầu đến kết luận; Chương 3, ảnh giao diện, phụ lục đã cập nhật theo mã 4 phần ngày 2026-12-20), `README.md`, slide bảo vệ `slide/Bao_ve_BTL.pptx`, hỏi đáp `ke_hoach/hoi_dap_bao_ve.md`, `ke_hoach/hoi_dap_100_cau.md` (116 câu, PDF `hoi_dap_116_cau.pdf`).
- Nhật ký chi tiết từng bước: `ke_hoach/TIEN_DO.md`.

**Việc còn lại / cần người dùng quyết định:**
1. Điền mã học viên trên trang bìa (`report/main.tex`, 4 ô `[mã học viên: cần điền]`); xác nhận tên đơn vị trên bìa (đang lấy theo báo cáo mẫu).
2. Đối chiếu tài liệu tham khảo (`report/chapters/tai_lieu.tex`) với nguồn gốc: năm, tập, trang; đặc biệt phát biểu kết quả Noshita 1985 (kỳ vọng số lần giảm khóa ~ n ln(m/n)) và nhận xét gán cho Cherkassky–Goldberg–Radzik 1996 / Chen et al. 2007 ở cuối mục 4.4.
3. Đóng gói `DemoDijkstraHeap.exe` bằng PyInstaller (cần `pip install pyinstaller` vào `.venv`; hướng dẫn ở README, CHƯA làm, CHƯA thử trên máy khác).
4. Commit git (chưa commit gì; bốn file `bin/*.exe` nên được commit; `results/environment.json` ghi `git_commit` cũ `ebaf105` — nên chạy lại ghi hoặc nêu rõ khi commit mới).
5. Thân báo cáo ~43 trang so với yêu cầu ~35: nếu cần rút gọn, đặt `\setstretch{1.0}` hoặc cắt bớt Chương 3.
6. `Problems.md` dòng 13 còn câu dở dang và nhắc SuiteSparse (người dùng tự sửa, AI không sửa).
7. Thử demo trên một máy khác thật (đã thử trên bản sao thư mục tối thiểu với Python chuẩn: chạy được).

## Nguyên tắc tối thượng
1. **Đơn giản, dễ hiểu, dễ bảo vệ** hơn là nhanh/khéo. Nhóm phải tự giải thích được từng dòng mã trước hội đồng.
2. **Ít phụ thuộc:** lõi C chỉ dùng thư viện chuẩn C (+ `windows.h`/`psapi.h` để đo thời gian/bộ nhớ). Python chỉ dùng thư viện chuẩn (Tkinter, csv, json, statistics, subprocess). Không `pip install` gì cho phần chạy (PyInstaller chỉ dùng khi đóng gói).
3. **Không bịa số liệu, không bịa tài liệu tham khảo.** Mọi con số trong báo cáo phải truy được về `results/`.
4. Làm **đúng phạm vi bước** được giao; muốn đổi quyết định thiết kế trong `ke_hoach/00` → hỏi người dùng.

## Quy ước mã
- Cấu trúc mã nguồn (4 phần):
  - `core/` — nội dung môn học, học viên tự viết: `common`, `graph` (CSR), `data_structures/` (`binary_heap`, `fib_heap`, `fib_heap_pool`, `any_heap.h`), `algorithms/dijkstra`, `benchmark/benchmark.c` (chương trình đo, chuyển vào core 2026-12-20), `tests/core_tests.c`. Cấu trúc dữ liệu và thuật toán không đo thời gian, không đọc file, không in kết quả (chỉ `benchmark.c` bấm giờ và ghi CSV). Cung cấp giao diện đọc thô (`bh_get_item`, `fh_get_node`/`fhp_get_node` -> `fib_node_view_t`, `g_heap_event`, `op_stats_t`). Chú thích chi tiết nhất: mỗi hàm nêu chức năng, ý tưởng, tham số; mỗi lời gọi nêu ý định và lý do chọn tham số.
  - `benchmark/` — phần Python của đánh giá hiệu năng: `run_experiments.py` (gọi `bin/benchmark.exe`), `experiments.json`, `aggregate.py`.
  - `tools/` — `graphlib/` (io, gen, clean, stats, util), `graphtool.c`, `prepare_real_data.py`, `make_small_graphs.py`, `find_demo_case.py`.
  - `gui/` — giao diện Tkinter, `trace/trace.c` (chạy từng bước, JSON), `report_export/` (bảng/hình cho `report/`).
  - Phụ thuộc một chiều: `benchmark`, `tools`, `gui` dùng `core`; `core` không dùng gì ngoài thư viện chuẩn C.
- Mã C: C11, biên dịch: `build.bat` (gcc `-O2 -std=c11 -Wall -Wextra -static`, **không** `-march=native`) ra 4 chương trình `bin/core_tests.exe`, `bin/graphtool.exe`, `bin/benchmark.exe`, `bin/trace.exe`. Phải hết cảnh báo.
- Chú thích **tiếng Việt có dấu**; tên định danh tiếng Anh. Trong `core/` chỉ dùng chú thích dòng `//` (không dùng `/* */`; dòng chú thích không được kết thúc bằng `\`). Mỗi file/hàm có khối chú thích đầu; thân hàm chú thích theo `Bước 1, 2, …`; chỗ quan trọng có `TẠI SAO: …`.
- Tên kiểu tự khai báo trong `core/`: snake_case có đuôi `_t` (`graph_t`, `edge_t`, `op_stats_t`, `sssp_result_t`, `binary_heap_t`, `bh_item_t`, `fib_heap_t`, `fib_node_t`, `fib_heap_pool_t`, `fib_pool_node_t`, `fib_node_view_t`, `any_heap_t`, `heap_kind_t`, `heap_event_fn_t`, `dist_t`). `heap_id_t` (trong `core/benchmark/benchmark.c`). Kiểu khai báo ngoài `core/` giữ nguyên tên.
- Tiền tố: `bh_`, `fh_`, `fhp_`, `any_`, `core_`, `graph_`, `gen_`, `dijkstra_`. Kiểu khóa/khoảng cách: `dist_t` (int64).
- Mọi file đồ thị dùng **định dạng chuẩn** (`ke_hoach/00` mục 6): `n m`; m dòng `u v d`; n dòng `i name x y`. Đỉnh đánh số **từ 0** trong file và trong C; giao diện/hình hiển thị đỉnh theo cột `name`.
- Dữ liệu thực đã chuẩn hóa nằm ở `resources/*_<n>.txt` (tạo bởi `tools/prepare_real_data.py`); không dùng các file `.mtx` cũ.
- Dòng gửi GUI: tiền tố `LOG|PROGRESS|GRAPH|RUN|DONE|ERROR`, luôn `fflush(stdout)`.

## Kiểm tra trước khi báo "xong"
- `build.bat` thành công (nó tự chạy `bin\core_tests.exe` -> `DONE core_tests ok` và `bin\graphtool.exe selftest` -> `DONE graphtool selftest ok`).
- Chạy đủ checklist "Kết quả cần đạt" của bước, dán kết quả lệnh thật.
- Cập nhật `ke_hoach/TIEN_DO.md`.

## Không được làm
- Không commit file dữ liệu lớn (`resources/**/*.mtx`, `resources/raw/`, `resources/road-*.txt`), `.venv/`, file tạm LaTeX.
- Không sửa `Problems.md`; không sửa tay dữ liệu trong `resources/` (muốn đổi thì sửa và chạy lại `tools/prepare_real_data.py`).
- Không sửa mã C trong lúc đang chạy thực nghiệm bước 10 (nếu buộc phải sửa: chạy lại toàn bộ).
