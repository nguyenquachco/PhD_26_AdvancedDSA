"""
draw.py — Vẽ đồ thị và cấu trúc heap lên tk.Canvas cho Tab 1 (mô phỏng từng bước).

Quy ước màu (có chú giải ở góc canvas):
  Đồ thị: đỉnh trắng = chưa gặp, vàng = đang trong heap, xanh lá = đã chốt; cạnh xám = bình thường,
          xanh dương đậm = thuộc cây đường đi ngắn nhất, cam = cạnh đang xét, đỏ = đường đi tới đích;
          viền hồng nhấp nháy = đỉnh vừa đổi d hoặc trạng thái.
  Heap  : nền cam + viền cam = nút ĐANG được thao tác ở bước nhỏ này;
          nền xanh lá nhấp nháy = nút/kết quả MỚI (vừa thêm vào, vừa được đánh dấu...);
          khóa đỏ nhấp nháy = khóa vừa được giảm;
          vòng xanh dương nét đứt nhấp nháy = nút SẼ được thao tác ở bước nhỏ kế tiếp;
          nền xám + chấm đen = nút bị đánh dấu (mark); viền đậm + mũi tên "min" = nút min;
          nút mờ nét đứt bay lên = nút vừa rời heap.

CÁCH TẠO CHUYỂN ĐỘNG
  Mỗi khung (bước nhỏ) có một "bố cục": tọa độ của từng đỉnh trên canvas (heap_layout). Khi chuyển từ
  khung A sang khung B, tab_demo gọi draw_heap_frame nhiều lần với t tăng dần từ 0 đến 1; mỗi nút
  được vẽ ở điểm nằm giữa vị trí cũ (trong A) và vị trí mới (trong B) theo tỉ lệ t. Nhờ vậy người
  xem thấy nút nào di chuyển, đi từ đâu tới đâu.
Tọa độ đồ thị có trục y hướng LÊN (như vĩ độ) nên khi vẽ phải lật trục y.
"""

import math

STATE_FILL = ["#ffffff", "#ffe97a", "#8fe39a"]
STATE_TEXT = ["chưa gặp", "trong heap", "đã chốt"]
FG = "#222222"
FONT = ("Segoe UI", 10, "bold")
FONT_SMALL = ("Segoe UI", 8)
R = 16   # bán kính nút

C_FOCUS_FILL, C_FOCUS_LINE = "#ffd59e", "#e06a00"     # đang thao tác
C_NEW_FILL, C_NEW_LINE = "#9be89b", "#1a8f1a"         # mới / vừa đổi
C_NEXT = "#1f6fd1"                                     # sẽ thao tác tiếp
C_MARK = "#c8c8c8"                                     # bị đánh dấu
C_KEY, C_KEY_CHG = "#9a3b00", "#d00000"                # chữ khóa bình thường / vừa đổi
C_GRAPH_HL = "#d4145a"                                 # đỉnh vừa đổi trên đồ thị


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
    """Chú giải: mỗi mục (chữ, màu nền, kiểu) với kiểu "box" (ô vuông) hoặc "ring" (vòng nét đứt)."""
    for item in items:
        text, fill = item[0], item[1]
        kind = item[2] if len(item) > 2 else "box"
        if kind == "ring":
            canvas.create_oval(x, y, x + 11, y + 11, outline=fill, width=2, dash=(3, 2))
        else:
            canvas.create_rectangle(x, y, x + 11, y + 11, fill=fill, outline=item[3] if len(item) > 3 else FG,
                                    width=2 if len(item) > 3 else 1)
        canvas.create_text(x + 15, y + 6, text=text, anchor="w", font=FONT_SMALL, fill=FG)
        x += 24 + 6 * len(text)


# ============================================================================================ đồ thị
def draw_graph(canvas, g, snap=None, scan=None, path=None, hl=(), blink_on=True):
    """Vẽ đồ thị g (dict của graphio.read_small_graph) ở trạng thái snap (dict có dist/prev/state hoặc None).
    scan: cạnh đang xét (u, v); path: đường đi tới đích; hl: các đỉnh cần làm nổi (nhấp nháy theo blink_on)."""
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
        on = i in hl and blink_on
        if i in hl:                                                 # vòng ngoài báo "vừa thay đổi"
            canvas.create_oval(x - R - 5, y - R - 5, x + R + 5, y + R + 5, outline=C_GRAPH_HL if on else "#f3b6cb",
                               width=3 if on else 1)
        canvas.create_oval(x - R, y - R, x + R, y + R, fill=STATE_FILL[state[i]], outline=FG, width=2)
        canvas.create_text(x, y, text=names[i], font=FONT, fill=FG)
        d = "∞" if dist[i] is None else str(dist[i])
        canvas.create_text(x, y + R + 9, text=f"d={d}", font=("Segoe UI", 8, "bold") if on else FONT_SMALL,
                           fill=C_GRAPH_HL if on else "#1f4fbf")
    _legend(canvas, [(STATE_TEXT[0], STATE_FILL[0]), (STATE_TEXT[1], STATE_FILL[1]), (STATE_TEXT[2], STATE_FILL[2]),
                     ("cây đường đi", "#1f4fbf"), ("cạnh đang xét", "#ff8c00"), ("vừa đổi", C_GRAPH_HL, "ring")], 8, h - 20)


