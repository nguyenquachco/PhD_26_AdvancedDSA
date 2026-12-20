"""
graphio.py — Đọc đồ thị NHỎ định dạng chuẩn (để vẽ trong Tab 1) và tính vài thống kê.

Định dạng: dòng 1 "n m"; m dòng "u v d"; n dòng "i name x y" (đỉnh từ 0, trục y hướng lên).
Không dùng cho đồ thị lớn (đọc bằng Python sẽ chậm): đồ thị lớn do lõi C xử lý.
"""

import json
import math
from pathlib import Path


def read_small_graph(path):
    """Trả về dict: n, m, edges [(u,v,w)], names, coords, path. Báo lỗi ValueError nếu file sai."""
    with open(path, encoding="utf-8") as f:
        first = f.readline().split()
        if len(first) != 2:
            raise ValueError("Dong 1 phai la 'n m'")
        n, m = int(first[0]), int(first[1])
        if n > 2000:
            raise ValueError(f"Do thi co {n} dinh: qua lon de ve (Tab 1 danh cho do thi nho)")
        edges = []
        for _ in range(m):
            u, v, w = f.readline().split()
            edges.append((int(u), int(v), int(w)))
        names, coords = [], []
        for i in range(n):
            parts = f.readline().split()
            if len(parts) < 4 or int(parts[0]) != i:
                raise ValueError(f"Dong dinh {i} khong hop le")
            names.append(parts[1])
            coords.append((float(parts[2]), float(parts[3])))
    if all(c == (0.0, 0.0) for c in coords):                # không có tọa độ: xếp trên vòng tròn
        coords = [(math.cos(2 * math.pi * i / n), math.sin(2 * math.pi * i / n)) for i in range(n)]
    return {"n": n, "m": m, "edges": edges, "names": names, "coords": coords, "path": str(path)}


def graph_stats(g):
    """Thống kê nhanh của đồ thị nhỏ: số đỉnh, số cạnh, bậc, mật độ, trọng số."""
    n, m = g["n"], g["m"]
    deg = [0] * n
    for u, v, _ in g["edges"]:
        deg[u] += 1
        deg[v] += 1
    ws = [w for _, _, w in g["edges"]] or [0]
    return {"n": n, "m": m, "avg_deg": 2 * m / n if n else 0, "deg_min": min(deg), "deg_max": max(deg),
            "density": 2 * m / (n * (n - 1)) if n > 1 else 0, "w_min": min(ws), "w_max": max(ws),
            "w_mean": sum(ws) / len(ws)}


def read_info_json(path):
    """Đọc file .info.json đi kèm một bộ dữ liệu thực (nếu có); None nếu không có."""
    p = Path(path).with_suffix(".info.json")
    if not p.exists():
        return None
    try:
        return json.loads(p.read_text(encoding="utf-8"))
    except (OSError, ValueError):
        return None
