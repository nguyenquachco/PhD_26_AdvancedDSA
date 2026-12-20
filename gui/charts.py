"""
charts.py — Biểu đồ cột, đường và histogram tự vẽ trên tk.Canvas (không cần matplotlib).

Màu cố định cho 3 heap, dùng thống nhất trong giao diện và báo cáo:
    Binary Heap = xanh dương, Fibonacci Heap = cam, Fibonacci Heap pool = xanh lá.
Mỗi hàm xóa canvas rồi vẽ lại toàn bộ, nên gọi lại được nhiều lần khi dữ liệu thay đổi.
"""

import math

COLORS = {"bh": "#1f77b4", "fh": "#ff7f0e", "fhp": "#2ca02c"}
LABELS = {"bh": "Binary Heap", "fh": "Fibonacci Heap", "fhp": "Fibonacci Heap (pool)"}
# Biểu đồ đường: mỗi heap một ký hiệu điểm và kiểu nét riêng để các đường trùng nhau vẫn phân biệt được
# (FH và FHP thường gần như trùng nhau): BH = vòng tròn rỗng, FH = dấu +, FHP = dấu x và nét đứt.
MARKERS = {"bh": "o", "fh": "+", "fhp": "x"}
DASHES = {"fhp": (7, 4)}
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
        inside = lambda ts: [t for t in ts if lo <= t <= hi]
        out = [10.0 ** k for k in range(a, b + 1)]
        if len(inside(out)) < 2:                     # dải hẹp (trong một bậc 10): thêm vạch 2 và 5 x 10^k
            out = [c * 10.0 ** k for k in range(a, b + 1) for c in (1, 2, 5)]
        if len(inside(out)) < 2:                     # vẫn hẹp: dùng vạch chia đều như trục tuyến tính
            return _ticks(lo, hi, False, n)
        return out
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


def _legend(canvas, names, colors, labels, right, top, lines=False):
    """Chú giải ở góc trên bên phải. lines=True (biểu đồ đường): mẫu gồm đoạn nét + ký hiệu điểm."""
    x = right
    for name in reversed(names):
        text = labels.get(name, name)
        if lines:
            x -= 32 + 6.2 * len(text)
            canvas.create_line(x, top - 15, x + 24, top - 15, fill=colors[name], width=2, dash=DASHES.get(name))
            _marker(canvas, x + 12, top - 15, MARKERS.get(name, "o"), colors[name])
            canvas.create_text(x + 28, top - 15, text=text, anchor="w", font=FONT_SMALL, fill=FG)
        else:
            x -= 18 + 6.2 * len(text)
            canvas.create_rectangle(x, top - 20, x + 10, top - 10, fill=colors[name], outline="")
            canvas.create_text(x + 14, top - 15, text=text, anchor="w", font=FONT_SMALL, fill=FG)


def _marker(canvas, x, y, kind, color, r=4):
    """Vẽ ký hiệu điểm tại (x, y): "o" vòng tròn rỗng, "+" dấu cộng, "x" dấu nhân.
    Vòng tròn để rỗng (nền trắng) và hai dấu kia là nét mảnh nên khi các điểm trùng nhau vẫn thấy cả ba."""
    if kind == "+":
        canvas.create_line(x - r - 1, y, x + r + 2, y, fill=color, width=2)
        canvas.create_line(x, y - r - 1, x, y + r + 2, fill=color, width=2)
    elif kind == "x":
        canvas.create_line(x - r, y - r, x + r + 1, y + r + 1, fill=color, width=2)
        canvas.create_line(x - r, y + r, x + r + 1, y - r - 1, fill=color, width=2)
    else:
        canvas.create_oval(x - r, y - r, x + r, y + r, fill="white", outline=color, width=2)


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


