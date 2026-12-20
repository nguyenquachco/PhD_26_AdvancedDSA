# CLAUDE.md — Quy tắc chung cho dự án BTL "Binary Heap vs Fibonacci Heap trong Dijkstra"

Đề bài: `Problems.md`. Kế hoạch từng bước: `ke_hoach/README.md` (đọc `ke_hoach/00_phan_tich_va_thiet_ke.md` trước mọi việc).

## TRẠNG THÁI HIỆN TẠI (cập nhật 2026-12-06 tối)

**DỰ ÁN ĐÃ HOÀN THÀNH các bước 01–12 (trừ phần đóng gói .exe và commit git — chờ quyết định của người dùng).**
- Lõi C (`engine/`), công cụ (`tools/`), giao diện (`gui/`), dữ liệu thực (`resources/`), thực nghiệm đầy đủ 35 cấu hình x 100 lần (`results/`, nhận xét ở `results/NHAN_XET.md`), báo cáo LaTeX biên dịch sạch (`report/main.pdf`, 86 trang, thân báo cáo ~43 trang gồm mở đầu đến kết luận), `README.md`, `ke_hoach/hoi_dap_bao_ve.md`.
- Nhật ký chi tiết từng bước: `ke_hoach/TIEN_DO.md`.

**Việc còn lại / cần người dùng quyết định:**
1. Điền mã học viên trên trang bìa (`report/main.tex`, 4 ô `[mã học viên: cần điền]`); xác nhận tên đơn vị trên bìa (đang lấy theo báo cáo mẫu).
2. Đối chiếu tài liệu tham khảo (`report/chapters/tai_lieu.tex`) với nguồn gốc: năm, tập, trang; đặc biệt phát biểu kết quả Noshita 1985 (kỳ vọng số lần giảm khóa ~ n ln(m/n)) và nhận xét gán cho Cherkassky–Goldberg–Radzik 1996 / Chen et al. 2007 ở cuối mục 4.4.
3. Đóng gói `DemoDijkstraHeap.exe` bằng PyInstaller (cần `pip install pyinstaller` vào `.venv`; hướng dẫn ở README, CHƯA làm, CHƯA thử trên máy khác).
4. Commit git (chưa commit gì; `bin/dsp.exe` nên được commit; `results/environment.json` ghi `git_commit` cũ `ebaf105` — nên chạy lại ghi hoặc nêu rõ khi commit mới).
5. Thân báo cáo ~43 trang so với yêu cầu ~35: nếu cần rút gọn, đặt `\setstretch{1.0}` hoặc cắt bớt Chương 3.
6. `Problems.md` dòng 13 còn câu dở dang và nhắc SuiteSparse (người dùng tự sửa, AI không sửa).
7. Thử demo trên một máy khác thật (đã thử trên bản sao thư mục tối thiểu với Python chuẩn: chạy được).

## Nguyên tắc tối thượng
1. **Đơn giản, dễ hiểu, dễ bảo vệ** hơn là nhanh/khéo. Nhóm phải tự giải thích được từng dòng mã trước hội đồng.
2. **Ít phụ thuộc:** lõi C chỉ dùng thư viện chuẩn C (+ `windows.h`/`psapi.h` để đo thời gian/bộ nhớ). Python chỉ dùng thư viện chuẩn (Tkinter, csv, json, statistics, subprocess). Không `pip install` gì cho phần chạy (PyInstaller chỉ dùng khi đóng gói).
3. **Không bịa số liệu, không bịa tài liệu tham khảo.** Mọi con số trong báo cáo phải truy được về `results/`.
4. Làm **đúng phạm vi bước** được giao; muốn đổi quyết định thiết kế trong `ke_hoach/00` → hỏi người dùng.

## Quy ước mã
- Mã C trong `engine/`, C11, biên dịch: `build.bat` (gcc `-O2 -std=c11 -Wall -Wextra -static`, **không** `-march=native`). Phải hết cảnh báo.
- Chú thích **tiếng Việt có dấu**; tên định danh tiếng Anh. Mỗi file/hàm có khối chú thích đầu; thân hàm chú thích theo `Bước 1, 2, …`; chỗ quan trọng có `TẠI SAO: …`.
- Tiền tố: `bh_`, `fh_`, `fhp_`, `graph_`, `gen_`, `dijkstra_`. Kiểu khóa/khoảng cách: `dist_t` (int64).
- Mọi file đồ thị dùng **định dạng chuẩn** (`ke_hoach/00` mục 6): `n m`; m dòng `u v d`; n dòng `i name x y`. Đỉnh đánh số **từ 0** trong file và trong C; giao diện/hình hiển thị đỉnh theo cột `name`.
- Dữ liệu thực đã chuẩn hóa nằm ở `resources/*_<n>.txt` (tạo bởi `tools/prepare_real_data.py`); không dùng các file `.mtx` cũ.
- Dòng gửi GUI: tiền tố `LOG|PROGRESS|GRAPH|RUN|DONE|ERROR`, luôn `fflush(stdout)`.

## Kiểm tra trước khi báo "xong"
- `build.bat` thành công và `bin\dsp.exe selftest` PASS (từ bước 05 trở đi).
- Chạy đủ checklist "Kết quả cần đạt" của bước, dán kết quả lệnh thật.
- Cập nhật `ke_hoach/TIEN_DO.md`.

## Không được làm
- Không commit file dữ liệu lớn (`resources/**/*.mtx`, `resources/raw/`, `resources/road-*.txt`), `.venv/`, file tạm LaTeX.
- Không sửa `Problems.md`; không sửa tay dữ liệu trong `resources/` (muốn đổi thì sửa và chạy lại `tools/prepare_real_data.py`).
- Không sửa mã C trong lúc đang chạy thực nghiệm bước 10 (nếu buộc phải sửa: chạy lại toàn bộ).
