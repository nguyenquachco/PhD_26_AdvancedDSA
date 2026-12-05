"""
Các hàm vẽ trực quan bằng tkinter.Canvas thuần túy (create_oval, create_line, create_text).
Thiết kế phẳng, ngắn gọn để học viên dễ dàng giải thích từng dòng khi bảo vệ trước hội đồng.
"""
import math
import tkinter as tk


def fmt_key(val):
    """Định dạng giá trị khoảng cách/khóa: >= 1e17 hiển thị là ∞."""
    if val >= 1e17:
        return "∞"
    if abs(val - round(val)) < 1e-6:
        return str(int(round(val)))
    return f"{val:.1f}"


def draw_graph(canvas, graph_cfg, step_data):
    """
    Vẽ trạng thái hiện tại của đồ thị:
    - Cạnh thường màu xám, cạnh đang nới lỏng (active_edge) màu đỏ cam nổi bật.
    - Cạnh thuộc cây đường đi ngắn nhất (parent[v] -> v) tô màu xanh lá đậm kèm mũi tên.
    - Đỉnh chưa thăm màu xám, đỉnh trong Heap xanh nhạt, đỉnh vừa rút u màu vàng cam,
      đỉnh đã tối ưu (settled) màu xanh lá.
    """
    canvas.delete("all")
    w = max(canvas.winfo_width(), 420)
    h = max(canvas.winfo_height(), 300)

    V = graph_cfg["num_vertices"]
    is_dir = graph_cfg["is_directed"]
    edges = graph_cfg["edges"]
    src = graph_cfg["source"]
    tgt = graph_cfg["target"]
    coords = [(x * w, y * h) for (x, y) in graph_cfg["coords"]]

    dist = step_data["dist"]
    parent = step_data["parent"]
    settled = step_data["settled"]
    cur_u = step_data["current_u"]
    act_u, act_v = step_data["active_edge"]

    # Tập các cạnh thuộc cây đường đi ngắn nhất hiện tại (parent[v] -> v)
    tree_edges = set()
    for v in range(V):
        if parent[v] >= 0:
            tree_edges.add((parent[v], v))

    r = 19  # Bán kính hình tròn biểu diễn đỉnh

    # 1. Vẽ các cạnh
    for (u, v, wt) in edges:
        x1, y1 = coords[u]
        x2, y2 = coords[v]
        dx, dy = x2 - x1, y2 - y1
        length = math.hypot(dx, dy)
        if length < 1e-6:
            continue
        ux, uy = dx / length, dy / length

        is_active = (u == act_u and v == act_v) or (not is_dir and u == act_v and v == act_u)
        is_tree_uv = (u, v) in tree_edges
        is_tree_vu = (v, u) in tree_edges

        # Tách nhẹ đường cong nếu có 2 cung ngược chiều trên đồ thị có hướng
        sx1, sy1 = x1 + ux * r, y1 + uy * r
        sx2, sy2 = x2 - ux * r, y2 - uy * r

        color = "#9ca3af"
        width = 1.6
        arrow_opt = tk.LAST if is_dir else tk.NONE

        if is_tree_uv or is_tree_vu:
            color = "#059669"
            width = 3.0
            if not is_dir:
                if is_tree_uv:
                    arrow_opt = tk.LAST
                else:
                    arrow_opt = tk.FIRST
        if is_active:
            color = "#dc2626"
            width = 3.5

        canvas.create_line(sx1, sy1, sx2, sy2, fill=color, width=width, arrow=arrow_opt, arrowshape=(10, 12, 4))

        # Nhãn trọng số đặt lệch sang 1 bên trung điểm để dễ đọc
        mx, my = (x1 + x2) / 2.0 - uy * 11, (y1 + y2) / 2.0 + ux * 11
        canvas.create_rectangle(mx - 12, my - 8, mx + 12, my + 8, fill="#ffffff", outline="")
        canvas.create_text(mx, my, text=fmt_key(wt), fill="#1f2937", font=("Segoe UI", 9, "bold"))

    # 2. Vẽ các đỉnh và nhãn khoảng cách d[v]
    for v in range(V):
        x, y = coords[v]
        if v == cur_u:
            fill, outline, txt_col = "#f59e0b", "#b45309", "#ffffff"
        elif settled[v]:
            fill, outline, txt_col = "#10b981", "#047857", "#ffffff"
        elif dist[v] < 1e17:
            fill, outline, txt_col = "#dbeafe", "#2563eb", "#1e3a8a"
        else:
            fill, outline, txt_col = "#f3f4f6", "#6b7280", "#374151"

        if v == src:
            canvas.create_oval(x - r - 4, y - r - 4, x + r + 4, y + r + 4, outline="#2563eb", width=2)
        if v == tgt:
            canvas.create_oval(x - r - 4, y - r - 4, x + r + 4, y + r + 4, outline="#9333ea", width=2, dash=(3, 2))

        canvas.create_oval(x - r, y - r, x + r, y + r, fill=fill, outline=outline, width=2)
        canvas.create_text(x, y, text=str(v + 1), fill=txt_col, font=("Segoe UI", 10, "bold"))

        # Nhãn khoảng cách d[v] ngay dưới đỉnh
        lbl = f"d={fmt_key(dist[v])}"
        canvas.create_rectangle(x - 22, y + r + 2, x + 22, y + r + 18, fill="#fefce8", outline="#d1d5db")
        canvas.create_text(x, y + r + 10, text=lbl, fill="#111827", font=("Consolas", 8, "bold"))

    # Chú thích màu sắc ngắn gọn ở góc trên trái
    canvas.create_text(
        8, 10, anchor="nw",
        text="● Vàng: Đỉnh u đang xét  |  ● Xanh lá: Đã tối ưu (S)  |  ● Xanh nhạt: Trong Heap  |  → Xanh: Đỉnh cha π[v]",
        fill="#374151", font=("Segoe UI", 8)
    )


