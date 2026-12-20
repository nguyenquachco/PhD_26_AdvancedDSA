# Nhận xét kết quả thực nghiệm (bước 10)

Nguồn số liệu: `results/summary.csv` (tổng hợp từ `results/raw/*.csv` bằng `tools/aggregate.py`), `results/regression.csv`, `results/environment.json`.
Phạm vi: **35 cấu hình × 3 heap × 100 lần chạy = 10 500 dòng**, chạy từ 13:10 đến 16:24 ngày 2026-12-06 (đợt 1: 2 h 11 min; đợt 2: 20 min; đợt 3: 41 min). Máy: Intel Core i7-12700H, 15,7 GB RAM, Windows 11, gcc 15.2.0 (`-O2 -std=c11 -static`), seed 2026. Ba heap chạy trên cùng đồ thị và cùng đỉnh nguồn; thứ tự chạy xoay vòng theo lần chạy.

Ghi chú về ký hiệu: *FH/BH* = thời gian của Fibonacci Heap (con trỏ) chia thời gian Binary Heap (lớn hơn 1 nghĩa là FH chậm hơn). Mọi giá trị là trung bình 100 lần; "±" là CI95.

## Trả lời 10 câu kiểm tra

**1. Kết quả của ba heap có khớp nhau không?** Có. 0 trên 3 500 lần chạy có checksum của mảng khoảng cách khác nhau giữa BH, FH, FHP.

**2. `n_insert = n_extract = reached`?** Có ở cả 10 500 dòng (không dòng ngoại lệ).

**3. Đồ thị đối kháng (E4/E5): `n_decrease = m − (n − 1)`?** Có ở **2 700/2 700** dòng. Các bộ đếm (ngoài thời gian) giống hệt nhau giữa 100 lần chạy của cùng một heap, vì đồ thị là tất định; 100 lần chỉ để lấy trung bình thời gian.

**4. Tỉ lệ `decrease-key/m` có giảm theo mật độ và khớp `n·ln(m/n)/m` không?** Có giảm mạnh và khớp tốt với đồ thị ngẫu nhiên `geo`; không khớp với đường bộ thật.

| Cấu hình | `n_decrease / m` đo được | `n ln(m/n) / m` | đo / dự báo |
|---|---|---|---|
| geo N=50k, d=4 | 26,02 % | 34,66 % | 0,75 |
| geo N=50k, d=16 | 23,58 % | 25,99 % | 0,91 |
| geo N=50k, d=64 | 9,72 % | 10,83 % | 0,90 |
| geo N=50k, d=256 | 3,48 % | 3,79 % | 0,92 |
| geo N=50k, d=1024 | 1,11 % | 1,22 % | 0,91 |
| geo N=50k, d=4000 | 0,284 % | 0,380 % | 0,75 |
| geo N=200k, d=1000 | 1,27 % | 1,24 % | 1,02 |
| đường bộ (8 bộ) | 5,9 % – 9,5 % | 15,0 % – 23,4 % | 0,38 – 0,40 |
| openflights | 8,15 % | 30,07 % | 0,27 |
| đối kháng n=14 000 | 99,986 % | 0,126 % | 794 |

Kết luận: công thức Noshita dự báo đúng bậc độ lớn (sai lệch ≤ 25 %, thường ≤ 10 %) cho đồ thị ngẫu nhiên, nhưng đường bộ thật có ít giảm khóa hơn dự báo ~2,5 lần (do cấu trúc gần phẳng, không ngẫu nhiên); đồ thị đối kháng thì ép tỉ lệ này lên gần 100 %.

**5. Bộ nhớ heap theo đỉnh (B/đỉnh)?**

| Cấu trúc | Đo được | Dự đoán ở kế hoạch |
|---|---|---|
| Binary Heap | **20,0** ở mọi cấu hình | 20 ✓ |
| FHP | **36,0** ở mọi cấu hình | 36 ✓ |
| FH (con trỏ) | **16,0 – 16,1** (đường bộ NY, CAL, USA), 23,1 (openflights), 28,0 (geo d=4), **63,9 – 64,0** (geo d=4000, đối kháng n=14 000) | 56 – 72 ✗ (chỉ đúng khi heap chứa gần hết đỉnh) |

FH chỉ tốn `16·n + 48·(số nút sống đồng thời)`; trên đồ thị thưa heap chỉ chứa "biên" của vùng đã duyệt nên FH tốn **ít hơn** BH (16 so với 20 B/đỉnh) và ít hơn một nửa FHP (36 B/đỉnh). Trên đồ thị dày/đối kháng gần như mọi đỉnh nằm trong heap cùng lúc nên FH lên tới 64 B/đỉnh, lớn gần gấp đôi FHP. (Số đo `heap_bytes_peak` của FH chưa gồm ~16 byte quản lý của `malloc` mỗi nút.)