def draw_bar_chart(canvas, labels, series, colors=COLORS, title="", y_label="", log_scale=False, names=LABELS,
                   highlight=None):
    """Cột nhóm. series: {tên_chuỗi: [giá trị theo từng nhãn (None = bỏ qua)]}.

    Nhãn nhóm có thể nhiều dòng ("N=50k\\nM=1.6M"), mỗi dòng được cắt cho vừa bề rộng nhóm.
    highlight: chỉ số nhóm được tô nền nhạt (nhóm đang xem). Giá trị trên đầu cột chỉ in khi cột đủ rộng.
    """
    box = _frame(canvas, title, "", y_label)
    left, top, right, bottom = box
    vals = [v for s in series.values() for v in s if v is not None and (v > 0 or not log_scale)]
    if not vals or not labels:
        canvas.create_text((left + right) / 2, (top + bottom) / 2, text="(chưa có dữ liệu)", font=FONT, fill="#888")
        return
    gw = (right - left) / len(labels)
    if highlight is not None and 0 <= highlight < len(labels):   # vẽ trước lưới để nằm dưới lưới, cột và chữ
        canvas.create_rectangle(left + gw * highlight + 1, top - 4, left + gw * (highlight + 1) - 1, bottom + 30,
                                fill="#e8f0fc", outline="#9bb8e8")
    ymax = max(vals) * 1.08
    ymin = min(vals) / 1.5 if log_scale else 0.0
    f = _y_axis(canvas, box, ymin, ymax, log_scale)
    keys = list(series)
    bw = min(34, gw * 0.8 / max(len(keys), 1))
    measure = _text_width(canvas)
    for i, lab in enumerate(labels):
        cx = left + gw * (i + 0.5)
        for j, k in enumerate(keys):
            v = series[k][i] if i < len(series[k]) else None
            if v is None or (log_scale and v <= 0):
                continue
            x0 = cx + (j - len(keys) / 2) * bw
            y = bottom - max(0.0, min(1.0, f(v))) * (bottom - top)
            canvas.create_rectangle(x0, y, x0 + bw - 1, bottom, fill=colors.get(k, "#888"), outline="")
            if measure(fmt_num(v)) <= bw + 4:                    # giá trị trên đầu cột (khi đủ chỗ)
                canvas.create_text(x0 + (bw - 1) / 2, y - 7, text=fmt_num(v), font=FONT_SMALL, fill=FG)
        lines = [ln[:max(6, int(gw / 6))] for ln in str(lab).split("\n")]
        canvas.create_text(cx, bottom + 8 + 6 * len(lines), text="\n".join(lines), font=FONT_SMALL, fill=FG,
                           justify="center")
    _legend(canvas, keys, colors, names, right, top)


def draw_line_chart(canvas, xs, series, colors=COLORS, title="", x_label="", y_label="", log_x=False, log_y=False, names=LABELS):
    """Đường có điểm đánh dấu. xs: danh sách x; series: {tên: [y theo từng x (None = bỏ qua)]}.
    Mỗi chuỗi có ký hiệu điểm (MARKERS) và kiểu nét (DASHES) riêng để đường bị đè vẫn nhận ra được."""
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
            canvas.create_line(*[c for p in pts for c in p], fill=colors.get(k, "#888"), width=2, dash=DASHES.get(k))
        for px, py in pts:
            _marker(canvas, px, py, MARKERS.get(k, "o"), colors.get(k, "#888"))
    _legend(canvas, list(series), colors, names, right, top, lines=True)


def draw_histogram(canvas, labels, counts, title="", color="#6a8caf", y_label="số lượng", full_labels=None):
    """Histogram: mỗi nhãn một cột, chiều cao tỉ lệ với số lượng.

    Các cột có thể ứng với các khoảng rộng hẹp khác nhau (khoảng chia thích ứng, xem print_hist
    trong tools/graphlib/graph_stats.c), nên nhãn quan trọng:
      - nhãn dưới trục đặt một hàng nếu vừa, không vừa thì hai hàng so le; nhãn nào vẫn đè lên
        nhãn đã đặt thì bỏ (luôn ưu tiên nhãn cột cuối);
      - số đếm trên đỉnh cột: in ở mọi cột nếu tất cả vừa bề rộng cột, nếu không chỉ in ở cột cao
        nhất (làm mốc để ước lượng các cột khác);
      - rê chuột lên một cột: hiện khoảng (lấy từ full_labels nếu có), số lượng và phần trăm.
    Cột có nhãn bắt đầu bằng "<", ">" hoặc "≥" (gộp phần đuôi) tô nhạt hơn.
    """
    if not counts or max(counts) == 0:
        left, top, right, bottom = _frame(canvas, title, "", "", margin={"left": 8, "right": 8, "top": 40, "bottom": 22})
        canvas.create_text((left + right) / 2, (top + bottom) / 2, text="(chưa có dữ liệu)", font=FONT, fill="#888")
        canvas._hist = None
        return
    full_labels = list(full_labels) if full_labels else list(labels)
    nz = [i for i, c in enumerate(counts) if c > 0]            # chỉ vẽ từ cột có dữ liệu đầu tiên tới cuối cùng
    labels = [str(s) for s in labels[nz[0]:nz[-1] + 1]]
    full_labels = [str(s) for s in full_labels[nz[0]:nz[-1] + 1]]
    counts = counts[nz[0]:nz[-1] + 1]

    # Bước 1: xếp nhãn trước (cần biết một hay hai hàng để chừa lề dưới).
    measure = _text_width(canvas)
    w, _ = _size(canvas)
    left, right = 8, w - 8
    gw = (right - left) / len(counts)
    centers = [left + gw * (i + 0.5) for i in range(len(counts))]
    order = [len(counts) - 1] + list(range(len(counts) - 1))   # nhãn cột cuối được ưu tiên
    for rows in (1, 2):
        placed = [[] for _ in range(rows)]                     # các đoạn [x_trái, x_phải] đã có nhãn, theo hàng
        put = []                                               # (chỉ số cột, hàng, x tâm nhãn)
        for i in order:
            half = measure(labels[i]) / 2
            x = min(max(centers[i], left + half), right - half)  # giữ nhãn nằm trong canvas ở hai mép
            for r in range(rows):
                if not any(x - half < b + 6 and x + half > a - 6 for a, b in placed[r]):
                    placed[r].append((x - half, x + half))
                    put.append((i, r, x))
                    break
        if len(put) == len(counts):
            break

    # Bước 2: khung, cột, số đếm.
    left, top, right, bottom = _frame(canvas, title, "", "",
                                      margin={"left": 8, "right": 8, "top": 40, "bottom": 22 + 12 * (rows - 1)})
    cmax, total = max(counts), sum(counts)
    all_counts = all(measure(fmt_num(c)) + 2 <= gw for c in counts if c > 0)
    canvas.create_line(left, bottom, right, bottom, fill=FG)
    pad = 2 if gw >= 8 else 0.5
    for i, c in enumerate(counts):
        h = (bottom - top) * (c / cmax)
        tail = labels[i][:1] in "<>≥"                         # cột gộp phần đuôi
        canvas.create_rectangle(left + gw * i + pad, bottom - h, left + gw * (i + 1) - pad, bottom,
                                fill=_lighter(color) if tail else color, outline="")
        if c > 0 and (all_counts or c == cmax):
            half = measure(fmt_num(c)) / 2
            canvas.create_text(min(max(centers[i], left + half), right - half), bottom - h - 7, text=fmt_num(c),
                               font=FONT_SMALL, fill=FG)

    # Bước 3: nhãn dưới trục (vạch nhỏ nối nhãn hàng dưới với cột).
    for i, r, x in put:
        canvas.create_line(centers[i], bottom, centers[i], bottom + 3 + 12 * r, fill=FG if r == 0 else "#999")
        canvas.create_text(x, bottom + 11 + 12 * r, text=labels[i], font=FONT_SMALL, fill=FG)

    # Bước 4: chú giải khi rê chuột (gắn sự kiện một lần, dữ liệu lấy từ canvas._hist mỗi lần vẽ lại).
    canvas._hist = (left, top, right, bottom, gw, full_labels, counts, total)
    if not getattr(canvas, "_hist_bound", False):
        canvas.bind("<Motion>", lambda e: _hist_tip(canvas, e.x, e.y))
        canvas.bind("<Leave>", lambda e: canvas.delete("tip"))
        canvas._hist_bound = True