def draw_binary_heap(canvas, bin_heap):
    """Vẽ Binary Min-Heap gồm cả dạng Cây nhị phân ở trên và thanh Mảng data[] + pos[] ở dưới."""
    canvas.delete("all")
    w = max(canvas.winfo_width(), 440)
    h = max(canvas.winfo_height(), 210)

    nodes = bin_heap["nodes"]
    pos_arr = bin_heap["pos"]
    hl_set = set(bin_heap["highlight_indices"])
    n = len(nodes)

    canvas.create_text(
        8, 8, anchor="nw",
        text=f"BINARY MIN-HEAP (size = {n})  —  Biểu diễn Cây nhị phân & Mảng ánh xạ pos[v]",
        fill="#1e3a8a", font=("Segoe UI", 9, "bold")
    )

    if n == 0:
        canvas.create_text(w / 2, h * 0.42, text="(Binary Heap rỗng)", fill="#6b7280", font=("Segoe UI", 10, "italic"))
    else:
        max_lvl = int(math.floor(math.log2(n))) + 1
        tree_top = 34
        tree_h = max(90, h - 98)
        dy = tree_h / max(1, max_lvl)

        coords = []
        for i in range(n):
            lvl = int(math.floor(math.log2(i + 1)))
            idx_in_lvl = i - ((1 << lvl) - 1)
            slots = 1 << lvl
            x = (w / (slots + 1)) * (idx_in_lvl + 1)
            # Canh đều chính xác hơn theo hệ tọa độ nhị phân
            x = w * (idx_in_lvl + 0.5) / slots
            y = tree_top + lvl * min(dy, 48) + 12
            coords.append((x, y))

        # Vẽ cạnh nối cha-con
        for i in range(1, n):
            p = (i - 1) // 2
            canvas.create_line(coords[p][0], coords[p][1], coords[i][0], coords[i][1], fill="#94a3b8", width=1.6)

        # Vẽ từng nút trên cây
        r = 15
        for i, item in enumerate(nodes):
            x, y = coords[i]
            is_hl = i in hl_set
            fill = "#fef08a" if is_hl else ("#dbeafe" if i == 0 else "#ffffff")
            outline = "#dc2626" if is_hl else ("#2563eb" if i == 0 else "#475569")
            canvas.create_oval(x - r, y - r, x + r, y + r, fill=fill, outline=outline, width=2 if is_hl else 1.5)
            canvas.create_text(x, y, text=f"{item['v']+1}:{fmt_key(item['key'])}", fill="#111827", font=("Consolas", 8, "bold"))

    # Vẽ thanh mảng data[] và pos[] ở đáy khung
    arr_y = h - 46
    box_w = min(46, max(28, (w - 90) / max(1, len(pos_arr))))
    canvas.create_text(8, arr_y + 9, anchor="w", text="data[]:", fill="#334155", font=("Consolas", 8, "bold"))
    for i, item in enumerate(nodes):
        bx = 62 + i * box_w
        fill = "#fef08a" if i in hl_set else "#f8fafc"
        canvas.create_rectangle(bx, arr_y, bx + box_w - 2, arr_y + 18, fill=fill, outline="#64748b")
        canvas.create_text(bx + box_w / 2 - 1, arr_y + 9, text=f"{item['v']+1}:{fmt_key(item['key'])}", font=("Consolas", 7))

    pos_y = h - 24
    canvas.create_text(8, pos_y + 9, anchor="w", text="pos[v]:", fill="#334155", font=("Consolas", 8, "bold"))
    for v, p in enumerate(pos_arr):
        bx = 62 + v * box_w
        canvas.create_rectangle(bx, pos_y, bx + box_w - 2, pos_y + 18, fill="#f1f5f9", outline="#94a3b8")
        p_txt = "-" if p < 0 else str(p)
        canvas.create_text(bx + box_w / 2 - 1, pos_y + 9, text=f"v{v+1}→{p_txt}", font=("Consolas", 7))


