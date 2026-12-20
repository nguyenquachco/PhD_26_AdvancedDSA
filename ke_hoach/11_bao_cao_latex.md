# Bước 11 — Báo cáo LaTeX (~35 trang, không tính phụ lục và tài liệu tham khảo)

**Mục tiêu:** báo cáo XeLaTeX biên dịch được trên máy (TeX Live 2026 đã có) và trên Overleaf; dễ hiểu với cả thành viên yếu thuật toán.

**Cách làm với mô hình nhẹ:** mỗi chương là **một phiên làm việc riêng** (11a … 11g). Sau mỗi chương biên dịch thử `latexmk -xelatex main.tex` trong `report/`.

## 0. Khung (11a)

Sao chép cấu trúc từ `resources/sample_report/`:
- `report/main.tex`: giữ nguyên preamble của mẫu (font TeX Gyre Termes, DejaVu Sans Mono, geometry, tikz, pgfplots, `\tepma`, `\code`…). Thêm: `\usepackage{amsthm}` + môi trường `dinhly` (Định lý), `bode` (Bổ đề), `dinhnghia` (Định nghĩa), `vidu` (Ví dụ), `chungminh` (Chứng minh); `\usepackage{algorithm}` + `\usepackage{algpseudocode}` (đổi tên "Thuật toán"); `\usetikzlibrary{trees,shapes,calc}`; `\input{figures/styles}`.
- Trang bìa: "HỌC VIỆN KỸ THUẬT QUÂN SỰ / VIỆN CÔNG NGHỆ THÔNG TIN VÀ TRUYỀN THÔNG" (giống mẫu — **người dùng xác nhận lại tên đơn vị**), logo `images/logo.png` (chép từ `resources/Images/logo.png`), "BÁO CÁO BÀI TẬP LỚN", "Học phần: Cấu trúc dữ liệu và thuật toán nâng cao", đề tài, Nhóm 12 gồm 4 thành viên, Lớp Cao học K38A, Giảng viên Đại tá, TS Phạm Văn Việt (lấy từ `Problems.md`), "HÀ NỘI, 2026".
- Mục lục, danh mục hình, bảng, từ viết tắt (BH, FH, FHP, SSSP, CSR, CI, RAM, LCC…).
- `report/README.md`: cách biên dịch (giống mẫu: XeLaTeX, chạy 2 lần; Overleaf: Menu → Compiler → XeLaTeX).
- `latexmkrc`: `$pdf_mode = 5;` (xelatex).

## 1. Phân bổ trang và nội dung

| File | Phần | Trang | Nội dung chính |
|---|---|---|---|
| `mo_dau.tex` | Mở đầu (11b) | 2–3 | Vai trò của CTDL & thuật toán; đánh đổi (thời gian ↔ bộ nhớ ↔ độ phức tạp cài đặt); Big-O che giấu hằng số → cần đo thực tế; tình huống thực tế (dẫn đường giao thông, mạng bay, UAV); mục tiêu, phạm vi, đóng góp (gồm cải tiến FHP), bố cục báo cáo |
| `chuong1.tex` | Ch.1 Bài toán và thuật toán Dijkstra (11b) | 8 | Đồ thị, biểu diễn (ma trận kề vs danh sách kề vs CSR — hình); bài toán SSSP, đầu vào/ra; **mục "Dữ liệu đầu vào"** (xem mục 1a dưới đây); khó khăn của cách thông thường (vét cạn, O(n²) với n = 24 triệu); **Dijkstra**: ý tưởng tham lam, mã giả có đánh số dòng, giải thích *từng dòng làm gì / vì sao*; **chạy tay trên đồ thị giáo trình** (bảng từng bước + hình TikZ 3–4 trạng thái); **chứng minh tính đúng đắn** (bất biến + phản chứng); vì sao trọng số âm làm hỏng; hàng đợi ưu tiên là "nút thắt" → dẫn sang Ch.2 |
| `chuong2.tex` | Ch.2 Binary Heap, Fibonacci Heap và phân tích độ phức tạp (11c, 11d) | 13 | Xem mục 2 dưới đây |
| `chuong3.tex` | Ch.3 Cài đặt chương trình (11e) | 6 | Kiến trúc (hình sơ đồ khối TikZ: GUI ↔ dsp ↔ file); lý do chọn C + Tkinter; cây thư mục; bảng file/hàm/nhiệm vụ; CSR; giao thức stdout; logic lệnh `bench` (lưu đồ); giao diện (ảnh 3 tab, mô tả từng thành phần và *sau mỗi thao tác cái gì được cập nhật*); 4–5 đoạn mã quan trọng (`sift_up`, `consolidate`, `cascading_cut`, vòng lặp Dijkstra, struct 48 vs 32 byte) — mỗi đoạn ≤ 25 dòng, có giải thích |
| `chuong4.tex` | Ch.4 Thực nghiệm và đánh giá (11f) | 8 | Xem mục 3 dưới đây |
| `ket_luan.tex` | Kết luận (11g) | 1 | Đã làm gì; 4–5 kết quả chính bằng số; hạn chế; hướng phát triển (pairing heap, radix heap, Dial, lazy deletion, A*, song song) |
| `tai_lieu.tex` | Tài liệu tham khảo | — | Xem mục 4 |
| `phu_luc.tex` | Phụ lục | — | A. Ảnh giao diện đầy đủ; B. Biểu đồ bổ sung; C. Mã nguồn C (`\tepma{code/...}` — chép `engine/*.c,*.h` vào `report/code/`); D. Môi trường & cách tái lập (cài gcc, build, **tải và chuẩn hóa dữ liệu thực bằng `tools/prepare_real_data.py`**, chạy GUI, chạy thực nghiệm, biên dịch báo cáo, cấu hình máy, thời gian chạy); E. Phân công nhóm |