**6. Độ lệch chuẩn thời gian < 10 % trung bình?** Phần lớn có; ngoại lệ có độ lệch chuẩn tương đối tới ~20 % (E5_band_k10 FH 20,4 %; E6_road_NY FH 18,8 %; E3_N50k_d16 18 – 18,4 %; E3_N200k_d4 BH 18,0 %). Đều là cấu hình chạy ngắn (< 100 ms), nơi nhiễu hệ điều hành chiếm tỉ lệ lớn, hoặc đồ thị sinh lại mỗi lần nên các lần chạy khác nhau thật sự. Nhờ 100 lần chạy, CI95 vẫn nhỏ: **tối đa ≈ 4 % giá trị trung bình**, nên không ảnh hưởng đến các kết luận (mọi khác biệt được nêu bên dưới lớn hơn 10 %, ngoại trừ ở nơi ghi rõ là "ngang nhau"). Trong lúc chạy, Task Manager và phần mềm diệt virus của máy vẫn hoạt động nền; đây là một hạn chế của phép đo.

**7. Hằng số C có ổn định theo N (nhóm E2, n từ 50 nghìn đến 2 triệu, tăng 40 lần)?**
- `C_ops` (số phép toán chia mô hình lý thuyết) **ổn định**: BH 0,859 → 0,909 (+5,8 %), FH và FHP 1,757 → 1,851 (+5,3 %). Dưới ngưỡng 15 % nên **xác nhận độ phức tạp** `O((n+m)log n)` và `O(m + n log n)` về số phép toán; giá trị C là hằng số ẩn: ~0,9 (BH) và ~1,8 (FH) phép toán trên một đơn vị mô hình.
- `C_time` (ns mỗi đơn vị mô hình) **không ổn định**: BH 3,40 → 9,51 ns (×2,8), FH 21,2 → 42,6 ns (×2,0). Nghĩa là thời gian tăng nhanh hơn số phép toán khi n lớn: mỗi phép toán ngày càng đắt do hiệu ứng bộ nhớ đệm (truy cập ngẫu nhiên trên mảng/nút lớn hơn cache).
- Hồi quy `T = a·f(n,m) + b`: E2: a = 9,72 (BH), 43,4 (FH), 38,0 (FHP) ns/đơn vị, R² ≥ 0,994. Đường bộ thật E6: a = 3,61 (BH), 15,8 (FH), 17,1 (FHP) ns/đơn vị, R² = 0,953/0,988/0,988. Hệ số chặn b **âm** (−45 đến −80 ms) ở mọi trường hợp: không phải chi phí chuẩn bị âm, mà là hệ quả của việc đường thẳng cố khớp một đường cong cong lên (thời gian tăng nhanh hơn tuyến tính). Vì vậy `b` không nên diễn giải như "overhead"; báo cáo dùng `C_time` theo n để mô tả hằng số.

**8. Heap nào nhanh nhất ở từng nhóm?**

| Nhóm | Kết quả (FH/BH, trung bình) | Nhanh nhất |
|---|---|---|
| geo thưa d=4, N=50k…2M | 2,38 → 1,64 (giảm khi N lớn) | **BH** (1,6 – 2,4 lần) |
| geo quét mật độ N=50k (d=4 → 4000) | 2,38; 2,02; 1,56; 1,28; 1,10; **1,03** | **BH**, khoảng cách thu hẹp tới gần ngang nhau |
| geo quét mật độ N=200k (d=4 → 1000) | 2,16; 1,97; 1,73; 1,42; **1,20** | **BH**; chưa có điểm giao trong phạm vi ≤ 10^8 cạnh |
| đối kháng đầy đủ n=1000 … 14 000 | 0,63; 0,62; 0,57; 0,56; **0,56** | **FH/FHP**: nhanh hơn BH 1,6 – 1,8 lần (FHP 1,6 – 1,95 lần), ít phép toán hơn 1,7 – 2,4 lần |
| đối kháng dải n=100 000, k=10 / 100 / 300 / 1000 | 2,21; **0,79**; 0,70; 0,69 | BH khi k=10; **FH/FHP** từ k=100: điểm giao nằm giữa k=10 và k=100 (bậc TB 20 – 200) |
| đường bộ thật (8 bộ, 264 nghìn – 23,9 triệu đỉnh) | 2,90; 2,82; 2,69; 2,59; 2,50; 2,42; 1,85; 2,20 | **BH** (1,9 – 2,9 lần) |
| openflights | 2,41 | **BH** |

Phát hiện đáng chú ý: trên đường bộ thật, FH thực hiện **ít phép toán hơn** BH (BH/FH = 1,19 – 1,22 lần) nhưng vẫn **chậm hơn 1,9 – 2,9 lần**; chi phí mỗi phép toán của FH cao hơn nhiều (nhảy con trỏ, trượt cache). Chênh lệch giữa hai heap trên đường bộ **giảm khi n lớn** (2,90 ở NY còn 1,85 – 2,20 ở CTR/USA), cùng xu hướng với E2 (2,35 → 1,64).

