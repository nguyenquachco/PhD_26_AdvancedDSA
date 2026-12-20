# Bước 08 — Công cụ Python (`tools/`, chỉ thư viện chuẩn)

**Mục tiêu:** tự động hóa chạy thực nghiệm, tổng hợp số liệu, sinh hình TikZ cho báo cáo.
Mỗi script có docstring tiếng Việt ở đầu: mục đích, cách chạy, đầu vào, đầu ra. Chạy bằng `python tools\<ten>.py` từ thư mục gốc dự án.

## 1. `tools/experiments.json` — danh sách cấu hình thực nghiệm (khai báo, không viết cứng trong code)

```json
[
 {"tag":"E2_thua_N50k",   "type":"geo","n":50000,  "m":100000,   "runs":100,"regen":1},
 {"tag":"E2_thua_N100k",  "type":"geo","n":100000, "m":200000,   "runs":100,"regen":1},
 {"tag":"E2_thua_N200k",  "type":"geo","n":200000, "m":400000,   "runs":100,"regen":1},
 {"tag":"E2_thua_N500k",  "type":"geo","n":500000, "m":1000000,  "runs":100,"regen":1},
 {"tag":"E2_thua_N1M",    "type":"geo","n":1000000,"m":2000000,  "runs":100,"regen":1},
 {"tag":"E2_thua_N2M",    "type":"geo","n":2000000,"m":4000000,  "runs":100,"regen":1},

 {"tag":"E3_N50k_d4",     "type":"geo","n":50000,"m":100000,     "runs":100,"regen":1},
 {"tag":"E3_N50k_d16",    "type":"geo","n":50000,"m":400000,     "runs":100,"regen":1},
 {"tag":"E3_N50k_d64",    "type":"geo","n":50000,"m":1600000,    "runs":100,"regen":1},
 {"tag":"E3_N50k_d256",   "type":"geo","n":50000,"m":6400000,    "runs":100,"regen":1},
 {"tag":"E3_N50k_d1024",  "type":"geo","n":50000,"m":25600000,   "runs":100,"regen":1},
 {"tag":"E3_N50k_d4000",  "type":"geo","n":50000,"m":100000000,  "runs":100,"regen":1},
 {"tag":"E3_N200k_d4",    "type":"geo","n":200000,"m":400000,    "runs":100,"regen":1},
 {"tag":"E3_N200k_d16",   "type":"geo","n":200000,"m":1600000,   "runs":100,"regen":1},
 {"tag":"E3_N200k_d64",   "type":"geo","n":200000,"m":6400000,   "runs":100,"regen":1},
 {"tag":"E3_N200k_d256",  "type":"geo","n":200000,"m":25600000,  "runs":100,"regen":1},
 {"tag":"E3_N200k_d1000", "type":"geo","n":200000,"m":100000000, "runs":100,"regen":1},

 {"tag":"E4_adv_n1000",   "type":"adv","n":1000,  "runs":100},
 {"tag":"E4_adv_n2000",   "type":"adv","n":2000,  "runs":100},
 {"tag":"E4_adv_n4000",   "type":"adv","n":4000,  "runs":100},
 {"tag":"E4_adv_n8000",   "type":"adv","n":8000,  "runs":100},
 {"tag":"E4_adv_n14000",  "type":"adv","n":14000, "runs":100},

 {"tag":"E5_band_k10",    "type":"band","n":100000,"k":10,   "runs":100},
 {"tag":"E5_band_k100",   "type":"band","n":100000,"k":100,  "runs":100},
 {"tag":"E5_band_k300",   "type":"band","n":100000,"k":300,  "runs":100},
 {"tag":"E5_band_k1000",  "type":"band","n":100000,"k":1000, "runs":100},

 {"tag":"E6_openflights", "type":"file","input":"resources/openflights_3188.txt","runs":100},
 {"tag":"E6_road_NY",     "type":"file","input":"resources/road-NY_264346.txt","runs":100},
 {"tag":"E6_road_COL",    "type":"file","input":"resources/road-COL_435666.txt","runs":100},
 {"tag":"E6_road_CAL",    "type":"file","input":"resources/road-CAL_1890815.txt","runs":100},
 {"tag":"E6_road_LKS",    "type":"file","input":"resources/road-LKS_2758119.txt","runs":100},
 {"tag":"E6_road_E",      "type":"file","input":"resources/road-E_3598623.txt","runs":100},
 {"tag":"E6_road_W",      "type":"file","input":"resources/road-W_6262104.txt","runs":100},
 {"tag":"E6_road_CTR",    "type":"file","input":"resources/road-CTR_14081816.txt","runs":100},
 {"tag":"E6_road_USA",    "type":"file","input":"resources/road-USA_23947347.txt","runs":100}
]
```
(Danh sách và số liệu: `ke_hoach/du_lieu_thuc.md`. Nếu file thiếu, `run_experiments.py` in hướng dẫn chạy `python tools\prepare_real_data.py --all`.)
Nhóm E6 (dữ liệu đường bộ thực, n từ 264 nghìn tới 23,9 triệu, cùng bậc TB ≈ 2,4–2,8) còn cho phép **ước lượng hằng số C trên dữ liệu thực** như E2 — đưa vào `aggregate.py` (hồi quy trên 8 bộ road-*).
Mọi cấu hình đều chạy 3 heap `bh,fh,fhp`, `seed` = 2026 (cố định, ghi trong báo cáo).
Ghi chú: E4 / E5 là đồ thị tất định → 100 lần chạy chỉ để lấy trung bình **thời gian** (các bộ đếm giống hệt nhau mỗi lần). Điều này phải nói rõ trong báo cáo.

