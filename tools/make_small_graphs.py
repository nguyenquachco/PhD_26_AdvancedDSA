"""
make_small_graphs.py — Tạo các đồ thị nhỏ để demo trong data/small/ (định dạng chuẩn).

Các file tạo ra:
  giao_trinh.txt       Ví dụ trong giáo trình (Lecture 12, slide 5): 6 đỉnh, 9 cạnh.
                       Cạnh và bố cục được đọc TRỰC TIẾP từ hình trên slide (vị trí các đường
                       và nhãn trọng số), đã đối chiếu với các bước chạy trong slide 6-9
                       (thứ tự chốt 1,3,2,4,5,6; khoảng cách cuối d = [0,3,2,8,10,13]).
  nho_thua.txt         8 đỉnh,  10 cạnh (gần như cây + vài vòng)
  nho_trung_binh.txt   10 đỉnh, 20 cạnh
  nho_day.txt          12 đỉnh, 50 cạnh (tối đa 66)

Định dạng chuẩn: dòng 1 "n m"; m dòng "u v d" (đỉnh từ 0, u < v); n dòng "i name x y".
Tên đỉnh là "1".."n"; tọa độ có trục y hướng LÊN. Trọng số nguyên 1..20 cho dễ tính tay.

Cách chạy (từ thư mục gốc dự án): python tools/make_small_graphs.py
Chỉ dùng thư viện chuẩn. Kết quả tất định (seed cố định).
"""

import math
import random
from pathlib import Path

OUT = Path(__file__).resolve().parent.parent / "data" / "small"


def write_graph(path, edges, coords):
    """edges: danh sách (u, v, w) đỉnh từ 1; coords: danh sách (x, y) cho đỉnh 1..n."""
    n = len(coords)
    es = sorted((min(u, v) - 1, max(u, v) - 1, w) for u, v, w in edges)
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write(f"{n} {len(es)}\n")
        for u, v, w in es:
            f.write(f"{u} {v} {w}\n")
        for i, (x, y) in enumerate(coords):
            f.write(f"{i} {i + 1} {x:.3f} {y:.3f}\n")
    print(f"  {path.name}: n = {n}, m = {len(es)}")


def random_graph(n, m, seed, radius=3.0):
    """Đỉnh trên vòng tròn (có nhiễu nhỏ); cây khung ngẫu nhiên + cạnh ngẫu nhiên cho đủ m."""
    rng = random.Random(seed)
    coords = []
    for i in range(n):
        ang = 2 * math.pi * i / n
        r = radius * (1 + rng.uniform(-0.12, 0.12))
        coords.append((r * math.cos(ang), r * math.sin(ang)))
    edges, used = [], set()
    # Cây khung: đỉnh i (i >= 2) nối với một đỉnh ngẫu nhiên trong 1..i-1 => liên thông
    for i in range(2, n + 1):
        j = rng.randint(1, i - 1)
        edges.append((j, i, rng.randint(1, 20)))
        used.add((j, i))
    while len(edges) < m:
        u, v = sorted(rng.sample(range(1, n + 1), 2))
        if (u, v) not in used:
            used.add((u, v))
            edges.append((u, v, rng.randint(1, 20)))
    return edges, coords


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    # Ví dụ giáo trình. Tọa độ = vị trí tâm các hình tròn trên slide (đơn vị ~1000 EMU), trục y lên.
    edges = [(1, 2, 5), (1, 3, 2), (2, 3, 1), (2, 4, 5), (3, 4, 9),
             (3, 5, 11), (4, 5, 2), (4, 6, 8), (5, 6, 3)]
    coords = [(0.0, 0.0), (1.6, 0.7), (1.6, -0.7), (4.7, 0.7), (4.7, -0.7), (6.5, 0.0)]
    write_graph(OUT / "giao_trinh.txt", edges, coords)
    for name, n, m, seed in [("nho_thua", 8, 10, 11), ("nho_trung_binh", 10, 20, 12), ("nho_day", 12, 50, 13)]:
        e, c = random_graph(n, m, seed)
        write_graph(OUT / f"{name}.txt", e, c)


if __name__ == "__main__":
    main()
