"""
charts.py — Biểu đồ cột, đường và histogram tự vẽ trên tk.Canvas (không cần matplotlib).

Màu cố định cho 3 heap, dùng thống nhất trong giao diện và báo cáo:
    Binary Heap = xanh dương, Fibonacci Heap = cam, Fibonacci Heap pool = xanh lá.
Mỗi hàm xóa canvas rồi vẽ lại toàn bộ, nên gọi lại được nhiều lần khi dữ liệu thay đổi.
"""

import math

COLORS = {"bh": "#1f77b4", "fh": "#ff7f0e", "fhp": "#2ca02c"}
LABELS = {"bh": "Binary Heap", "fh": "Fibonacci Heap", "fhp": "Fibonacci Heap (pool)"}
FG, GRID, BG = "#222222", "#dddddd", "#ffffff"
FONT = ("Segoe UI", 9)
FONT_SMALL = ("Segoe UI", 8)
FONT_TITLE = ("Segoe UI", 10, "bold")
MARGIN = {"left": 62, "right": 14, "top": 30, "bottom": 46}


def fmt_num(v):
    """Số gọn cho nhãn trục: 1500 -> 1.5k, 2300000 -> 2.3M."""
    a = abs(v)
    if a >= 1e9: return f"{v / 1e9:.3g}G"
    if a >= 1e6: return f"{v / 1e6:.3g}M"
    if a >= 1e4: return f"{v / 1e3:.3g}k"
    if a >= 100: return f"{v:.0f}"
    return f"{v:.3g}"


def _size(canvas):
    """Kích thước thật của canvas (có sàn nhỏ để canvas chưa hiển thị vẫn vẽ được)."""
    return max(canvas.winfo_width(), 100), max(canvas.winfo_height(), 60)


def _scale(lo, hi, log):
    """Hàm đổi giá trị -> tọa độ [0,1] cho trục tuyến tính hoặc log."""
    if log:
        lo, hi = math.log10(max(lo, 1e-12)), math.log10(max(hi, lo * 1.0001, 1e-12))
        return lambda v: (math.log10(max(v, 1e-12)) - lo) / (hi - lo if hi > lo else 1)
    return lambda v: (v - lo) / (hi - lo if hi > lo else 1)


def _ticks(lo, hi, log, n=5):
    if log:
        a, b = math.floor(math.log10(max(lo, 1e-12))), math.ceil(math.log10(max(hi, 1e-12)))
        return [10.0 ** k for k in range(a, b + 1)]
    step = (hi - lo) / n if hi > lo else 1
    mag = 10 ** math.floor(math.log10(step)) if step > 0 else 1
    step = min((m * mag for m in (1, 2, 2.5, 5, 10) if m * mag >= step), default=step)
    start = math.ceil(lo / step) * step
    out, v = [], start
    while v <= hi + 1e-9 * abs(hi):
        out.append(v)
        v += step
    return out


def _frame(canvas, title, x_label, y_label, margin=None):
    """Xóa canvas, vẽ tiêu đề và nhãn trục; trả về (left, top, right, bottom) của vùng vẽ."""
    canvas.delete("all")
    w, h = _size(canvas)
    m = margin or MARGIN
    canvas.create_rectangle(0, 0, w, h, fill=BG, outline="")
    canvas.create_text(w / 2, 13, text=title, font=FONT_TITLE, fill=FG)
    if y_label:
        canvas.create_text(12, (m["top"] + h - m["bottom"]) / 2, text=y_label, font=FONT_SMALL, fill=FG, angle=90)
    if x_label:
        canvas.create_text((m["left"] + w - m["right"]) / 2, h - 8, text=x_label, font=FONT_SMALL, fill=FG)
    return m["left"], m["top"], w - m["right"], h - m["bottom"]


def _legend(canvas, names, colors, labels, right, top):
    x = right
    for name in reversed(names):
        text = labels.get(name, name)
        x -= 18 + 6.2 * len(text)
        canvas.create_rectangle(x, top - 20, x + 10, top - 10, fill=colors[name], outline="")
        canvas.create_text(x + 14, top - 15, text=text, anchor="w", font=FONT_SMALL, fill=FG)


def _y_axis(canvas, box, ymin, ymax, log):
    left, top, right, bottom = box
    f = _scale(ymin, ymax, log)
    for t in _ticks(ymin, ymax, log):
        y = bottom - f(t) * (bottom - top)
        if top - 1 <= y <= bottom + 1:
            canvas.create_line(left, y, right, y, fill=GRID)
            canvas.create_text(left - 6, y, text=fmt_num(t), anchor="e", font=FONT_SMALL, fill=FG)
    canvas.create_line(left, top, left, bottom, fill=FG)
    canvas.create_line(left, bottom, right, bottom, fill=FG)
    return f


