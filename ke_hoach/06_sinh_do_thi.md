# Bước 06 — Bộ sinh đồ thị (`engine/graph_gen.h / .c`) và lệnh `dsp gen`

**Mục tiêu:** sinh 3 loại đồ thị lớn (`geo`, `adv`, `band`) + đồ thị nhỏ ngẫu nhiên; tất cả tất định theo `seed`.

## 1. `geo` — ngẫu nhiên mô phỏng mạng giao thông

`Graph *gen_geo(int32_t N, int64_t M, uint64_t seed, double long_frac /*=0.01*/)`

Các bước (chú thích đúng thứ tự này trong mã, có `LOG` tiến độ từng bước):

1. **Đặt đỉnh:** N điểm tọa độ thực ngẫu nhiên đều trong hình vuông [0, 1000)² (đơn vị "km" tưởng tượng).
2. **Lưới ô vuông:** chia mặt phẳng thành G×G ô, G = ⌈√(N/2)⌉ (trung bình ~2 điểm/ô). Mỗi ô giữ danh sách điểm (mảng `cell_start` + mảng điểm sắp theo ô, xây bằng counting sort — O(N)).
   TẠI SAO: tìm láng giềng gần chỉ cần xét 3×3 ô xung quanh thay vì cả N điểm → O(N) thay vì O(N²).
3. **Cạnh địa phương ("đường làng/đường phố"):** mỗi điểm nối tới **2 điểm gần nhất** trong 3×3 ô lân cận (nếu có). Trọng số = `max(1, llround(khoảng_cách_Euclid × 100))` (đơn vị 10 m).
4. **Bảo đảm liên thông:** dùng Union-Find; duyệt các ô theo thứ tự "rắn bò" (hàng chẵn trái→phải, hàng lẻ phải→trái); với 2 điểm liên tiếp trong thứ tự đó, nếu thuộc 2 thành phần khác nhau thì thêm cạnh nối. TẠI SAO thứ tự rắn bò: 2 điểm liên tiếp luôn ở ô kề nhau → cạnh nối ngắn, giống thực tế.
5. **Cạnh xa ("đường cao tốc/đường bay"):** thêm `long_frac × N` cạnh giữa 2 đỉnh ngẫu nhiên, trọng số Euclid.
6. **Bù cho đủ M:** thêm cạnh giữa 2 đỉnh ngẫu nhiên (u ≠ v) cho tới khi tổng số cạnh = M; trọng số Euclid.
7. Xây CSR (`graph_from_edges`), khử trùng (`graph_dedup`) — số cạnh cuối có thể nhỏ hơn M một chút, **in ra số thật**.

Nếu M < số cạnh sau bước 5 (≈ 1,3–1,6 N) → in `LOG Cảnh báo: M quá nhỏ, dùng M thực tế = ...`. GUI cũng hiện cảnh báo này.

**Mức mật độ (theo bậc trung bình d = 2M/N)** dùng thống nhất ở GUI, thực nghiệm và báo cáo:

| Mức | d | Ví dụ N = 50 000 |
|---|---|---|
| Thưa (như mạng đường bộ) | 4 | M = 100 000 |
| Trung bình thấp | 16 (≈ log₂N) | 400 000 |
| Trung bình | 64 | 1 600 000 |
| Dày | 256 | 6 400 000 |
| Rất dày | 1 024 | 25 600 000 |
| Cực dày (chạm trần 10^8) | 4 000 | 100 000 000 |

TẠI SAO mốc d ≈ log₂N: lý thuyết cho thấy FH chỉ có lợi về tiệm cận khi m vượt xa n·log n.

## 2. `adv` — đối kháng đầy đủ (đúng công thức đề bài)

`Graph *gen_adv(int32_t n)` — đồ thị đầy đủ, với 1 ≤ i < j ≤ n (đánh số từ 1):
- `j = i + 1` → `d = 1`
- `j > i + 1`, i lẻ → `d = 2·(n+1−i)·n² + (j−i)·n`
- `j > i + 1`, i chẵn → `d = 2·(n+1−i)·n² + (n+1−j)·n`

Tính bằng `int64_t` (n = 14 142 → ~5,7·10^12, an toàn). Đỉnh nguồn **luôn là đỉnh 1 của công thức** = chỉ số 0 trong file/C (đỉnh i của công thức ↔ chỉ số i−1, tên "i").
Xây CSR **trực tiếp** (mọi đỉnh có bậc n−1, biết trước `offset`) — không qua mảng `Edge` → tiết kiệm 1,6 GB khi m = 10^8.

**Giải thích cần đưa vào chú thích và báo cáo (vì sao đồ thị này "ép" decrease-key):**
1. Đường 1–2–…–n trọng số 1 làm `dist(j) = j − 1`; mọi cạnh khác nặng hơn nhiều → thứ tự extract là 1, 2, …, n.
2. Thành phần chính `2(n+1−i)n²` **giảm dần theo i** và chênh lệch giữa 2 giá trị i liên tiếp (2n²) lớn hơn mọi thành phần phụ (< n²) → khi đỉnh i được chốt, khoảng cách tạm qua i tới **mọi** j chưa chốt đều nhỏ hơn giá trị cũ ⇒ **mọi cạnh (trừ n−1 cạnh dùng để chèn lần đầu) đều gây 1 decrease-key: tổng đúng bằng m − (n − 1)**.
3. Thành phần phụ `(j−i)·n` (i lẻ) / `(n+1−j)·n` (i chẵn) **đảo ngược thứ tự** các khóa giữa 2 bước liên tiếp ⇒ trong Binary Heap, phần tử vừa giảm khóa thường phải đi lên nhiều tầng, và số tầng tăng theo log n.

