# Dữ liệu thực đã chuẩn hóa (ĐÃ CÓ SẴN — không cần làm lại)

Tạo bởi `tools/prepare_real_data.py` ngày 2026-12-06 (tổng thời gian ~20 phút, tải ~1,3 GB).
Tạo lại trên máy khác: `python tools\prepare_real_data.py --all`; in lại bảng: `python tools\prepare_real_data.py --summary`.

**Nguồn:** mạng đường bộ Mỹ (TIGER/Line) của *9th DIMACS Implementation Challenge – Shortest Paths*, lấy qua Internet Archive
(`https://web.archive.org/web/2019id_/http://www.dis.uniroma1.it/challenge9/data/USA-road-d/`), trọng số = độ dài đoạn đường, **đơn vị 0,1 m**;
openflights từ `resources/openflights.CSV`, trọng số **km**.

**Định dạng** (mọi file): dòng 1 `n m`; m dòng `u v d` (đỉnh từ 0, u < v); n dòng `i name lon lat`
(name = số hiệu gốc trong bộ DIMACS, hoặc mã sân bay với openflights). Đã kiểm tra: số dòng mỗi file = 1 + m + n.

**Phủ 4 khoảng kích thước:** < 1 triệu đỉnh (NY, COL), 1–3 triệu (CAL, LKS), 3–10 triệu (E, W), > 10 triệu (CTR, USA).

| File | Mô tả | n | m | Bậc TB (min–max) | Trọng số min / trung vị / max | Đơn vị | MB |
|---|---|---|---|---|---|---|---|
| `openflights_3188.txt` | Mạng đường bay (sân bay, tuyến bay) | 3,188 | 18,833 | 11.81 (1–248) | 3 / 1,156 / 16,082 | km | 0.3 |
| `road-NY_264346.txt` | Mạng đường bộ New York City (TIGER/Line) | 264,346 | 365,050 | 2.76 (1–8) | 1 / 951 / 36,946 | 0,1 m | 15.5 |
| `road-COL_435666.txt` | Mạng đường bộ Colorado (TIGER/Line) | 435,666 | 521,200 | 2.39 (1–8) | 1 / 1,442 / 137,384 | 0,1 m | 24.9 |
| `road-CAL_1890815.txt` | Mạng đường bộ California and Nevada (TIGER/Line) | 1,890,815 | 2,315,222 | 2.45 (1–7) | 1 / 1,278 / 215,354 | 0,1 m | 114.7 |
| `road-LKS_2758119.txt` | Mạng đường bộ Great Lakes (TIGER/Line) | 2,758,119 | 3,397,404 | 2.46 (1–8) | 1 / 1,398 / 138,911 | 0,1 m | 167.4 |
| `road-E_3598623.txt` | Mạng đường bộ Eastern USA (TIGER/Line) | 3,598,623 | 4,354,029 | 2.42 (1–9) | 1 / 1,234 / 200,760 | 0,1 m | 218.0 |
| `road-W_6262104.txt` | Mạng đường bộ Western USA (TIGER/Line) | 6,262,104 | 7,559,642 | 2.41 (1–9) | 1 / 1,637 / 368,855 | 0,1 m | 390.0 |
| `road-CTR_14081816.txt` | Mạng đường bộ Central USA (TIGER/Line) | 14,081,816 | 16,933,413 | 2.40 (1–8) | 1 / 1,447 / 214,013 | 0,1 m | 884.8 |
| `road-USA_23947347.txt` | Mạng đường bộ Full USA (TIGER/Line) | 23,947,347 | 28,854,312 | 2.41 (1–9) | 1 / 1,447 / 368,855 | 0,1 m | 1546.4 |

Số lỗi phát hiện và xử lý ở từng bước (B1–B5, xem `tools/prepare_real_data.py`):

| File | Cung gốc | Đỉnh gốc | B1 tọa độ hỏng | B2 khuyên | B3 cung trùng/2 chiều đã gộp | B3 cạnh 1 chiều | B3 trọng số 2 chiều khác nhau | B4 trọng số ≤ 0 | B4 ngắn hơn chim bay | B5 số thành phần | B5 đỉnh bị loại |
|---|---|---|---|---|---|---|---|---|---|---|---|
| `openflights_3188.txt` | 66,771 | 3,214 | 0 | 1 | 47,912 | 810 | 0 | 0 | 0 | 7 | 26 |
| `road-NY_264346.txt` | 733,846 | 264,346 | 0 | 0 | 368,796 | 0 | 0 | 0 | 0 | 1 | 0 |
| `road-COL_435666.txt` | 1,057,066 | 435,666 | 0 | 0 | 535,866 | 0 | 0 | 0 | 0 | 1 | 0 |
| `road-CAL_1890815.txt` | 4,657,742 | 1,890,815 | 0 | 0 | 2,342,520 | 0 | 0 | 0 | 0 | 1 | 0 |
| `road-LKS_2758119.txt` | 6,885,658 | 2,758,119 | 0 | 0 | 3,488,254 | 0 | 0 | 0 | 0 | 1 | 0 |
| `road-E_3598623.txt` | 8,778,114 | 3,598,623 | 0 | 0 | 4,424,085 | 0 | 0 | 0 | 0 | 1 | 0 |
| `road-W_6262104.txt` | 15,248,146 | 6,262,104 | 0 | 0 | 7,688,504 | 0 | 0 | 0 | 0 | 1 | 0 |
| `road-CTR_14081816.txt` | 34,292,496 | 14,081,816 | 0 | 0 | 17,359,083 | 0 | 0 | 0 | 0 | 1 | 0 |
| `road-USA_23947347.txt` | 58,333,344 | 23,947,347 | 0 | 0 | 29,479,032 | 0 | 0 | 0 | 0 | 1 | 0 |

**Nhận xét (dùng cho báo cáo):**
- Dữ liệu DIMACS 9 **rất sạch**: không có khuyên, tọa độ hỏng, trọng số ≤ 0, trọng số ngắn hơn đường chim bay, cạnh 1 chiều hay trọng số 2 chiều khác nhau; mỗi bộ đã liên thông. Việc làm sạch chỉ là **gộp 2 cung ngược chiều thành 1 cạnh vô hướng** và bỏ một ít cung song song (USA: 58 333 344 cung → 28 854 312 cạnh; 58 333 344 − 2 × 28 854 312 = 624 720 cung song song bị gộp).
- `road-USA` có **đúng** n = 23 947 347 và m = 28 854 312 như bộ `road_usa` của SuiteSparse/networkrepository ⇒ cùng một đồ thị, nay có trọng số thật.
- Các bộ đường bộ có bậc TB 2,39–2,76, bậc lớn nhất 7–9: đồ thị **rất thưa**, m ≈ 1,2 n. Trọng số trung vị 95–164 m (951–1 637 đơn vị 0,1 m), lớn nhất 36,9 km (bộ W). Trọng số nhỏ nhất là 1 (0,1 m): có trong dữ liệu gốc, các nút gần trùng nhau.
- openflights: 66 771 tuyến → 3 214 sân bay, 18 858 cạnh; 7 thành phần liên thông → giữ thành phần lớn nhất **3 188 đỉnh, 18 833 cạnh**; 1 khuyên; 810 cạnh chỉ có tuyến 1 chiều (vẫn coi là vô hướng); bậc tối đa 248 (sân bay trung tâm). Tuyến bay dài nhất 16 082 km (dòng dữ liệu nghi lỗi mã sân bay KSLI — nêu ở phần hạn chế).
- Các file `.mtx` cũ (roadNet-CA, great-britain-osm, road-usa) không còn dùng.