## 2. `tools/run_experiments.py`

- Tham số: `--only E3` (lọc theo tiền tố tag), `--quick` (ghi đè runs = 3, ghi vào `results/raw_quick/` — để thử nhanh/demo trên máy thầy), `--list` (in danh sách + trạng thái).
- **Chạy tiếp được:** trước mỗi cấu hình, đếm số lần chạy đã có trong `results/raw/<tag>.csv`; nếu đủ `runs` → bỏ qua; nếu thiếu → xóa file đó và chạy lại từ đầu (đơn giản, tránh lẫn seed).
- Gọi `bin/dsp bench ...` bằng `subprocess.Popen`, in lại từng dòng `LOG`/`PROGRESS` ra màn hình kèm giờ; ghi toàn bộ log vào `results/logs/<tag>.log`.
- Ghi `results/environment.json` 1 lần: CPU (`platform.processor()`, `wmic cpu get name` nếu có), RAM, hệ điều hành, phiên bản gcc (`gcc --version` nếu có), ngày giờ — đưa vào báo cáo mục "Môi trường thực nghiệm".

## 3. `tools/aggregate.py`

Đọc mọi `results/raw/*.csv` → với mỗi (tag, heap) tính:

| Đại lượng | Cách tính |
|---|---|
| `time_mean`, `time_std`, `time_median`, `time_ci95` | `statistics`; CI95 = 1,96·std/√runs |
| trung bình mỗi bộ đếm | `n_insert`, `n_extract`, `n_decrease`, `n_compare`, `n_move`, `n_link`, `n_cut`, `n_cascade`, `n_root_scan` |
| `ops` | tổng phép toán cơ bản = `n_compare + n_move + n_link + n_cut + n_cascade` (định nghĩa này phải ghi nguyên văn trong báo cáo) |
| `heap_mb`, `graph_mb`, `proc_peak_mb` | trung bình |
| `speedup_vs_bh` | trung bình của tỉ số **theo từng lần chạy** `time_bh / time_heap` (so sánh cặp) + CI95 |
| `C_ops` | BH: `ops / ((n + m)·log₂n)`; FH, FHP: `ops / (m + n·log₂n)` |
| `C_time_ns` | như trên nhưng tử số = `time_ms·10⁶` (ns trên một "đơn vị lý thuyết") |
| `dec_ratio` | `n_decrease / m` (tỉ lệ cạnh gây decrease-key) và so sánh với `n·ln(m/n)/m` (lý thuyết đồ thị ngẫu nhiên) |