## 1a. Mục "Dữ liệu đầu vào" trong Ch.1 (bắt buộc, ~1,5 trang) — nguồn số liệu: `ke_hoach/du_lieu_thuc.md` và các `resources/*.info.json`

1. **Nhóm dữ liệu tự tạo:** ngẫu nhiên mô phỏng thực tế (`geo` — tóm tắt 6 bước sinh, các mức mật độ theo bậc TB), đối kháng đầy đủ và đối kháng dải (công thức + 1 câu ý tưởng; chi tiết ở Ch.2), đồ thị nhỏ demo và ví dụ giáo trình.
2. **Nhóm dữ liệu thực:**
   - Nguồn: mạng đường bộ Mỹ (dữ liệu TIGER/Line của Cục Điều tra Dân số Mỹ) do cuộc thi *9th DIMACS Implementation Challenge – Shortest Paths* công bố, trọng số là **độ dài thật của đoạn đường (0,1 m)**; bản gốc lấy qua Internet Archive vì trang của cuộc thi đã ngừng hoạt động. Openflights: sân bay – tuyến bay, trọng số km.
   - Lý do chọn: có trọng số thật (khác bộ SuiteSparse/networkrepository chỉ có cấu trúc), có tọa độ, phủ **4 khoảng kích thước** (< 1 triệu; 1–3 triệu; 3–10 triệu; > 10 triệu đỉnh) → khảo sát được sự thay đổi theo n trên dữ liệu thật; nêu rõ: đồ thị thực dày rất khó tìm, nên openflights là đại diện "trung bình" và đồ thị dày được bổ sung bằng dữ liệu tự tạo.
   - **Quy trình tiền xử lý** (5 bước B1–B5: tọa độ hỏng, khuyên, gộp cung trùng/2 chiều lấy min, kiểm tra trọng số với khoảng cách chim bay, giữ thành phần liên thông lớn nhất) — kèm bảng **số lỗi phát hiện ở từng bước cho từng bộ**.
   - **Định dạng chuẩn** của file (3 phần: `n m`; m dòng `u v d`; n dòng `i name lon lat`) + ví dụ 5 dòng đầu.
   - **Bảng đặc tính** mọi bộ: tên, vùng, n, m, bậc TB/min/max, trọng số min/trung vị/max, dung lượng file.
   - 1 hình: phân bố bậc (cột) của 2–3 bộ đường bộ và openflights (pgfplots, số liệu từ `.info.json`) — cho thấy đường bộ có bậc ≤ ~9, đường bay có bậc tới 248 (sân bay trung tâm).
   - Hạn chế dữ liệu: trang DIMACS cảnh báo dữ liệu có lỗi (đứt đoạn đường cao tốc, cầu); openflights có một số mã sân bay gán sai tọa độ.

## 2. Chương 2 chi tiết (phần quan trọng nhất cho hội đồng)

**2.1 Hàng đợi ưu tiên (ADT)** — 3 thao tác Dijkstra cần; bảng so sánh mảng chưa sắp xếp / BH / FH.