**9. FHP so với FH?**
- *Thời gian:* không có hơn kém một chiều. FHP nhanh hơn FH khi đồ thị lớn hoặc dày: E2 N ≥ 500k: −9,5 %, −10,6 %, −12,3 %; E3 N=200k: −2,8 % đến −11,7 %; đối kháng n ≥ 4000: −4,7 % đến −7,6 %; dải k=10: −21,8 %. Nhưng FHP **chậm hơn** FH 2,2 – 7,7 % trên 8 bộ đường bộ (NY +2,2 %, CAL +2,9 %, E +7,2 %, CTR +7,7 %, USA +7,6 %). Trên đồ thị nhỏ (N ≤ 100 nghìn) hai bản ngang nhau (±2 %).
- *Bộ nhớ:* đúng như thiết kế, nút nhỏ hơn 1/3 (32 so với 48 byte), nhưng **tổng bộ nhớ heap** của FHP lớn hơn FH trên đồ thị thưa (đường bộ: 36 so với 16 B/đỉnh, FHP gấp 2,25 lần) và nhỏ hơn FH trên đồ thị dày/đối kháng (36 so với 64 B/đỉnh, FHP bằng 56 %).

**10. Đánh giá các giả thuyết (mục 7 của `ke_hoach/00`):**

| Giả thuyết | Kết luận | Bằng chứng |
|---|---|---|
| **H1** (thưa: BH nhanh hơn FH; FHP nằm giữa; bộ nhớ BH ≈ 20, FHP 36, FH 56 – 72 B/đỉnh) | **Xác nhận một phần** | BH nhanh hơn 1,6 – 2,9 lần ✓. BH = 20, FHP = 36 ✓. FHP **không** nằm giữa (≈ FH, thậm chí chậm hơn 2 – 8 % trên đường bộ) ✗. FH chỉ 16 – 28 B/đỉnh (không phải 56 – 72) ✗. |
| **H2** (dày ngẫu nhiên: `decrease-key ≪ m`, chi phí bị duyệt cạnh chi phối, hai heap thu hẹp khoảng cách, FH khó thắng) | **Xác nhận** | decrease-key chỉ 0,28 % `m` ở d=4000 (khớp công thức 0,38 % trong ±25 %); FH/BH giảm từ 2,38 xuống 1,03 (N=50k) và 1,20 (N=200k); FH không thắng ở bất kỳ mật độ ngẫu nhiên nào trong phạm vi khảo sát. |
| **H3** (đối kháng: `decrease-key = m − (n − 1)`; BH hằng số nhỏ; FH ít phép toán cấu trúc hơn; thời gian chưa chắc FH thắng) | **Xác nhận, và FH thắng thật về thời gian** | Đúng 2 700/2 700 dòng. FH nhanh hơn 1,6 – 1,8 lần, FHP 1,6 – 1,95 lần; ops BH/FH tăng từ 1,68 lên 2,43 theo n. Ưu thế lý thuyết chuyển thành ưu thế thực tế khi thật sự có rất nhiều giảm khóa và đồ thị đủ lớn. |
| **H4** (FHP nhanh hơn FH và tiết kiệm 1/3 bộ nhớ nút) | **Xác nhận một phần** | Nút nhỏ hơn 1/3 ✓. Nhanh hơn FH khoảng 3 – 22 % trên đồ thị lớn/dày ✓, nhưng chậm hơn 2 – 8 % trên đường bộ ✗ và dùng nhiều bộ nhớ heap hơn FH trên đồ thị thưa ✗ (vì luôn giữ chỗ cho n nút). |
| **H5** (`ops/mô hình` hội tụ về hằng số khi n tăng) | **Xác nhận cho số phép toán, bác bỏ cho thời gian** | `C_ops` biến thiên chỉ ~5 – 6 % khi n tăng 40 lần (BH ≈ 0,9; FH/FHP ≈ 1,8). `C_time` tăng ×2 – 2,8 lần (hiệu ứng cache), hồi quy cho `b` âm. |

## Điểm cần lưu ý khi viết báo cáo
- `results/environment.json` có `git_commit = ebaf105` (commit cũ vì mã mới **chưa được commit**). Khi commit mã nguồn, cần ghi lại mã commit đúng vào báo cáo hoặc chạy lại ghi `environment.json`.
- Mọi so sánh thời gian là trên **một máy, một trình biên dịch, một lần chạy toàn bộ** (nhiều lần chạy trong từng cấu hình, nhưng chỉ một đợt); kết luận về tỉ lệ nên được hiểu là "trên máy này".
- Đồ thị thực chỉ có 100 nguồn ngẫu nhiên mỗi bộ; đồ thị đối kháng/dải tất định (chỉ thời gian là ngẫu nhiên).
- Thời gian gồm cả khởi tạo/giải phóng heap và mảng kết quả (như nhau cho ba heap).
- Không có số liệu nào bị loại bỏ hay hiệu chỉnh.