Hồi quy tuyến tính (`statistics.linear_regression`) trên nhóm E2 (thưa, n tăng): `time = a·f(n,m) + b` → `a` là hằng số nhân, `b` là chi phí chuẩn bị (overhead) — trả lời đúng yêu cầu "hằng số nhân vào, hằng số thời gian chuẩn bị" của đề.

**Đầu ra:**
- `results/summary.csv` (GUI Tab 3 đọc file này).
- `report/plot/*.dat` — file cột cách bằng khoảng trắng cho pgfplots, ví dụ `E3_N50k_time.dat`:
  ```
  d  m  bh  bh_ci  fh  fh_ci  fhp  fhp_ci
  4  100000  12.3  0.2  ...
  ```
  Các file: `E2_time.dat`, `E2_C.dat`, `E3_N50k_time.dat`, `E3_N50k_ops.dat`, `E3_N50k_dec.dat`, `E3_N200k_time.dat`, `E4_time.dat`, `E4_ops.dat`, `E5_time.dat`, `E6_time.dat`, `mem.dat`.
- `report/tables/*.tex` — bảng `booktabs` (chỉ phần `\begin{tabular}…\end{tabular}`, caption để ở chương), số định dạng kiểu Việt Nam hay quốc tế phải **thống nhất** (khuyên: dấu chấm thập phân, dấu cách nhóm nghìn bằng `\,`).

## 4. `tools/trace_to_tikz.py`

- Đầu vào: file `.txt` đồ thị định dạng chuẩn (lấy tên và tọa độ từ n dòng đỉnh) + file trace JSON (lưu từ `dsp trace ... > trace.jsonl`).
- Với mỗi snapshot k (hoặc danh sách bước chọn lọc `--steps 1,3,5`): sinh `report/figures/<prefix>_step<k>.tex` chứa 1 `tikzpicture` gồm:
  - **Trái:** đồ thị — đỉnh tô màu theo `state` (trắng = chưa gặp, vàng = trong heap, xanh lá = đã chốt), nhãn `v` và `d=...`; cạnh thuộc cây đường đi ngắn nhất (`prev`) tô đậm; cạnh vừa xét tô cam.
  - **Phải:** heap — BH vẽ dạng cây nhị phân (cú pháp `child{}` của TikZ) + dòng mảng bên dưới; FH vẽ danh sách gốc nằm ngang, mỗi gốc là 1 cây, nút bị đánh dấu tô xám, mũi tên `min`.
- Dùng chung các style định nghĩa trong `report/figures/styles.tex` (`\tikzset{dinh/.style=..., dinhchot/.style=..., ...}`).
- TẠI SAO sinh tự động: hình trong báo cáo **khớp chính xác** với chương trình, không sai sót do vẽ tay.

## 5. `tools/find_demo_case.py`

Thử seed 1..5000: `dsp gen --type small --n 10 --m 25 --seed s --wmax 20 --out tmp.txt`, `dsp trace --heap fh`, đếm sự kiện; chọn đồ thị **nhỏ nhất** có ≥ 1 `cascade` và ≥ 2 `cut`. Lưu thành `data/small/cascade_demo.txt` (ghi seed vào dòng chú thích). Nếu không tìm được với n = 10 thì tăng n tới 12, m tới 40.

## 6. Kết quả cần đạt
- [ ] `python tools\run_experiments.py --quick` chạy hết mọi cấu hình (3 lần mỗi cấu hình), không lỗi.
- [ ] `python tools\aggregate.py` sinh `results/summary.csv`, các `.dat`, các `.tex` từ dữ liệu quick.
- [ ] `trace_to_tikz.py` sinh hình cho `giao_trinh.txt` (BH và FH); biên dịch thử 1 hình trong file LaTeX nhỏ.
- [ ] `data/small/cascade_demo.txt` tồn tại.

## 7. Lưu ý / bẫy
- Python 3.10+ mới có `statistics.linear_regression` (máy hiện có 3.14 — ổn; ghi yêu cầu Python ≥ 3.10).
- Đường dẫn: dùng `pathlib.Path(__file__).resolve().parent.parent` làm gốc dự án, không phụ thuộc thư mục hiện hành.
- Tên exe: `bin/dsp.exe` trên Windows, `bin/dsp` nơi khác (`sys.platform`).