**2.2 Binary Heap** (11c)
- Định nghĩa (cây nhị phân gần đầy đủ + tính chất heap), biểu diễn mảng (công thức cha/con) — hình cây & mảng song song.
- insert / sift-up; extract-min / sift-down; decrease-key + mảng `pos` — **mỗi thao tác 1 hình nhiều bước** (TikZ, 3–4 khung).
- **Mệnh đề:** chiều cao = ⌊log₂ n⌋ (chứng minh ngắn: tầng k có ≤ 2^k nút).
- **Hệ quả:** mỗi thao tác O(log n); Dijkstra + BH = O((n + m) log n) (chứng minh: ≤ n insert, ≤ n extract, ≤ m decrease).
- Ưu/nhược.

**2.3 Fibonacci Heap** (11d)
- Cấu trúc: rừng cây min-heap, danh sách gốc vòng đôi, con trỏ min, trường `degree`, `mark` — hình nút với 4 con trỏ.
- insert (lười), extract-min + consolidate (hình từng bước: gộp các cây cùng bậc — dùng ví dụ trong slide `Lecture 9-FiboHeaps` hoặc CLRS hình 19.4), decrease-key: 3 trường hợp (không vi phạm / cut / cut + cascading cut) — hình từng bước.
- **Phân tích khấu hao bằng phương pháp thế năng** (giải thích trực quan trước: "tiền tiết kiệm" — mỗi gốc giữ 1 đồng, mỗi nút đánh dấu giữ 2 đồng): Φ(H) = t(H) + 2·m(H).
  - insert: chi phí khấu hao O(1).
  - extract-min: O(D(n)) — chứng minh.
  - decrease-key: O(1) — chứng minh (c cascading cut: chi phí thực O(c), ΔΦ ≤ 4 − c).
- **Bổ đề bậc:** nút bậc k có kích thước ≥ F_{k+2} ≥ φ^k ⇒ D(n) ≤ ⌊log_φ n⌋ ≈ 1,44 log₂ n — chứng minh đầy đủ (bổ đề về bậc của con thứ i ≥ i − 2, nhờ quy tắc mark).
- **Hệ quả:** Dijkstra + FH = O(m + n log n).
- **2.4 So sánh lý thuyết:** bảng; phân tích khi nào FH tốt hơn (m = ω(n) và số decrease-key lớn); **kết quả Noshita**: đồ thị ngẫu nhiên chỉ có kỳ vọng O(n log(m/n)) decrease-key ⇒ dự báo FH khó thắng trên đồ thị ngẫu nhiên; thiết kế đồ thị đối kháng (công thức + lý giải 3 ý ở bước 06 + bảng mô phỏng).
- **2.5 Độ phức tạp thực tế:** hằng số ẩn, overhead, cache (dòng cache 64 byte, cấu trúc con trỏ gây "cache miss"); định nghĩa `ops`, `C_ops`, `C_time`.
- **2.6 Cải tiến FHP:** struct 48 → 32 byte (hình bố trí byte), bỏ `malloc` từng nút, tính liên tục bộ nhớ; bảng bộ nhớ/đỉnh của 3 cấu trúc.

## 3. Chương 4 chi tiết (11f) — chỉ dùng số liệu từ `results/` và `results/NHAN_XET.md`

1. Môi trường (từ `results/environment.json`), phiên bản mã (commit), cờ biên dịch.
2. Dữ liệu: nhắc lại ngắn (tham chiếu mục Dữ liệu đầu vào ở Ch.1), bảng các cấu hình thực nghiệm E2–E6.
3. Phương pháp đo: 100 lần, sinh lại đồ thị, so sánh cặp, xoay vòng thứ tự, CI95, kiểm tra checksum, các hạn chế (bộ đếm luôn bật, `malloc` overhead, nhiễu hệ điều hành).
4. **Kết quả trên đồ thị nhỏ** (tính đúng đắn): ảnh Tab 1 + bảng so với chạy tay.
5. E2 (thưa, n tăng): bảng + đồ thị thời gian; `C_ops`, hồi quy a, b.
6. E3 (quét mật độ): thời gian theo d (trục log), số decrease-key theo d so với `n·ln(m/n)`.
7. E4/E5 (đối kháng): ops và thời gian.
8. E6 (dữ liệu thực): bảng 9 bộ; đồ thị thời gian theo n cho 8 bộ đường bộ (trục log) — xem hằng số C trên dữ liệu thật có ổn định không.
9. Bộ nhớ: bảng byte/đỉnh, bộ nhớ đỉnh.
10. FH vs FHP.
11. **Lý giải nguyên nhân** cho từng quan sát (hằng số, cache, số decrease-key thực tế…).
12. **Khuyến nghị sử dụng thực tế** (bảng: tình huống → nên dùng gì → vì sao).