**Số liệu đã kiểm chứng trước bằng mô phỏng Python** (chèn-khi-gặp, Binary Heap mảng) — dùng để đối chiếu với kết quả C:

| Đồ thị | n | m | thứ tự extract 1..n | số decrease-key | đổi chỗ TB / decrease-key | log₂ n |
|---|---|---|---|---|---|---|
| adv | 50 | 1 225 | đúng | 1 176 = m−(n−1) | 1,55 | 5,64 |
| adv | 200 | 19 900 | đúng | 19 701 | 2,51 | 7,64 |
| adv | 1 000 | 499 500 | đúng | 498 501 | 3,66 | 9,97 |
| band k=50 | 2 000 | 98 725 | đúng | 96 726 | 1,88 | 10,97 |
| band k=300 | 3 000 | 854 850 | đúng | 851 851 | 3,13 | 11,55 |

⇒ Nhận xét trung thực cho báo cáo: đồ thị đối kháng **chắc chắn** tối đa hóa *số lượng* decrease-key (= m − n + 1), còn *chi phí mỗi decrease-key* của BH tăng theo log n nhưng với hằng số nhỏ (~0,37·log₂ n). Vì vậy lợi thế của FH thể hiện rõ ở **số phép toán**; còn thời gian thực thì phải đo mới kết luận được.

## 3. `band` — đối kháng dải (mở rộng cho N lớn)

`Graph *gen_band(int32_t n, int32_t k)`: cùng công thức như `adv` nhưng chỉ có cạnh (i, j) khi `j ≤ i + k`. Số cạnh ≈ n·k − k²/2. Đỉnh nguồn = 1.
Lập luận ở mục 2 vẫn đúng (thành phần chính vẫn áp đảo) → mọi cạnh "dài" vẫn gây decrease-key. Cho phép N = 100 000 với m tới 10^8 (k = 1 000).

## 4. Đồ thị nhỏ ngẫu nhiên (cho Tab 1 của GUI)

`Graph *gen_small(int32_t n, int64_t m, uint64_t seed, int wmax)`: n ≤ 30, đặt điểm trên vòng tròn có nhiễu; cây khung ngẫu nhiên (bảo đảm liên thông) + cạnh ngẫu nhiên không trùng tới đủ m (m ≤ n(n−1)/2); trọng số 1..wmax.

## 5. Lệnh `dsp gen`

```
dsp gen --type geo|adv|band|small --n N [--m M] [--k K] [--seed S] [--wmax W] --out file.txt
```
Ghi ra **định dạng chuẩn** (`graph_save`, đỉnh từ 0, tên đỉnh = "1", "2", …, kèm tọa độ). **Chỉ dùng cho đồ thị nhỏ/vừa** (GUI, demo, báo cáo); thực nghiệm lớn sinh trực tiếp trong bộ nhớ ở lệnh `bench` (không ghi file).

## 6. Bổ sung `selftest` (mục 5)
- `gen_adv(50)`: với cả 3 heap, từ chỉ số 0 → `dist[k] = k` với mọi chỉ số k (tức đỉnh j của công thức có khoảng cách j−1), `n_decrease == m − (n−1)` (= 1 176), `n_insert == n`. Với BH: `n_move` của riêng decrease-key ≈ 1,55 × 1 176 (xem bảng mục 2 — chỉ in ra để đối chiếu, không assert).
- `gen_band(2000, 50)`: `dist[k] = k`, `n_decrease == 96 726`.
- `gen_geo(20000, 80000, seed)`: số thành phần liên thông == 1.
- Gọi cùng seed 2 lần → checksum danh sách cạnh giống nhau (tính tất định).

## 7. Kết quả cần đạt
- [ ] `dsp gen --type geo --n 50000 --m 100000 --seed 1 --out x.txt` và `dsp stats --input x.txt`: liên thông, d ≈ 4.
- [ ] Thời gian sinh `geo` N = 50 000, M = 10^8 được in ra (ghi lại; kỳ vọng < 30 s); bộ nhớ đỉnh < 5 GB.
- [ ] Selftest mục 5 PASS.
- [ ] `data/small/doi_khang_8.txt` được tạo bằng `dsp gen --type adv --n 8`.

## 8. Lưu ý / bẫy
- Mảng `Edge` cho M = 10^8 tốn 1,6 GB: cấp phát **một lần** đúng kích thước dự kiến (local + connect + long + fill), không `realloc` nhiều lần.
- Khoảng cách Euclid dùng `double`, `sqrt` → cần `-lm` trên Linux.
- `adv` với n lớn: dùng `(int64_t)n * n` — không nhân `int32` rồi mới ép kiểu (tràn số!).