def _fib_subtree_width(node):
    """Tính độ rộng đơn vị (số cột lá) của một cây con Fibonacci Heap."""
    children = node.get("children", [])
    if not children:
        return 1
    return sum(_fib_subtree_width(c) for c in children)


def draw_fib_heap(canvas, fib_heap):
    """
    Vẽ Fibonacci Heap:
    - Thanh tiêu đề hiển thị n(H), t(H), m(H) và hàm thế năng Φ(H) = t(H) + 2m(H).
    - Các cây gốc nối với nhau bằng đường nét đứt danh sách liên kết kép vòng tròn.
    - Con trỏ min[H] màu đỏ chỉ vào nút gốc nhỏ nhất.
    - Nút bị đánh dấu (mark == 1) được TÔ ĐEN CHỮ TRẮNG theo đúng Slide Lecture 9!
    """
    canvas.delete("all")
    w = max(canvas.winfo_width(), 440)
    h = max(canvas.winfo_height(), 220)

    n = fib_heap["n"]
    t_trees = fib_heap["t_trees"]
    m_marked = fib_heap["m_marked"]
    phi = fib_heap["potential_phi"]
    min_v = fib_heap["min_v"]
    hl_set = set(fib_heap["highlight_v"])
    roots = fib_heap["roots"]

    canvas.create_text(
        8, 8, anchor="nw",
        text=f"FIBONACCI HEAP  |  n(H)={n},  t(H)={t_trees},  m(H)={m_marked}  ⇒  Φ(H) = t + 2m = {phi}",
        fill="#7c2d12", font=("Segoe UI", 9, "bold")
    )

    if not roots:
        canvas.create_text(w / 2, h * 0.5, text="(Fibonacci Heap rỗng)", fill="#6b7280", font=("Segoe UI", 10, "italic"))
        return

    widths = [_fib_subtree_width(rt) for rt in roots]
    total_units = max(1, sum(widths))
    unit_px = (w - 30) / total_units
    root_y = 56
    level_dy = 44
    r = 15

    # Hàm đệ quy vẽ từng cây con
    def draw_node_rec(node, x_left, width_units, y):
        cx = x_left + (width_units * unit_px) / 2.0
        children = node.get("children", [])
        child_x = x_left
        for c in children:
            cw = _fib_subtree_width(c)
            ccx = child_x + (cw * unit_px) / 2.0
            cy = y + level_dy
            canvas.create_line(cx, y + r, ccx, cy - r, fill="#64748b", width=1.6)
            draw_node_rec(c, child_x, cw, cy)
            child_x += cw * unit_px

        v = node["v"]
        is_marked = node["mark"] == 1
        is_hl = v in hl_set
        is_min = (v == min_v and y == root_y)

        if is_marked:
            # Nút tô đen khi mark == TRUE theo Slide Lecture 9
            fill, txt_col = "#111827", "#ffffff"
            outline = "#f97316" if is_hl else "#000000"
        elif is_hl:
            fill, txt_col, outline = "#fef08a", "#111827", "#dc2626"
        elif is_min:
            fill, txt_col, outline = "#fee2e2", "#991b1b", "#dc2626"
        else:
            fill, txt_col, outline = "#fff7ed", "#7c2d12", "#c2410c"

        if is_hl:
            canvas.create_oval(cx - r - 3, y - r - 3, cx + r + 3, y + r + 3, outline="#ef4444", width=2)
        canvas.create_oval(cx - r, y - r, cx + r, y + r, fill=fill, outline=outline, width=2)
        canvas.create_text(cx, y, text=f"{v+1}:{fmt_key(node['key'])}", fill=txt_col, font=("Consolas", 8, "bold"))
        return cx

    root_centers = []
    cur_x = 15
    for rt, rw in zip(roots, widths):
        cx = draw_node_rec(rt, cur_x, rw, root_y)
        root_centers.append((cx, rt["v"]))
        cur_x += rw * unit_px

    # Vẽ liên kết danh sách gốc vòng tròn giữa các gốc liên tiếp
    for i in range(len(root_centers) - 1):
        x1 = root_centers[i][0] + r
        x2 = root_centers[i + 1][0] - r
        if x2 > x1 + 4:
            canvas.create_line(x1, root_y, x2, root_y, fill="#ea580c", width=1.5, dash=(4, 2), arrow=tk.BOTH)

    # Vẽ mũi tên min[H] chỉ vào gốc nhỏ nhất
    for cx, rv in root_centers:
        if rv == min_v:
            canvas.create_line(cx, 26, cx, root_y - r - 2, fill="#dc2626", width=2.2, arrow=tk.LAST)
            canvas.create_text(cx + 26, 30, text="min[H]", fill="#dc2626", font=("Consolas", 8, "bold"))
            break

    canvas.create_text(
        8, h - 14, anchor="w",
        text="Chú thích: ● Nút tô đen = mark[x] TRUE (đã mất 1 con)  |  Đường nét đứt cam = danh sách gốc vòng tròn",
        fill="#4b5563", font=("Segoe UI", 8)
    )


