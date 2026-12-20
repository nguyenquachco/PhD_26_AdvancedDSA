# Báo cáo bài tập lớn — So sánh Binary Heap và Fibonacci Heap trong thuật toán Dijkstra

Biên dịch bằng **XeLaTeX**, tệp chính `main.tex`, chạy 2 lần (hoặc `latexmk main.tex`; `latexmkrc` đã đặt XeLaTeX).

- **Overleaf:** nén toàn bộ thư mục `report/`, tải lên, Menu -> Compiler -> **XeLaTeX**.
- **Máy cá nhân:** TeX Live hoặc MiKTeX có gói `fontspec`, `tikz`, `pgfplots`, `amsthm`, `algorithm`, `algpseudocode`, `tcolorbox`, `booktabs`, `fvextra`; font TeX Gyre Termes và DejaVu Sans Mono (có sẵn trong TeX Live và Overleaf).

| Thư mục | Nội dung |
|---|---|
| `chapters/` | các chương, phụ lục |
| `figures/` | hình TikZ sinh tự động từ `gui/report_export/trace_to_tikz.py` (kèm `styles.tex`) |
| `plot/`, `tables/` | số liệu `.dat` cho pgfplots và bảng `.tex` do `gui/report_export/results_tables.py` (và `dataset_tables.py`, `small_tables.py`) sinh từ `results/` — **không sửa tay** |
| `images/` | logo và ảnh chụp giao diện (`python gui/app.py --screenshots report/images`) |
| `code/` | bản chép mã nguồn C đưa vào Phụ lục (chép lại từ `core/` nếu mã lõi thay đổi) |

Trước khi nộp: điền mã học viên ở đầu `main.tex` (các ô `[cần điền]`) và kiểm tra tên đơn vị trên trang bìa.