def draw_bar_chart(canvas, labels, series, colors=COLORS, title="", y_label="", log_scale=False, names=LABELS):
    """Cột nhóm. series: {tên_chuỗi: [giá trị theo từng nhãn (None = bỏ qua)]}."""
    box = _frame(canvas, title, "", y_label)
    left, top, right, bottom = box
    vals = [v for s in series.values() for v in s if v is not None and (v > 0 or not log_scale)]
    if not vals or not labels:
        canvas.create_text((left + right) / 2, (top + bottom) / 2, text="(chưa có dữ liệu)", font=FONT, fill="#888")
        return
    ymax = max(vals) * 1.08
    ymin = min(vals) / 1.5 if log_scale else 0.0
    f = _y_axis(canvas, box, ymin, ymax, log_scale)
    keys = list(series)
    gw = (right - left) / len(labels)
    bw = min(34, gw * 0.8 / max(len(keys), 1))
    for i, lab in enumerate(labels):
        cx = left + gw * (i + 0.5)
        for j, k in enumerate(keys):
            v = series[k][i] if i < len(series[k]) else None
            if v is None or (log_scale and v <= 0):
                continue
            x0 = cx + (j - len(keys) / 2) * bw
            y = bottom - max(0.0, min(1.0, f(v))) * (bottom - top)
            canvas.create_rectangle(x0, y, x0 + bw - 1, bottom, fill=colors.get(k, "#888"), outline="")
            canvas.create_text(x0 + (bw - 1) / 2, y - 7, text=fmt_num(v), font=FONT_SMALL, fill=FG)   # giá trị trên đầu cột
        canvas.create_text(cx, bottom + 14, text=str(lab)[:max(6, int(gw / 6))], font=FONT_SMALL, fill=FG)
    _legend(canvas, keys, colors, names, right, top)


def draw_line_chart(canvas, xs, series, colors=COLORS, title="", x_label="", y_label="", log_x=False, log_y=False, names=LABELS):
    """Đường có điểm đánh dấu. xs: danh sách x; series: {tên: [y theo từng x (None = bỏ qua)]}."""
    box = _frame(canvas, title, x_label, y_label)
    left, top, right, bottom = box
    ys = [v for s in series.values() for v in s if v is not None and (v > 0 or not log_y)]
    xv = [x for x in xs if x is not None and (x > 0 or not log_x)]
    if not ys or not xv:
        canvas.create_text((left + right) / 2, (top + bottom) / 2, text="(chưa có dữ liệu)", font=FONT, fill="#888")
        return
    ymax = max(ys) * 1.08
    ymin = min(ys) / 1.5 if log_y else min(0.0, min(ys))
    fy = _y_axis(canvas, box, ymin, ymax, log_y)
    xmin, xmax = min(xv), max(xv)
    fx = _scale(xmin, xmax if xmax > xmin else xmin * 1.1 + 1, log_x)
    for t in _ticks(xmin, xmax if xmax > xmin else xmin + 1, log_x, 6):
        x = left + 14 + fx(t) * (right - left - 28)
        if left <= x <= right:
            canvas.create_line(x, bottom, x, bottom + 4, fill=FG)
            canvas.create_text(x, bottom + 14, text=fmt_num(t), font=FONT_SMALL, fill=FG)
    for k, s in series.items():
        pts = []
        for x, y in zip(xs, s):
            if x is None or y is None or (log_x and x <= 0) or (log_y and y <= 0):
                continue
            pts.append((left + 14 + fx(x) * (right - left - 28), bottom - max(0.0, min(1.0, fy(y))) * (bottom - top)))
        if len(pts) > 1:
            canvas.create_line(*[c for p in pts for c in p], fill=colors.get(k, "#888"), width=2)
        for px, py in pts:
            canvas.create_oval(px - 3, py - 3, px + 3, py + 3, fill=colors.get(k, "#888"), outline="")
    _legend(canvas, list(series), colors, names, right, top)


def draw_histogram(canvas, labels, counts, title="", color="#6a8caf", y_label="số lượng"):
    """Histogram: mỗi nhãn một cột; chiều cao theo thang căn bậc hai nếu chênh lệch quá lớn."""
    box = _frame(canvas, title, "", "", margin={"left": 8, "right": 8, "top": 40, "bottom": 22})
    left, top, right, bottom = box
    if not counts or max(counts) == 0:
        canvas.create_text((left + right) / 2, (top + bottom) / 2, text="(chưa có dữ liệu)", font=FONT, fill="#888")
        return
    nz = [i for i, c in enumerate(counts) if c > 0]            # chỉ vẽ khoảng từ cột có dữ liệu đầu tiên tới cuối cùng
    labels, counts = labels[nz[0]:nz[-1] + 1], counts[nz[0]:nz[-1] + 1]
    cmax = max(counts)
    gw = (right - left) / len(counts)
    canvas.create_line(left, bottom, right, bottom, fill=FG)
    for i, c in enumerate(counts):
        h = (bottom - top) * (c / cmax)
        x0 = left + gw * i + 2
        canvas.create_rectangle(x0, bottom - h, x0 + gw - 4, bottom, fill=color, outline="")
        if c > 0:
            canvas.create_text(x0 + (gw - 4) / 2, bottom - h - 7, text=fmt_num(c), font=FONT_SMALL, fill=FG)
        canvas.create_text(x0 + (gw - 4) / 2, bottom + 11, text=str(labels[i]), font=FONT_SMALL, fill=FG)