def draw_benchmark_bars(canvas, summary):
    """Vẽ 3 cụm biểu đồ cột đơn giản (Thời gian ms, Thao tác cơ bản, Bộ nhớ KB) trực tiếp trên Canvas."""
    canvas.delete("all")
    w = max(canvas.winfo_width(), 320)
    h = max(canvas.winfo_height(), 360)

    if not summary:
        canvas.create_text(w / 2, h / 2, text="Chạy Benchmark để hiển thị\nbiểu đồ so sánh tại đây",
                           fill="#6b7280", font=("Segoe UI", 10), justify="center")
        return

    charts = [
        ("Thời gian chạy TB (ms)", [summary["bin_ms"], summary["fib_ptr_ms"], summary["fib_pool_ms"]], "{:.3f}"),
        ("Tổng thao tác cơ bản", [summary["bin_ops"], summary["fib_ptr_ops"], summary["fib_pool_ops"]], "{:,.0f}"),
        ("Bộ nhớ đỉnh Heap (KB)", [summary["bin_kb"], summary["fib_ptr_kb"], summary["fib_pool_kb"]], "{:.2f}"),
    ]
    labels = ["Binary", "Fib(Ptr)", "Fib(Pool)"]
    colors = ["#2563eb", "#ea580c", "#10b981"]

    sec_h = (h - 20) / 3.0
    for idx, (title, vals, fmt) in enumerate(charts):
        top = 10 + idx * sec_h
        canvas.create_text(12, top + 6, anchor="nw", text=title, fill="#111827", font=("Segoe UI", 9, "bold"))
        max_v = max(vals) if max(vals) > 0 else 1.0
        bar_area_w = w - 135
        for j in range(3):
            by = top + 28 + j * 24
            canvas.create_text(12, by + 8, anchor="w", text=labels[j], fill="#374151", font=("Consolas", 8, "bold"))
            bw = max(4.0, (vals[j] / max_v) * bar_area_w)
            canvas.create_rectangle(75, by, 75 + bw, by + 16, fill=colors[j], outline="")
            canvas.create_text(75 + bw + 6, by + 8, anchor="w", text=fmt.format(vals[j]),
                               fill="#111827", font=("Consolas", 8))
