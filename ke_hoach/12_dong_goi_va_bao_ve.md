# Bước 12 — Đóng gói, kiểm tra trên máy khác, chuẩn bị bảo vệ

## 1. Đóng gói
- `README.md` ở gốc dự án (tiếng Việt): giới thiệu, cấu trúc thư mục, **3 cách chạy demo**:
  1. Nhấp đúp `DemoDijkstraHeap.exe` (bản đóng gói, không cần cài gì).
  2. Nhấp đúp `run_demo.bat` (cần Python ≥ 3.10 bản chuẩn từ python.org — có sẵn Tkinter).
  3. Dòng lệnh: `bin\dsp.exe --help`.
  Cách biên dịch lại (cài gcc), cách chạy lại thực nghiệm, cách biên dịch báo cáo.
- Đóng gói GUI (trên máy build): `.venv\Scripts\pip install pyinstaller` rồi lệnh ở bước 09. Kiểm tra exe chạy được khi **chép sang thư mục khác**.
- Gói nộp (`Nhom12_BTL.zip`): mã nguồn, `bin/dsp.exe`, `DemoDijkstraHeap.exe`, `data/`, `results/`, `report/main.pdf`, `README.md`. Dữ liệu thực: kèm `openflights_3188.txt`, `road-NY_*.txt` (nhỏ, đủ demo) và **mọi file `.info.json`**; các file đường bộ lớn **không** kèm — README hướng dẫn tạo lại bằng `python tools\prepare_real_data.py --all`.

## 2. Kiểm tra trên "máy sạch"
- Dùng 1 máy/tài khoản Windows khác (hoặc Windows Sandbox) không có gcc, không có Python:
  - [ ] `DemoDijkstraHeap.exe` mở được; Tab 1 chạy được đồ thị giáo trình; Tab 2 chạy N = 50 000, d = 16, 10 lần; Tab 3 hiển thị kết quả.
  - [ ] `bin\dsp.exe selftest` PASS.
- Nếu Windows Defender chặn exe tự đóng gói: ghi hướng dẫn "More info → Run anyway" trong README, và luôn có phương án 2 (Python).

## 3. Kịch bản demo khi bảo vệ (5–7 phút)
1. Tab 1 – đồ thị giáo trình, Binary Heap: tiến từng bước 3–4 bước, chỉ ra sift-up khi decrease-key.
2. Đổi sang Fibonacci Heap: chỉ ra insert "lười", consolidate khi extract-min.
3. `cascade_demo.txt`: chỉ ra cut + cascading cut + mark.
4. Tab 2: N = 50 000, d = 4 rồi d = 1024, 20 lần — chỉ log tiến độ, đặc tính đồ thị, bảng kết quả.
5. Tab 2: đối kháng n = 4 000 — số decrease-key = m − n + 1, so sánh số phép toán.
6. Tab 3: biểu đồ tổng hợp, nêu khuyến nghị.

## 4. Câu hỏi hội đồng có thể hỏi (chuẩn bị câu trả lời trong `ke_hoach/hoi_dap_bao_ve.md` — AI soạn nháp, nhóm tự hiểu và sửa)
1. Tại sao FH lý thuyết tốt hơn mà thực tế lại chậm hơn (nếu kết quả như vậy)? → hằng số, cache, số decrease-key thực tế nhỏ (Noshita).
2. Chứng minh decrease-key O(1) khấu hao? Vì sao cần `mark`?
3. Vì sao bậc tối đa là O(log n)? Liên hệ số Fibonacci thế nào?
4. Dijkstra sai khi nào? (trọng số âm) Vì sao?
5. Đồ thị đối kháng hoạt động thế nào? Vì sao công thức có n²?
6. Đo bộ nhớ thế nào? Vì sao FH con trỏ 48 byte mà thực tế tốn hơn? (`malloc` overhead, `node_of`)
7. 100 lần chạy để làm gì? CI95 nghĩa là gì?
8. Vì sao dùng chèn-khi-gặp thay vì chèn sẵn n đỉnh? Ảnh hưởng thế nào đến so sánh?
9. Dữ liệu đường bộ lấy từ đâu, trọng số là gì, đã lọc những lỗi nào? Vì sao không dùng các bộ SuiteSparse/networkrepository? (không có trọng số)
10. Hằng số C tính thế nào, ý nghĩa?
11. Có cách nào nhanh hơn cả hai? (radix heap, Dial với trọng số nguyên nhỏ, contraction hierarchies cho bản đồ thực)
12. Cấu trúc CSR là gì, vì sao không dùng ma trận kề?

## 5. Kết quả cần đạt
- [ ] Gói nộp hoàn chỉnh; đã thử trên máy sạch.
- [ ] `hoi_dap_bao_ve.md` có câu trả lời ngắn gọn cho 12 câu trên.
- [ ] Mỗi thành viên chạy thử demo được trên máy mình.
