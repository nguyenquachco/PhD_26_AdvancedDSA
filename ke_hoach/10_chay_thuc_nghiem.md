# Bước 10 — Chạy thực nghiệm đầy đủ và kiểm tra số liệu

**Mục tiêu:** có `results/raw/*.csv` đủ 100 lần chạy cho mọi cấu hình trong `tools/experiments.json`, `results/summary.csv`, và bản ghi chú quan sát để viết chương thực nghiệm.

## 1. Chuẩn bị máy (NGƯỜI DÙNG làm)
- Cắm sạc, chế độ nguồn **"Best performance"**, tắt trình duyệt/ứng dụng nặng, tắt chế độ ngủ.
- Biên dịch lại bản cuối (`build.bat`), `selftest` PASS. **Không sửa mã C trong khi đang chạy thực nghiệm**; nếu phải sửa thì xóa `results/raw/` và chạy lại toàn bộ (để mọi số liệu đến từ cùng một phiên bản — ghi mã commit vào `results/environment.json`).

## 2. Thứ tự chạy (mỗi lệnh có thể chạy riêng, script tự bỏ qua phần đã xong)

```
python tools\run_experiments.py --only E6_openflights     (vài giây — kiểm tra quy trình)
python tools\run_experiments.py --only E2                 (~30–60 phút)
python tools\run_experiments.py --only E4                 (~30–60 phút)
python tools\run_experiments.py --only E5                 (~30–60 phút)
python tools\run_experiments.py --only E6                 (~1 giờ)
python tools\run_experiments.py --only E3                 (~2–4 giờ, nên chạy qua đêm)
python tools\aggregate.py
```
(Thời gian là ước lượng — ghi lại thời gian thật vào báo cáo.)

## 3. Kiểm tra tính hợp lý (AI làm sau khi có số liệu, ghi vào `results/NHAN_XET.md`)

Trả lời từng câu, kèm con số:
1. Checksum 3 heap có khớp ở **mọi** dòng không? (script aggregate phải đếm và báo số dòng lệch = 0.)
2. `n_extract` = `reached` ở mọi dòng? `n_insert` = `reached`?
3. E4/E5: `n_decrease` = m − (n − 1)? (Bảng tham chiếu ở bước 06.)
4. E3: `dec_ratio` = n_decrease/m giảm khi d tăng? So với `n·ln(m/n)` — sai khác bao nhiêu %?
5. Bộ nhớ heap/đỉnh: BH ≈ 20 B, FHP ≈ 36 B, FH ≈ 64 B (48 + 8 node_of + 8 scratch) — đúng không?
6. Độ lệch chuẩn thời gian có nhỏ (< 10 % trung bình)? Nếu lớn: có dấu hiệu nhiễu (máy bận, nhiệt) → ghi chú, cân nhắc chạy lại cấu hình đó.
7. `C_ops` theo N (E2) có ổn định (dao động < 15 %) khi N tăng không? → xác nhận/không xác nhận Big-O.
8. Trên từng nhóm: heap nào nhanh nhất? Bao nhiêu lần? Có điểm giao (crossover) theo d không?
9. FHP so với FH: nhanh hơn bao nhiêu %, ít bộ nhớ hơn bao nhiêu %? (giả thuyết H4)
10. Các giả thuyết H1–H5 (file 00, mục 7): **được xác nhận / bác bỏ / xác nhận một phần** — kèm lý do.

## 4. Kết quả cần đạt
- [ ] Mọi cấu hình đủ 100 lần (`run_experiments.py --list` hiện "xong" hết).
- [ ] `results/summary.csv`, `report/plot/*.dat`, `report/tables/*.tex` đã sinh.
- [ ] `results/NHAN_XET.md` trả lời đủ 10 câu bằng số liệu thật.
- [ ] Commit `results/` (CSV nhỏ, vài MB) để máy thầy có thể mở Tab 3 ngay.

## 5. Lưu ý
- **Không bịa, không làm tròn kiểu "đẹp" cho khớp giả thuyết, không loại bỏ lần chạy "xấu"** trừ khi có lý do kỹ thuật ghi rõ.
- Nếu một cấu hình không chạy nổi (thiếu RAM) → ghi rõ trong báo cáo và giảm quy mô có lý do, không lặng lẽ bỏ qua.
