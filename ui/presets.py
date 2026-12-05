"""
Bộ đồ thị mẫu cỡ nhỏ (Presets) dùng cho Tab 1: Mô phỏng từng bước.
Lưu ý: Chỉ số đỉnh trong dữ liệu là 0..(V-1) để khớp với C,
khi hiển thị lên giao diện sẽ cộng thêm 1 (hiển thị 1..V) cho khớp với Slide bài giảng.
"""
import math
import random


PRESETS = {
    "1. Ví dụ Slide Bài giảng 12 (6 đỉnh, 9 cạnh vô hướng)": {
        "num_vertices": 6,
        "is_directed": 0,
        "source": 0,
        "target": 5,
        "edges": [
            (0, 1, 5), (0, 2, 2), (1, 2, 1), (1, 3, 5),
            (2, 3, 9), (2, 4, 11), (3, 4, 2), (3, 5, 8), (4, 5, 3),
        ],
        "coords": [
            (0.12, 0.50), (0.38, 0.22), (0.38, 0.78),
            (0.66, 0.22), (0.66, 0.78), (0.88, 0.50),
        ],
    },
    "2. Đồ thị Thưa - Giao thông Ngoại ô (8 đỉnh, 10 cạnh)": {
        "num_vertices": 8,
        "is_directed": 0,
        "source": 0,
        "target": 7,
        "edges": [
            (0, 1, 4), (0, 2, 7), (1, 3, 5), (2, 3, 2), (2, 4, 6),
            (3, 5, 8), (4, 5, 3), (4, 6, 4), (5, 7, 5), (6, 7, 2),
        ],
        "coords": [
            (0.10, 0.50), (0.30, 0.22), (0.30, 0.78), (0.50, 0.35),
            (0.50, 0.78), (0.72, 0.28), (0.72, 0.76), (0.90, 0.50),
        ],
    },
    "3. Đồ thị Dày - Giao thông Đô thị (7 đỉnh, 18 cung)": {
        "num_vertices": 7,
        "is_directed": 1,
        "source": 0,
        "target": 6,
        "edges": [
            (0, 1, 14), (0, 2, 9), (0, 3, 20), (0, 4, 25),
            (1, 2, 2), (1, 3, 6), (1, 5, 15),
            (2, 1, 3), (2, 3, 11), (2, 4, 8), (2, 5, 18),
            (3, 4, 3), (3, 5, 5), (3, 6, 14),
            (4, 5, 2), (4, 6, 12),
            (5, 6, 4), (1, 6, 22),
        ],
        "coords": [
            (0.10, 0.50), (0.32, 0.18), (0.32, 0.82), (0.54, 0.50),
            (0.72, 0.82), (0.72, 0.18), (0.91, 0.50),
        ],
    },
    "4. Kịch bản kích hoạt Mark & Cascading-Cut (10 đỉnh)": {
        "num_vertices": 10,
        "is_directed": 1,
        "source": 0,
        "target": -1,
        "edges": [
            (0, 1, 10),
            (0, 2, 52), (0, 3, 53), (0, 4, 54), (0, 5, 55),
            (0, 6, 56), (0, 7, 57), (0, 8, 58), (0, 9, 59),
            (1, 9, 20), (1, 8, 21), (1, 7, 22), (1, 6, 23), (1, 5, 24), (1, 4, 25),
        ],
        "coords": [
            (0.10, 0.50), (0.28, 0.20),
            (0.50, 0.12), (0.68, 0.18), (0.84, 0.30), (0.90, 0.50),
            (0.84, 0.70), (0.68, 0.82), (0.50, 0.88), (0.30, 0.80),
        ],
    },
}


def generate_random_small_graph(num_vertices=7, density=0.45, is_directed=0, seed=None):
    """Sinh nhanh một đồ thị nhỏ ngẫu nhiên (5..12 đỉnh) bố trí theo vòng tròn."""
    rng = random.Random(seed)
    V = max(4, min(12, int(num_vertices)))
    edges = []
    seen = set()

    # Đảm bảo liên thông cơ bản theo mạch vòng
    for i in range(V - 1):
        w = rng.randint(1, 15)
        edges.append((i, i + 1, w))
        seen.add((i, i + 1))
        if not is_directed:
            seen.add((i + 1, i))

    for u in range(V):
        for v in range(V):
            if u == v or (u, v) in seen:
                continue
            if not is_directed and u > v:
                continue
            if rng.random() < density:
                w = rng.randint(1, 20)
                edges.append((u, v, w))
                seen.add((u, v))
                if not is_directed:
                    seen.add((v, u))

    # Tính tọa độ vòng tròn chuẩn hóa (0..1)
    coords = []
    for i in range(V):
        angle = math.pi + 2.0 * math.pi * i / V
        cx = 0.50 + 0.38 * math.cos(angle)
        cy = 0.50 + 0.36 * math.sin(angle)
        coords.append((cx, cy))

    return {
        "num_vertices": V,
        "is_directed": int(is_directed),
        "source": 0,
        "target": V - 1,
        "edges": edges,
        "coords": coords,
    }