Mỗi biểu đồ: pgfplots đọc `plot/*.dat` (`\addplot table[x=d,y=bh]{plot/E3_N50k_time.dat};`), màu 3 heap thống nhất như GUI, có chú thích đơn vị trục.

## 4. Tài liệu tham khảo tối thiểu (định dạng như mẫu — `thebibliography`)
1. Cormen, Leiserson, Rivest, Stein — *Introduction to Algorithms*, 3rd ed., MIT Press, 2009 (Ch. 6, 19, 24).
2. Fredman, Tarjan — "Fibonacci heaps and their uses in improved network optimization algorithms", *J. ACM* 34(3), 1987.
3. Dijkstra — "A note on two problems in connexion with graphs", *Numerische Mathematik* 1, 1959.
4. Noshita — "A theorem on the expected complexity of Dijkstra's shortest path algorithm", *J. Algorithms* 6(3), 1985.
5. Cherkassky, Goldberg, Radzik — "Shortest paths algorithms: theory and experimental evaluation", *Math. Programming* 73, 1996.
6. Chen, Chowdhury, Ramachandran, Lan Roche, Tong — "Priority Queues and Dijkstra's Algorithm", UTCS Tech. Report TR-07-54, 2007.
7. Rossi, Ahmed — "The Network Data Repository with Interactive Graph Analytics and Visualization", AAAI 2015 (nguồn dữ liệu đường phố).
8. Demetrescu, Goldberg, Johnson (eds.) — *The Shortest Path Problem: Ninth DIMACS Implementation Challenge*, DIMACS Series in Discrete Mathematics and Theoretical Computer Science, vol. 74, AMS, 2009 (nguồn dữ liệu đường bộ; ghi kèm đường dẫn Internet Archive trong `resources/*.info.json`).
9. OpenFlights.org — Airport, airline and route data.
9b. U.S. Census Bureau — TIGER/Line (dữ liệu gốc của các bộ đường bộ DIMACS 9).
10. Bài giảng môn học (Lecture 9 FiboHeaps, Lecture 11, Lecture 12) — giảng viên phụ trách.

> **AI không được bịa tài liệu.** Chỉ dùng danh sách trên; nếu cần thêm, ghi "[CẦN KIỂM TRA]" để người dùng xác minh.

## 5. Quy tắc trình bày (gần gũi cho bạn yếu thuật toán)
- Mỗi khái niệm mới: **trực giác trước → định nghĩa → ví dụ nhỏ có hình → hình thức hóa/chứng minh**.
- Mỗi chứng minh có 1 câu "Ý tưởng chứng minh" in nghiêng trước khi vào chi tiết.
- Ví dụ xuyên suốt: đồ thị giáo trình 6 đỉnh (Ch.1 chạy tay, Ch.2 chạy với BH và FH — hình sinh bởi `trace_to_tikz.py`).
- Có hộp "Ghi nhớ" (`\fbox`/`tcolorbox` nếu có sẵn) cuối mỗi mục lớn tóm tắt 2–3 ý.
- Thuật ngữ: lần đầu xuất hiện ghi cả tiếng Việt và tiếng Anh: "giảm khóa (decrease-key)".
- Số liệu thập phân: dùng dấu phẩy theo chuẩn tiếng Việt trong văn bản (ví dụ 1,44); **thống nhất toàn báo cáo**.

## 6. Kết quả cần đạt
- [ ] `latexmk -xelatex main.tex` biên dịch không lỗi; không còn `??` (tham chiếu hỏng).
- [ ] Phần chính (Mở đầu → Kết luận) 33–38 trang.
- [ ] Mọi số liệu trong Ch.4 truy được về `results/`.
- [ ] Nén thư mục `report/` tải lên Overleaf (Compiler = XeLaTeX) biên dịch được — font TeX Gyre Termes & DejaVu Sans Mono có sẵn trên Overleaf.
- [ ] Người dùng đọc duyệt từng chương.
