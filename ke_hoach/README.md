# Kế hoạch thực hiện Bài tập lớn — Nhóm 12

**Đề tài:** So sánh hiệu quả của Binary Heap và Fibonacci Heap trong giải bài toán đường đi ngắn nhất (Dijkstra) trên đồ thị có mật độ cạnh khác nhau.

Bộ kế hoạch này được viết để **một mô hình nhẹ (Sonnet) thực hiện từng bước**, mỗi bước trong một phiên làm việc riêng, và để **nhóm đọc hiểu được** để bảo vệ.

## 1. Danh sách bước

| Bước | File | Kết quả chính | Ai làm | Phụ thuộc |
|---|---|---|---|---|
| 00 | `00_phan_tich_va_thiet_ke.md` | (đọc — không làm) Phân tích, quyết định thiết kế, kiến trúc, quy ước | — | — |
| 01 | `01_moi_truong_va_khung_du_an.md` | gcc, thư mục, `build.bat`, `common.h/.c`, `dsp --help` | **Người dùng cài gcc** + AI | — |
| 02 | `02_do_thi_va_doc_du_lieu.md` | CSR, đọc/ghi định dạng chuẩn, `dsp stats`, đồ thị nhỏ (dữ liệu thực **đã chuẩn hóa sẵn**, xem `du_lieu_thuc.md`) | AI (đã xong — xem TIEN_DO) | 01 |
| 03 | `03_binary_heap.md` | `binary_heap.c` + kiểm thử | AI | 01 |
| 04 | `04_fibonacci_heap.md` | `fib_heap.c`, `fib_heap_pool.c` + kiểm thử | AI (2 phiên: 04a con trỏ, 04b pool) | 01 |
| 05 | `05_dijkstra_va_selftest.md` | 3 Dijkstra + bản O(n²) + `dsp selftest` | AI | 02, 03, 04 |
| 06 | `06_sinh_do_thi.md` | Bộ sinh `geo`, `adv`, `band`, `small`; `dsp gen` | AI | 05 |
| 07 | `07_bench_va_trace.md` | `dsp bench`, `dsp trace` | AI | 06 |
| 08 | `08_cong_cu_python.md` | `run_experiments.py`, `aggregate.py`, `trace_to_tikz.py`, `find_demo_case.py` | AI | 07 |
| 09 | `09_giao_dien.md` | GUI Tkinter 3 tab | AI (3 phiên: 09a, 09b, 09c) | 07, 08 |
| 10 | `10_chay_thuc_nghiem.md` | Số liệu 100 lần chạy, `NHAN_XET.md` | **Người dùng chạy máy** + AI phân tích | 08 |
| 11 | `11_bao_cao_latex.md` | Báo cáo LaTeX ~35 trang | AI (7 phiên: 11a–11g) + nhóm duyệt | 09, 10 (Ch.1–2 có thể viết sớm, song song bước 03–08) |
| 12 | `12_dong_goi_va_bao_ve.md` | README, exe đóng gói, kiểm tra máy sạch, hỏi đáp bảo vệ | AI + người dùng | tất cả |

Đường găng: 01 → 02 → 03 → 04 → 05 → 06 → 07 → 08 → 10 (chạy qua đêm) → 11 (Ch.4) → 12.
Có thể làm song song: Ch.1, Ch.2 báo cáo (11b–11d) trong lúc làm 03–08; GUI (09) trong lúc máy chạy thực nghiệm (10).

## 2. Cách giao việc cho Sonnet (mẫu câu lệnh)

Mở phiên mới (Claude Code, chọn model Sonnet) tại thư mục dự án, dán:

```
Bạn thực hiện BƯỚC <XX> của dự án. Hãy đọc theo thứ tự:
  1) CLAUDE.md
  2) ke_hoach/00_phan_tich_va_thiet_ke.md
  3) ke_hoach/<file của bước XX>
Chỉ làm đúng phạm vi bước này. Khi xong, chạy toàn bộ mục "Kết quả cần đạt",
báo cáo từng mục ĐẠT/CHƯA ĐẠT kèm kết quả lệnh thật, và cập nhật ke_hoach/TIEN_DO.md.
Nếu gặp điểm chưa rõ hoặc muốn thay đổi quyết định thiết kế, dừng lại và hỏi tôi.
```

Với bước chia nhỏ, ghi rõ: "Bước 04a — chỉ làm bản con trỏ `fib_heap.c`".

**Kiểm tra sau mỗi bước (người dùng làm, 5–10 phút):**
1. Đọc lướt mã mới: chú thích có đủ "Bước 1, 2…" và "TẠI SAO" không? Bạn có tự giải thích lại được không?
2. Tự chạy lại `build.bat` (từ bước 05: có `selftest`).
3. Commit: `git add -A && git commit -m "Bước XX: ..."` — mỗi bước một commit để dễ quay lại.

## 3. Theo dõi tiến độ
`ke_hoach/TIEN_DO.md` — AI cập nhật cuối mỗi bước: ngày, bước, trạng thái, ghi chú, vấn đề còn tồn đọng.

## 4. Ghi chú về phiên bản trước
Commit `ebaf105` chứa một bản làm trước đó (bởi công cụ khác). Bộ kế hoạch này **làm lại từ đầu** với thiết kế đơn giản hơn; không sao chép mã cũ để tránh lẫn quy ước. Có thể tham khảo nội dung trích xuất slide cũ bằng `git show ebaf105:"ai_blueprint/slides_extracted/<tên file>.txt"`.
