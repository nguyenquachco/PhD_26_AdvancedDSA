"""
draw.py — Vẽ đồ thị và cấu trúc heap lên tk.Canvas cho Tab 1 (mô phỏng từng bước).

Quy ước màu (có chú giải ở góc canvas):
  đỉnh trắng = chưa gặp, vàng = đang trong heap, xanh lá = đã chốt;
  cạnh xám = bình thường, xanh dương đậm = thuộc cây đường đi ngắn nhất, cam = cạnh vừa xét,
  đỏ = đường đi từ nguồn tới đích.
Heap: nút xám = đã bị đánh dấu (mark), viền đôi/đậm = nút min.
Tọa độ đồ thị có trục y hướng LÊN (như vĩ độ) nên khi vẽ phải lật trục y.
"""

import math

STATE_FILL = ["#ffffff", "#ffe97a", "#8fe39a"]
STATE_TEXT = ["chưa gặp", "trong heap", "đã chốt"]
FG = "#222222"
FONT = ("Segoe UI", 10, "bold")
FONT_SMALL = ("Segoe UI", 8)
R = 16   # bán kính nút


def _canvas_size(canvas):
    return max(canvas.winfo_width(), 300), max(canvas.winfo_height(), 220)


def fit_coords(coords, w, h, margin=44, bottom_extra=34):
    """Co giãn tọa độ vào canvas w x h (giữ tỉ lệ, lật trục y); chừa chỗ cho chú giải ở đáy."""
    xs, ys = [c[0] for c in coords], [c[1] for c in coords]
    dx, dy = max(xs) - min(xs), max(ys) - min(ys)
    aw, ah = w - 2 * margin, h - 2 * margin - bottom_extra
    scale = min(aw / dx if dx > 1e-9 else 1e9, ah / dy if dy > 1e-9 else 1e9)
    if scale >= 1e8:
        scale = 1.0
    ox = margin + (aw - dx * scale) / 2
    oy = margin + (ah - dy * scale) / 2
    return [(ox + (x - min(xs)) * scale, oy + (max(ys) - y) * scale) for x, y in coords]


def _legend(canvas, items, x, y):
    for text, fill in items:
        canvas.create_rectangle(x, y, x + 11, y + 11, fill=fill, outline=FG)
        canvas.create_text(x + 15, y + 6, text=text, anchor="w", font=FONT_SMALL, fill=FG)
        x += 24 + 6 * len(text)


def draw_graph(canvas, g, snap=None, scan=None, path=None):
    """Vẽ đồ thị g (dict của graphio.read_small_graph) ở trạng thái snap (dict có dist/prev/state hoặc None)."""
    canvas.delete("all")
    w, h = _canvas_size(canvas)
    n, names = g["n"], g["names"]
    pos = fit_coords(g["coords"], w, h)
    prev = snap["prev"] if snap else [-1] * n
    state = snap["state"] if snap else [0] * n
    dist = snap["dist"] if snap else [None] * n
    path_edges = {frozenset((path[i], path[i + 1])) for i in range(len(path) - 1)} if path else set()
    scan_edge = frozenset(scan) if scan else None

    for u, v, wt in g["edges"]:                                    # cạnh
        color, width = "#9aa0a6", 1
        if prev[v] == u or prev[u] == v:
            color, width = "#1f4fbf", 3
        if scan_edge == frozenset((u, v)):
            color, width = "#ff8c00", 4
        if frozenset((u, v)) in path_edges:
            color, width = "#e02020", 5
        canvas.create_line(*pos[u], *pos[v], fill=color, width=width)
        mx, my = (pos[u][0] + pos[v][0]) / 2, (pos[u][1] + pos[v][1]) / 2
        canvas.create_rectangle(mx - 8, my - 7, mx + 8, my + 7, fill="white", outline="")
        canvas.create_text(mx, my, text=str(wt), font=FONT_SMALL, fill="#555")
    for i in range(n):                                              # đỉnh
        x, y = pos[i]
        canvas.create_oval(x - R, y - R, x + R, y + R, fill=STATE_FILL[state[i]], outline=FG, width=2)
        canvas.create_text(x, y, text=names[i], font=FONT, fill=FG)
        d = "∞" if dist[i] is None else str(dist[i])
        canvas.create_text(x, y + R + 9, text=f"d={d}", font=FONT_SMALL, fill="#1f4fbf")
    _legend(canvas, [(STATE_TEXT[0], STATE_FILL[0]), (STATE_TEXT[1], STATE_FILL[1]), (STATE_TEXT[2], STATE_FILL[2]),
                     ("cây đường đi", "#1f4fbf"), ("cạnh vừa xét", "#ff8c00")], 8, h - 20)