# ============================================================================================ bố cục heap
def fib_width(order, v):
    """Bề rộng (tính theo số "ô") của cây con gốc v khi vẽ: lá rộng 1, nút trong rộng bằng tổng các con."""
    kids = order.get(v, [])
    return max(1, sum(fib_width(order, c) for c in kids))


def fib_span(order):
    """Bề rộng của cả rừng: tổng bề rộng các cây gốc + khoảng cách 0,6 ô giữa hai cây."""
    roots = order.get(-1, [])
    return sum(fib_width(order, r) for r in roots) + 0.6 * max(0, len(roots) - 1)


def heap_layout(heap, w, h, order=None, span=1.0, cap=1):
    """Tính tọa độ mọi nút của heap trên canvas w x h.
      heap : dạng chuẩn hóa của stepper.normalize_heap;
      order: (Fibonacci) thứ tự vẽ {cha: [các con]};  span: bề rộng rừng lớn nhất trong cả lần chạy
             (dùng cố định để hình không co giãn qua lại giữa các khung);
      cap  : (Binary) số ô tối đa của mảng (= số đỉnh), để độ rộng ô cố định.
    Trả về dict: pos {v: (x, y)} (vị trí nút trên cây), edges [(cha, con)], và
      Binary: cell {v: (x, y)} (tâm ô mảng chứa v), cells (số ô đang dùng), bw, cy (đỉnh hàng ô);
      Fib   : roots [các gốc theo thứ tự], root_y."""
    if heap["type"] == "binary":
        items = heap["items"]
        levels = max(1, int(math.floor(math.log2(max(cap, 1)))) + 1)
        top, step = 46, min(70, (h - 150) / levels)
        bw = min(58, (w - 20) / max(cap, 1))
        cy = h - 50
        pos, cell, edges = {}, {}, []
        for i, (v, _) in enumerate(items):
            lv = int(math.floor(math.log2(i + 1)))
            j = i - (2 ** lv - 1)
            pos[v] = (30 + (j + 0.5) * (w - 60) / (2 ** lv), top + lv * step)
            cell[v] = (10 + i * bw + bw / 2, cy + 13)
            if i > 0:
                edges.append((items[(i - 1) // 2][0], v))
        return {"type": "binary", "pos": pos, "cell": cell, "edges": edges, "cells": len(items), "bw": bw, "cy": cy}

    order = order or {}
    roots = order.get(-1, [])
    unit = min(52.0, (w - 40) / max(span, 1.0))
    x0 = 20 + max(0.0, (w - 40) - span * unit) / 2             # căn giữa theo bề rộng LỚN NHẤT, không theo khung
    dy = min(66, (h - 170) / 4)
    pos, edges = {}, []

    def place(v, left, depth):
        wd = fib_width(order, v)
        pos[v] = (x0 + (left + wd / 2) * unit, 104 + depth * dy)
        cur = left
        for c in order.get(v, []):
            edges.append((v, c))
            cur += place(c, cur, depth + 1)
        return wd

    cursor = 0.0
    for r in roots:
        cursor += place(r, cursor, 0) + 0.6
    return {"type": "fib", "pos": pos, "edges": edges, "roots": roots, "root_y": 104}


# ============================================================================================ vẽ heap
def _ease(t):
    return t * t * (3 - 2 * t)                                  # chậm - nhanh - chậm cho chuyển động mềm


def _lerp(p, q, t):
    return (p[0] + (q[0] - p[0]) * t, p[1] + (q[1] - p[1]) * t)


def _node(canvas, x, y, name, key, *, marked=False, is_min=False, focus=False, new_on=False, next_on=False,
          key_on=False, ghost=False):
    """Vẽ một nút heap với các kiểu tô sáng (xem chú giải ở đầu file)."""
    fill, line, width, dash = (C_MARK if marked else "#ffffff"), FG, (3 if is_min else 1), None
    if focus:
        fill, line, width = C_FOCUS_FILL, C_FOCUS_LINE, 3
    if new_on:
        fill, line, width = C_NEW_FILL, C_NEW_LINE, 3
    if ghost:
        fill, line, width, dash = "#f0f0f0", "#9a9a9a", 1, (3, 2)
    if next_on:
        canvas.create_oval(x - R - 5, y - R - 5, x + R + 5, y + R + 5, outline=C_NEXT, width=2, dash=(4, 3))
    canvas.create_oval(x - R + 2, y - R + 2, x + R - 2, y + R - 2, fill=fill, outline=line, width=width, dash=dash)
    if marked and not ghost:                                    # chấm đen = có dấu (thấy được cả khi nút đang tô cam)
        canvas.create_oval(x + R - 8, y - R + 1, x + R - 1, y - R + 8, fill=FG, outline="")
    canvas.create_text(x, y, text=name, font=("Segoe UI", 9, "bold"), fill="#999" if ghost else FG)
    canvas.create_text(x, y + R + 6, text=str(key), font=("Segoe UI", 9, "bold") if key_on else FONT_SMALL,
                       fill="#aaa" if ghost else (C_KEY_CHG if key_on else C_KEY))


def draw_heap_frame(canvas, names, heap, lay, heap_a=None, lay_a=None, t=1.0, fx=None, new_on=True, next_on=False):
    """Vẽ heap của khung B (heap, lay). Nếu có khung A (heap_a, lay_a) và t < 1: vẽ trạng thái ở giữa
    hai khung — mỗi nút nằm giữa vị trí cũ và mới theo tỉ lệ t (0 = như A, 1 = như B).
      fx     : các tập tô sáng của khung B: focus, new, keychg, next, removed (tập số hiệu đỉnh);
      new_on : pha nhấp nháy của nút/khóa mới;  next_on : pha nhấp nháy của vòng "sẽ thao tác tiếp"."""
    canvas.delete("all")
    w, h = _canvas_size(canvas)
    fx = fx or {}
    focus, new, keychg, nxt = fx.get("focus", set()), fx.get("new", set()), fx.get("keychg", set()), fx.get("next", set())
    te = _ease(t)
    pa = lay_a["pos"] if lay_a else {}
    pos = {}                                                    # vị trí đang vẽ của từng nút
    for v, p in lay["pos"].items():
        if v in pa:
            pos[v] = _lerp(pa[v], p, te)
        else:                                                   # nút mới: rơi từ phía trên xuống
            pos[v] = _lerp((p[0], p[1] - 46), p, te) if lay_a else p
    ghosts = [v for v in pa if v not in lay["pos"]] if (lay_a and t < 1) else []

    if heap["type"] == "binary":
        _draw_binary(canvas, names, heap, lay, heap_a, lay_a, te, pos, ghosts, focus, new, keychg, nxt, new_on, next_on, w, h)
    else:
        _draw_fib(canvas, names, heap, lay, heap_a, lay_a, te, pos, ghosts, focus, new, keychg, nxt, new_on, next_on, w, h,
                  fx.get("min_unknown", False))
    legend = [("đang thao tác", C_FOCUS_FILL, "box", C_FOCUS_LINE), ("mới / vừa đổi", C_NEW_FILL, "box", C_NEW_LINE),
              ("sẽ thao tác tiếp", C_NEXT, "ring")]
    if heap["type"] == "fib":
        legend.append(("bị đánh dấu", C_MARK))
    _legend(canvas, legend, 8, h - 20 if heap["type"] == "fib" else 8)


def _keys_of(heap):
    if heap is None:
        return {}
    if heap["type"] == "binary":
        return dict(heap["items"])
    return {v: k for v, (k, _, _) in heap["nodes"].items()}


def _draw_binary(canvas, names, heap, lay, heap_a, lay_a, te, pos, ghosts, focus, new, keychg, nxt, new_on, next_on, w, h):
    items = heap["items"]
    keys, keys_a = dict(items), _keys_of(heap_a)
    if not items and not ghosts:
        canvas.create_text(w / 2, h / 2 - 20, text="(heap rỗng)", font=("Segoe UI", 11, "italic"), fill="#888")
    for p, c in lay["edges"]:                                   # cạnh cây (theo khung B, nối các vị trí đang vẽ)
        canvas.create_line(*pos[p], *pos[c], fill="#777")
    for v in ghosts:                                            # nút vừa rời heap: mờ dần, bay lên
        x, y = lay_a["pos"][v]
        _node(canvas, x, y - 40 * te, names[v], keys_a.get(v, ""), ghost=True)
    for v, _ in sorted(items, key=lambda it: it[0] in focus):  # nút đang thao tác vẽ sau cùng (nằm trên)
        x, y = pos[v]
        _node(canvas, x, y, names[v], keys[v], is_min=(items[0][0] == v), focus=v in focus,
              new_on=v in new and new_on, next_on=v in nxt and next_on, key_on=v in keychg and new_on)

    # mảng a[]: ô cố định, nội dung ô di chuyển theo phần tử
    bw, cy = lay["bw"], lay["cy"]
    ncell = max(lay["cells"], lay_a["cells"] if lay_a else 0)
    canvas.create_text(8, cy - 12, text="mảng a[] (ô số 0, 1, 2, ...):   cha của ô i là ô (i-1)/2;  hai con là 2i+1, 2i+2",
                       anchor="w", font=FONT_SMALL, fill="#555")
    for i in range(ncell):
        x = 10 + i * bw
        canvas.create_rectangle(x, cy, x + bw, cy + 26, fill="#f4f4f4" if i < lay["cells"] else "#ffffff",
                                outline=FG if i < lay["cells"] else "#bbb", dash=None if i < lay["cells"] else (2, 2))
        canvas.create_text(x + bw / 2, cy + 34, text=str(i), font=FONT_SMALL, fill="#888")
    cell_a = lay_a["cell"] if lay_a else {}
    for v, _ in items:
        cx, cyy = _lerp(cell_a[v], lay["cell"][v], te) if v in cell_a else lay["cell"][v]
        if v in focus or (v in new and new_on):
            fill = C_NEW_FILL if (v in new and new_on) else C_FOCUS_FILL
            canvas.create_rectangle(cx - bw / 2 + 2, cyy - 11, cx + bw / 2 - 2, cyy + 11, fill=fill, outline="")
        canvas.create_text(cx, cyy, text=f"{names[v]}:{keys[v]}", font=FONT_SMALL,
                           fill=C_KEY_CHG if (v in keychg and new_on) else FG)
    for v in ghosts:
        if v in cell_a:
            cx, cyy = cell_a[v]
            canvas.create_text(cx, cyy - 26 * te, text=f"{names[v]}:{keys_a.get(v, '')}", font=FONT_SMALL, fill="#aaa")


def _draw_fib(canvas, names, heap, lay, heap_a, lay_a, te, pos, ghosts, focus, new, keychg, nxt, new_on, next_on, w, h, min_unknown):
    nodes, keys_a = heap["nodes"], _keys_of(heap_a)
    canvas.create_text(8, 6, text="Hàng trên cùng là DANH SÁCH GỐC (danh sách vòng — thứ tự trong vòng không quan "
                                  "trọng); bên dưới mỗi gốc là cây của nó", anchor="nw", width=w - 16, font=FONT_SMALL,
                       fill="#555")
    if not nodes and not ghosts:
        canvas.create_text(w / 2, h / 2 - 20, text="(heap rỗng)", font=("Segoe UI", 11, "italic"), fill="#888")
    roots = lay["roots"]
    if roots:                                                   # đường nối danh sách gốc
        xs = [pos[r][0] for r in roots]
        y = sum(pos[r][1] for r in roots) / len(roots)
        canvas.create_line(min(xs) - R - 10, y, max(xs) + R + 10, y, fill="#7fa7d9", width=2, dash=(6, 4))
    for p, c in lay["edges"]:
        canvas.create_line(*pos[p], *pos[c], fill="#777")
    for v in ghosts:                                            # nút vừa rời heap: mờ dần, bay lên
        x, y = lay_a["pos"][v]
        _node(canvas, x, y - 40 * te, names[v], keys_a.get(v, ""), ghost=True)
    mn = heap["min"]
    for v in sorted(nodes, key=lambda x: x in focus):
        x, y = pos[v]
        k, _, mark = nodes[v]
        _node(canvas, x, y, names[v], k, marked=bool(mark), is_min=(v == mn), focus=v in focus,
              new_on=v in new and new_on, next_on=v in nxt and next_on, key_on=v in keychg and new_on)
    if mn is not None and mn in pos:                            # mũi tên "min"
        x, y = pos[mn]
        canvas.create_line(x, y - 44, x, y - R - 2, arrow="last", width=2)
        canvas.create_text(x, y - 50, text="min", font=FONT_SMALL, fill=FG)
    elif nodes and min_unknown:
        canvas.create_text(w - 8, 44, text="min = ?  (chưa xác định: sẽ tìm lại sau khi gom cây)", anchor="e",
                           font=("Segoe UI", 9, "bold"), fill=C_KEY_CHG)