def _hist_tip(canvas, x, y):
    """Hiện ô chú giải của cột dưới con trỏ: "khoảng: số lượng (phần trăm)"."""
    canvas.delete("tip")
    data = getattr(canvas, "_hist", None)
    if not data:
        return
    left, top, right, bottom, gw, full_labels, counts, total = data
    i = int((x - left) // gw)
    if not (0 <= i < len(counts)) or not (top - 20 <= y <= bottom + 30):
        return
    text = f"{full_labels[i]}: {counts[i]:,} ({100 * counts[i] / total:.1f}%)".replace(",", "\u00a0")
    tw = _text_width(canvas)(text) + 10
    tx = min(max(x - tw / 2, 2), _size(canvas)[0] - tw - 2)
    canvas.create_rectangle(tx, top - 14, tx + tw, top + 2, fill="#fffbe0", outline="#999", tags="tip")
    canvas.create_text(tx + 5, top - 6, text=text, anchor="w", font=FONT_SMALL, fill=FG, tags="tip")


def compact_label(label):
    """Rút gọn số lớn trong nhãn khoảng của histogram để vừa bề ngang cột.

    "10000-19999" -> "10k-20k" (cận trên + 1 cho tròn), ">89999" -> "≥90k", "<1920" giữ nguyên
    (số < 10000 không đổi). Nếu hai đầu khoảng rút gọn trùng nhau thì tăng số chữ số có nghĩa.
    """
    def short(v, digits):
        if v < 10000:
            return str(v)
        for unit, div in (("T", 10 ** 12), ("G", 10 ** 9), ("M", 10 ** 6), ("k", 10 ** 3)):
            if v >= div:
                return f"{v / div:.{digits}g}{unit}"

    if label[:1] in "<>":
        v = int(label[1:])
        if v < 10000:
            return label
        return ("<" + short(v, 3)) if label[0] == "<" else ("≥" + short(v + 1, 3))
    if "-" in label:
        lo, hi = (int(x) for x in label.split("-"))
        if hi < 10000:
            return label
        for digits in range(3, 13):
            a, b = short(lo, digits), short(hi + 1, digits)
            if a != b:
                return f"{a}-{b}"
        return label
    return short(int(label), 3) if label.isdigit() else label


def _text_width(canvas):
    """Hàm đo bề rộng (pixel) của chuỗi theo FONT_SMALL (đối tượng phông được tạo một lần cho mỗi canvas)."""
    f = getattr(canvas, "_small_font", None)
    if f is None:
        import tkinter.font as tkfont
        f = canvas._small_font = tkfont.Font(root=canvas, font=FONT_SMALL)
    return f.measure


def _lighter(color):
    """Màu nhạt hơn (trộn 50% với trắng), dạng '#rrggbb'."""
    r, g, b = (int(color[k:k + 2], 16) for k in (1, 3, 5))
    return "#%02x%02x%02x" % ((r + 255) // 2, (g + 255) // 2, (b + 255) // 2)