def _node(canvas, x, y, text, key, marked=False, is_min=False):
    fill = "#c8c8c8" if marked else "#ffffff"
    canvas.create_oval(x - R + 2, y - R + 2, x + R - 2, y + R - 2, fill=fill, outline=FG, width=3 if is_min else 1)
    canvas.create_text(x, y, text=text, font=("Segoe UI", 9, "bold"), fill=FG)
    canvas.create_text(x, y + R + 6, text=str(key), font=FONT_SMALL, fill="#9a3b00")


def _empty(canvas, w, h):
    canvas.create_text(w / 2, h / 2 - 20, text="(heap rỗng)", font=("Segoe UI", 11, "italic"), fill="#888")


def draw_heap(canvas, heap, names):
    """Vẽ cấu trúc heap từ ảnh chụp JSON (type 'binary' hoặc 'fib')."""
    canvas.delete("all")
    w, h = _canvas_size(canvas)
    if heap is None:
        return
    if heap["type"] == "binary":
        _draw_binary(canvas, heap, names, w, h)
    else:
        _draw_fib(canvas, heap, names, w, h)
    if heap["type"] == "fib":
        _legend(canvas, [("nút bị đánh dấu", "#c8c8c8"), ("nút min: viền đậm", "#ffffff")], 8, h - 20)


def _draw_binary(canvas, heap, names, w, h):
    items = heap["items"]
    if not items:
        _empty(canvas, w, h)
        return
    levels = int(math.floor(math.log2(len(items)))) + 1
    top, step = 40, min(70, (h - 130) / max(levels, 1))
    pos = []
    for i in range(len(items)):
        lv = int(math.floor(math.log2(i + 1)))
        j = i - (2 ** lv - 1)
        pos.append((30 + (j + 0.5) * (w - 60) / (2 ** lv), top + lv * step))
    for i in range(1, len(items)):
        p = (i - 1) // 2
        canvas.create_line(*pos[p], *pos[i], fill="#777")
    for i, (v, key) in enumerate(items):
        _node(canvas, pos[i][0], pos[i][1], names[v], key)
    canvas.create_text(8, h - 62, text="mảng (chỉ số 0, 1, 2, ...):", anchor="w", font=FONT_SMALL, fill="#555")
    bw = min(58, (w - 20) / len(items))
    for i, (v, key) in enumerate(items):
        x = 10 + i * bw
        canvas.create_rectangle(x, h - 50, x + bw, h - 24, fill="#f4f4f4", outline=FG)
        canvas.create_text(x + bw / 2, h - 37, text=f"{names[v]}:{key}", font=FONT_SMALL, fill=FG)
        canvas.create_text(x + bw / 2, h - 16, text=str(i), font=FONT_SMALL, fill="#888")


def _draw_fib(canvas, heap, names, w, h):
    roots = heap["roots"]
    if not roots:
        _empty(canvas, w, h)
        return

    def width(t):
        return max(1, sum(width(c) for c in t["children"]))

    total = sum(width(r) for r in roots) + 0.6 * (len(roots) - 1)
    unit = min(52.0, (w - 40) / total)
    x_start = max(20.0, (w - total * unit) / 2)          # căn giữa cả rừng theo chiều ngang
    placed, edges, root_idx = [], [], []

    def place(t, left, depth, parent):
        wd = width(t)
        idx = len(placed)
        placed.append((t, x_start + (left + wd / 2) * unit, 100 + depth * min(66, (h - 170) / 4)))
        if parent is not None:
            edges.append((parent, idx))
        cur = left
        for c in t["children"]:
            cur += place(c, cur, depth + 1, idx)
        return wd

    cursor = 0.0
    for r in roots:
        root_idx.append(len(placed))
        cursor += place(r, cursor, 0, None) + 0.6
    for p, c in edges:
        canvas.create_line(placed[p][1], placed[p][2], placed[c][1], placed[c][2], fill="#777")
    for t, x, y in placed:
        _node(canvas, x, y, names[t["v"]], t["key"], marked=bool(t["mark"]), is_min=(t["v"] == heap["min"]))
    for i in root_idx:                                              # mũi tên "min"
        t, x, y = placed[i]
        if t["v"] == heap["min"]:
            canvas.create_line(x, y - 40, x, y - R - 2, arrow="last", width=2)
            canvas.create_text(x, y - 46, text="min", font=FONT_SMALL, fill=FG)
    canvas.create_text(8, 12, text="Các cây ở hàng trên cùng là DANH SÁCH GỐC (nối vòng, đọc từ trái sang phải)", anchor="w", font=FONT_SMALL, fill="#555")
