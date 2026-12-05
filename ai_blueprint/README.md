# Hồ sơ Phân tích & Bản Thiết kế Chi tiết cho Dự án (AI Blueprint)

Thư mục `ai_blueprint/` lưu trữ toàn bộ kết quả khảo sát trung gian, quyết định kiến trúc, đặc tả kỹ thuật khóa cứng và bộ hướng dẫn từng bước để các mô hình AI nhỏ hơn (như **Neon**) có thể đọc và hoàn thành trọn vẹn bài tập lớn mà không bị lệch thiết kế hay phát sinh lỗi.

## Danh mục Tài liệu theo Thứ tự Đọc

1. **[01_phan_tich_yeu_cau_va_ly_thuyet.md](./01_phan_tich_yeu_cau_va_ly_thuyet.md)**
   - Tổng hợp yêu cầu từ `Problems.md`, trích lọc kiến thức/ký hiệu chuẩn từ bộ slide của TS. Nguyễn Mạnh Hùng (`Lecture 1`, `Lecture 2-2`, `Lecture 9`, `Lecture 11`, `Lecture 12`), đồ thị mẫu 6 đỉnh 9 cạnh từ Bài giảng 12, và 3 luận điểm học thuật then chốt (bao gồm lý giải nghịch lý đồ thị dày ngẫu nhiên và cải tiến Fibonacci Heap mảng chỉ số 32-byte).
2. **[02_kien_truc_va_lua_chon_cong_nghe.md](./02_kien_truc_va_lua_chon_cong_nghe.md)**
   - Lý giải lựa chọn **Windows Native** thay vì WSL2, lựa chọn **Python 3 chuẩn (`tkinter` 0 thư viện ngoài) + C11 CLI độc lập (`dijkstra_engine.exe`)**, kiểm kê công cụ đã có sẵn trên máy và cây thư mục chuẩn của dự án.
3. **[03_dac_ta_ky_thuat_c_va_json.md](./03_dac_ta_ky_thuat_c_va_json.md)**
   - Đặc tả khóa cứng (Frozen Spec): các `struct` C (`Graph`, `HeapMetrics`, `BinaryHeap` có `pos[]`, `FibHeap` con trỏ 48-byte, `FibHeapPool` mảng chỉ số 32-byte), công thức 4 họ đồ thị sinh tự động, giao diện lệnh CLI, JSON Schema của file `trace.json` và 4 đồ thị mẫu (Presets).
4. **[04_lo_trinh_va_prompt_cho_model_nho.md](./04_lo_trinh_va_prompt_cho_model_nho.md)**
   - **12 quy tắc chống lỗi kinh điển (Guardrails)** cho mô hình AI nhỏ và **Bộ 8 Prompt mẫu Copy-Paste** chia nhỏ từng bước có kèm lệnh kiểm thử sau mỗi bước.
5. **[05_dan_y_bao_cao_latex_va_bao_ve.md](./05_dan_y_bao_cao_latex_va_bao_ve.md)**
   - Dàn ý chi tiết báo cáo LaTeX kế thừa mẫu chuẩn của Học viện Kỹ thuật Quân sự (`samples/report/main.tex` với XeLaTeX + `pgfplots` + `tikz`) và bộ câu hỏi – đáp trọng tâm khi bảo vệ trước hội đồng.
6. **[slides_extracted/](./slides_extracted/)**
   - Nội dung văn bản thuần (`.txt`) đã trích xuất sẵn từ các file `.ppt` (nhị phân OLE2 cũ) và `.pptx` trong `resources/Slides/` để các mô hình AI nhỏ (vốn không tự đọc được file `.ppt` nhị phân) có thể tra cứu trực tiếp khi cần.
