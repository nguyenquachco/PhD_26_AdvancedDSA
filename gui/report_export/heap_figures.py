"""
heap_figures.py — Sinh hình TikZ minh họa các thao tác của Binary Heap (chèn, lấy min, giảm khóa)
từng bước, dùng làm ví dụ giảng giải trong Chương 2 của báo cáo.

Mỗi hình là một "khung" gồm cây nhị phân và dòng mảng bên dưới; nút đang được xử lý tô vàng.
Các hình này MINH HỌA cách thuật toán hoạt động trên một ví dụ nhỏ cố định (mô phỏng lại đúng quy tắc
sift-up / sift-down của core/data_structures/binary_heap.c); số liệu đo hiệu năng không lấy từ đây.

Chạy (từ thư mục gốc dự án): python gui/report_export/heap_figures.py
Ghi: report/figures/bh_ins_<k>.tex, bh_ext_<k>.tex, bh_dec_<k>.tex   (k = a, b, c, ...)
Chỉ dùng thư viện chuẩn.
"""

import math
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]      # thư mục gốc dự án (file này ở gui/report_export/)
OUT = ROOT / "report" / "figures"
UNIT = 0.78   # chiều rộng một "ô lá" (cm)


def frame_tex(keys, hl=(), size=None):
    """TikZ của một khung: cây + mảng. keys: danh sách khóa theo thứ tự mảng; hl: các chỉ số tô vàng."""
    n = len(keys)
    levels = int(math.floor(math.log2(n))) + 1 if n else 1
    width = 2 ** (levels - 1) * UNIT
    lines = ["\\begin{tikzpicture}[x=1cm,y=1cm]"]
    pos = []
    for i in range(n):
        lv = int(math.floor(math.log2(i + 1)))
        j = i - (2 ** lv - 1)
        pos.append(((j + 0.5) * width / (2 ** lv), -lv * 1.0))
    for i in range(1, n):
        p = (i - 1) // 2
        lines.append(f"  \\draw[hcanh] ({pos[p][0]:.2f},{pos[p][1]:.2f}) -- ({pos[i][0]:.2f},{pos[i][1]:.2f});")
    for i, k in enumerate(keys):
        style = "hnutsel" if i in hl else "hnut"
        lines.append(f"  \\node[{style}] at ({pos[i][0]:.2f},{pos[i][1]:.2f}) {{{k}}};")
    y_arr = -levels * 1.0 - 0.05
    for i, k in enumerate(keys):
        style = "harrsel" if i in hl else "harr"
        lines.append(f"  \\node[{style},minimum width=6.4mm] at ({i * 0.66 + 0.3:.2f},{y_arr:.2f}) {{{k}}};")
        lines.append(f"  \\node[font=\\tiny,gray] at ({i * 0.66 + 0.3:.2f},{y_arr - 0.42:.2f}) {{{i}}};")
    lines.append("\\end{tikzpicture}")
    return "\n".join(lines) + "\n"


def sift_up_frames(keys, i):
    """Các khung của sift-up bắt đầu từ vị trí i; trả về danh sách (keys, chỉ số nút đang xử lý)."""
    keys = list(keys)
    frames = [(list(keys), i)]
    while i > 0:
        p = (i - 1) // 2
        if keys[i] < keys[p]:
            keys[i], keys[p] = keys[p], keys[i]
            i = p
            frames.append((list(keys), i))
        else:
            break
    return frames


def sift_down_frames(keys, i):
    """Các khung của sift-down bắt đầu từ vị trí i."""
    keys = list(keys)
    n = len(keys)
    frames = [(list(keys), i)]
    while True:
        l, r = 2 * i + 1, 2 * i + 2
        if l >= n:
            break
        c = l if r >= n or keys[l] <= keys[r] else r      # con nhỏ hơn
        if keys[c] < keys[i]:
            keys[i], keys[c] = keys[c], keys[i]
            i = c
            frames.append((list(keys), i))
        else:
            break
    return frames


def write_frames(prefix, frames):
    names = []
    for k, (keys, hl) in enumerate(frames):
        name = f"{prefix}_{chr(ord('a') + k)}"
        (OUT / f"{name}.tex").write_text(frame_tex(keys, hl=(hl,)), encoding="utf-8", newline="\n")
        names.append(name)
    return names


def main():
    for s in (sys.stdout, sys.stderr):
        try:
            s.reconfigure(encoding="utf-8", errors="replace")
        except AttributeError:
            pass
    OUT.mkdir(parents=True, exist_ok=True)
    base = [3, 5, 4, 8, 6, 7, 9]                       # heap xuất phát (hợp lệ: cha <= con)

    (OUT / "bh_base.tex").write_text(frame_tex(base, hl=()), encoding="utf-8", newline="\n")   # heap xuất phát, không tô màu

    # Chèn khóa 1: đặt ở cuối rồi sift-up
    arr = base + [1]
    ins = write_frames("bh_ins", sift_up_frames(arr, len(arr) - 1))
    after_ins = sift_up_frames(arr, len(arr) - 1)[-1][0]

    # Lấy min: đưa phần tử cuối lên gốc rồi sift-down
    last = after_ins[-1]
    arr2 = [last] + after_ins[1:-1]
    ext = write_frames("bh_ext", sift_down_frames(arr2, 0))
    after_ext = sift_down_frames(arr2, 0)[-1][0]

    # Giảm khóa: nút ở chỉ số 6 (khóa 9) giảm xuống 2, rồi sift-up
    arr3 = list(after_ext)
    arr3[6] = 2
    dec = write_frames("bh_dec", sift_up_frames(arr3, 6))
    print("heap xuat phat      :", base)
    print("sau chen 1          :", after_ins, f"({len(ins)} khung)")
    print("sau lay min (b/ra 1):", after_ext, f"({len(ext)} khung)")
    print("sau giam khoa 9 -> 2:", sift_up_frames(arr3, 6)[-1][0], f"({len(dec)} khung)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
