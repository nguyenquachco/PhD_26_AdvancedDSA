"""
trace_to_tikz.py — Chuyển kết quả `bin/trace` thành các hình TikZ cho báo cáo LaTeX.

Mỗi "bước" (một ảnh chụp snapshot sau mỗi insert / decrease-key / extract-min) sinh ra một file
report/figures/<prefix>_step<k>.tex chứa một tikzpicture gồm:
  TRÁI : đồ thị. Đỉnh trắng = chưa gặp, vàng = đang trong heap, xanh lá = đã chốt; mỗi đỉnh ghi
         tên và khoảng cách tạm d; cạnh thuộc cây đường đi ngắn nhất tô xanh đậm; cạnh vừa xét
         trong bước này tô cam.
  PHẢI : heap. Binary Heap vẽ thành cây nhị phân kèm dòng mảng bên dưới; Fibonacci Heap vẽ danh
         sách gốc nằm ngang, mỗi gốc là một cây; nút bị đánh dấu (mark) tô xám, nút min có viền đôi.
TẠI SAO sinh tự động: hình khớp chính xác với hoạt động của chương trình, không sai sót do vẽ tay.

CÁCH CHẠY (từ thư mục gốc dự án):
  # tự chạy bin/trace rồi vẽ mọi bước
  python gui/report_export/trace_to_tikz.py --graph data/small/giao_trinh.txt --heap fh --prefix gt_fh
  # chỉ vẽ một số bước
  python gui/report_export/trace_to_tikz.py --graph data/small/giao_trinh.txt --heap bh --prefix gt_bh --steps 3,6,9
  # dùng file trace có sẵn (đã lưu bằng: bin/trace ... > trace.jsonl)
  python gui/report_export/trace_to_tikz.py --graph G.txt --trace trace.jsonl --prefix demo
Các file dùng style trong report/figures/styles.tex (script tự ghi file này). Chỉ dùng thư viện chuẩn.
"""

import argparse
import json
import math
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]      # thư mục gốc dự án (file này ở gui/report_export/)
EXE = ROOT / "bin" / ("trace.exe" if sys.platform == "win32" else "trace")

GRAPH_W, GRAPH_H = 6.0, 3.6        # khung vẽ đồ thị (cm)
HEAP_X0 = GRAPH_W + 1.6            # lề trái của phần heap (cm)

STYLES = r"""% Các style dùng chung cho hình sinh bởi gui/report_export/trace_to_tikz.py
\tikzset{
  dinh/.style={circle,draw,minimum size=6.5mm,inner sep=0pt,font=\small,fill=white},
  dinhheap/.style={dinh,fill=yellow!45},
  dinhchot/.style={dinh,fill=green!35},
  canh/.style={gray!70},
  canhcay/.style={very thick,blue!70!black},
  canhxet/.style={very thick,orange},
  hnut/.style={circle,draw,minimum size=6.5mm,inner sep=0pt,font=\scriptsize,fill=white},
  hnutmark/.style={hnut,fill=gray!45},
  hnutsel/.style={hnut,fill=yellow!55},
  harrsel/.style={harr,fill=yellow!55},
  hmin/.style={hnut,double,double distance=0.6pt},
  hminmark/.style={hmin,fill=gray!45},
  harr/.style={rectangle,draw,minimum height=5mm,minimum width=8.5mm,inner sep=1pt,font=\scriptsize},
  hcanh/.style={black!60},
  nhan/.style={font=\tiny,inner sep=1pt},
}
"""


def tex_escape(s):
    for a, b in (("\\", "\\textbackslash{}"), ("_", "\\_"), ("&", "\\&"), ("%", "\\%"), ("#", "\\#"), ("$", "\\$")):
        s = s.replace(a, b)
    return s


def read_graph(path):
    """Đọc file định dạng chuẩn: trả về (n, edges[(u,v,w)], names, coords)."""
    with open(path, encoding="utf-8") as f:
        n, m = map(int, f.readline().split())
        edges = []
        for _ in range(m):
            u, v, w = f.readline().split()
            edges.append((int(u), int(v), int(w)))
        names, coords = [], []
        for _ in range(n):
            parts = f.readline().split()
            names.append(parts[1])
            coords.append((float(parts[2]), float(parts[3])))
    return n, edges, names, coords


def read_trace(path_or_none, graph_path, heap, source):
    """Đọc trace từ file, hoặc tự chạy `bin/trace`. Trả về danh sách sự kiện (dict)."""
    if path_or_none:
        text = Path(path_or_none).read_text(encoding="utf-8")
    else:
        cmd = [str(EXE), "--input", str(graph_path), "--heap", heap, "--source", str(source)]
        text = subprocess.run(cmd, capture_output=True, text=True, encoding="utf-8", check=True).stdout
    return [json.loads(line) for line in text.splitlines() if line.startswith("{")]


def split_steps(events):
    """Gom sự kiện thành các bước: mỗi bước kết thúc ở một snapshot.
    Trả về danh sách (snapshot, scan_cuoi, danh_sach_su_kien_trong_buoc)."""
    steps, buf, last_scan = [], [], None
    for ev in events:
        if ev["ev"] == "snapshot":
            steps.append((ev, last_scan, buf))
            buf, last_scan = [], None
        else:
            buf.append(ev)
            if ev["ev"] == "scan":
                last_scan = (ev["u"], ev["v"])
    return steps


def layout_graph(coords):
    """Co giãn tọa độ đồ thị vào khung GRAPH_W x GRAPH_H (giữ tỉ lệ, trục y hướng lên như TikZ)."""
    xs, ys = [c[0] for c in coords], [c[1] for c in coords]
    dx, dy = max(xs) - min(xs), max(ys) - min(ys)
    n = len(coords)
    if dx < 1e-9 and dy < 1e-9:                         # mọi tọa độ trùng nhau: xếp trên vòng tròn
        return [(GRAPH_W / 2 + 1.6 * math.cos(2 * math.pi * i / n), GRAPH_H / 2 + 1.6 * math.sin(2 * math.pi * i / n)) for i in range(n)]
    scale = min(GRAPH_W / dx if dx > 1e-9 else 1e9, GRAPH_H / dy if dy > 1e-9 else 1e9)
    return [((x - min(xs)) * scale + (GRAPH_W - dx * scale) / 2, (y - min(ys)) * scale + (GRAPH_H - dy * scale) / 2) for x, y in coords]


def draw_graph(n, edges, names, pos, snap, scan):
    """Phần TikZ của đồ thị ở trạng thái `snap`; scan = (u, v) cạnh vừa xét hoặc None.
    Thứ tự: khai báo tọa độ, vẽ cạnh, rồi vẽ đỉnh đè lên cạnh."""
    dist, prev, state = snap["dist"], snap["prev"], snap["state"]
    out = [f"\\coordinate (c{i}) at ({pos[i][0]:.2f},{pos[i][1]:.2f});" for i in range(n)]
    for u, v, w in edges:
        style = "canh"
        if prev[v] == u or prev[u] == v:
            style = "canhcay"                                  # cạnh thuộc cây đường đi ngắn nhất
        if scan and {scan[0], scan[1]} == {u, v}:
            style = "canhxet"                                  # cạnh vừa xét trong bước này
        out.append(f"\\draw[{style}] (c{u}) -- (c{v}) node[midway,fill=white,inner sep=0.5pt,font=\\tiny]{{{w}}};")
    for i in range(n):
        st = ["dinh", "dinhheap", "dinhchot"][state[i]]
        d = "\\infty" if dist[i] is None else str(dist[i])
        out.append(f"\\node[{st},label={{[nhan,text=blue!50!black]above right:$d{{=}}{d}$}}] at (c{i}) {{{tex_escape(names[i])}}};")
    return out


def heap_bh(heap, names):
    """Vẽ Binary Heap: cây nhị phân + dòng mảng. Trả về danh sách dòng TikZ."""
    items = heap["items"]
    out = []
    if not items:
        return ["\\node[font=\\small\\itshape] at (%.2f,%.2f) {(heap rỗng)};" % (HEAP_X0 + 1.5, GRAPH_H - 0.3)]
    levels = int(math.floor(math.log2(len(items)))) + 1
    width = max(2 ** (levels - 1) * 0.95, 2.0)
    top = GRAPH_H - 0.2
    pos = []
    for i in range(len(items)):
        lv = int(math.floor(math.log2(i + 1)))
        j = i - (2 ** lv - 1)
        pos.append((HEAP_X0 + (j + 0.5) * width / (2 ** lv), top - lv * 0.95))
    for i in range(1, len(items)):
        p = (i - 1) // 2
        out.append(f"\\draw[hcanh] ({pos[p][0]:.2f},{pos[p][1]:.2f}) -- ({pos[i][0]:.2f},{pos[i][1]:.2f});")
    for i, (v, key) in enumerate(items):
        out.append(f"\\node[hnut,label={{[nhan]right:{key}}}] at ({pos[i][0]:.2f},{pos[i][1]:.2f}) {{{tex_escape(names[v])}}};")
    y_arr = top - levels * 0.95 - 0.1
    for i, (v, key) in enumerate(items):
        out.append(f"\\node[harr] at ({HEAP_X0 + i * 0.9:.2f},{y_arr:.2f}) {{{tex_escape(names[v])}:{key}}};")
    out.append(f"\\node[font=\\tiny,anchor=east] at ({HEAP_X0 - 0.55:.2f},{y_arr:.2f}) {{mảng}};")
    return out


def heap_fib(heap, names):
    """Vẽ Fibonacci Heap: danh sách gốc nằm ngang, mỗi gốc là một cây (con xếp ngay dưới cha)."""
    roots = heap["roots"]
    if not roots:
        return ["\\node[font=\\small\\itshape] at (%.2f,%.2f) {(heap rỗng)};" % (HEAP_X0 + 1.5, GRAPH_H - 0.3)]
    top, unit = GRAPH_H - 0.5, 0.95          # tọa độ y của hàng gốc; 1 "đơn vị bề rộng" = 0,95 cm
    nodes, edges = [], []                    # nodes: (cây, x, y); edges: (chỉ số cha, chỉ số con)

    def width(t):
        """Bề rộng của một cây = tổng bề rộng các cây con (lá = 1)."""
        return max(1, sum(width(c) for c in t["children"]))

    def place(t, left, depth, parent):
        """Đặt cây t vào khoảng [left, left + width(t)] (đơn vị); trả về bề rộng đã dùng."""
        w = width(t)
        idx = len(nodes)
        nodes.append((t, HEAP_X0 + (left + w / 2) * unit, top - depth * 0.95))
        if parent is not None:
            edges.append((parent, idx))
        cursor = left
        for c in t["children"]:
            cursor += place(c, cursor, depth + 1, idx)
        return w

    cursor, root_nodes = 0.0, []
    for r in roots:                          # các gốc đặt lần lượt từ trái sang phải, cách nhau 0,5 đơn vị
        root_nodes.append(len(nodes))
        cursor += place(r, cursor, 0, None) + 0.5

    out = []
    for p, c in edges:
        out.append(f"\\draw[hcanh] ({nodes[p][1]:.2f},{nodes[p][2]:.2f}) -- ({nodes[c][1]:.2f},{nodes[c][2]:.2f});")
    for t, x, y in nodes:
        is_min = t["v"] == heap["min"]
        style = ("hminmark" if t["mark"] else "hmin") if is_min else ("hnutmark" if t["mark"] else "hnut")
        out.append(f"\\node[{style},label={{[nhan]right:{t['key']}}}] at ({x:.2f},{y:.2f}) {{{tex_escape(names[t['v']])}}};")
    for i in root_nodes:                     # mũi tên "min" phía trên gốc có khóa nhỏ nhất
        t, x, y = nodes[i]
        if t["v"] == heap["min"]:
            out.append(f"\\draw[->,thick] ({x:.2f},{y + 0.75:.2f}) -- ({x:.2f},{y + 0.32:.2f}) node[pos=0,above,font=\\scriptsize]{{min}};")
    return out


def figure_tex(step_no, n, edges, names, pos, snap, scan, heap_kind, with_graph=True):
    lines = ["% Sinh tự động bởi gui/report_export/trace_to_tikz.py — không sửa tay", "\\begin{tikzpicture}[x=1cm,y=1cm]"]
    if with_graph:
        lines += ["  " + l for l in draw_graph(n, edges, names, pos, snap, scan)]
    if heap_kind is not None:                      # heap_kind = None: chỉ vẽ đồ thị (dùng ở Chương 1, chưa nói tới heap)
        lines += ["  " + l for l in (heap_bh(snap["heap"], names) if heap_kind == "binary" else heap_fib(snap["heap"], names))]
    lines.append("\\end{tikzpicture}")
    return "\n".join(lines) + "\n"


def main():
    for s in (sys.stdout, sys.stderr):
        try:
            s.reconfigure(encoding="utf-8", errors="replace")
        except AttributeError:
            pass
    ap = argparse.ArgumentParser(description="Sinh hình TikZ từ trace của bin/trace")
    ap.add_argument("--graph", required=True, help="file đồ thị định dạng chuẩn")
    ap.add_argument("--trace", help="file trace JSON (nếu bỏ qua, tự chạy bin/trace)")
    ap.add_argument("--heap", default="fh", choices=["bh", "fh", "fhp"])
    ap.add_argument("--source", type=int, default=0)
    ap.add_argument("--prefix", required=True, help="tiền tố tên file đầu ra")
    ap.add_argument("--steps", default="", help="danh sách bước cần vẽ, ví dụ 1,3,5 (mặc định: tất cả)")
    ap.add_argument("--out-dir", default=str(ROOT / "report" / "figures"))
    ap.add_argument("--no-heap", action="store_true", help="chỉ vẽ đồ thị, không vẽ heap")
    ap.add_argument("--no-graph", action="store_true", help="chỉ vẽ heap (căn lề trái), không vẽ đồ thị")
    args = ap.parse_args()

    global HEAP_X0
    if args.no_graph:
        HEAP_X0 = 0.0                              # heap vẽ từ lề trái khi không có đồ thị
    graph_path = Path(args.graph)
    n, edges, names, coords = read_graph(graph_path)
    events = read_trace(args.trace, graph_path, args.heap, args.source)
    steps = split_steps(events)
    out_dir = Path(args.out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)
    (out_dir / "styles.tex").write_text(STYLES, encoding="utf-8", newline="\n")
    wanted = {int(s) for s in args.steps.split(",") if s} or set(range(1, len(steps) + 1))
    pos = layout_graph(coords)
    written = []
    for k, (snap, scan, _evs) in enumerate(steps, start=1):
        if k not in wanted:
            continue
        path = out_dir / f"{args.prefix}_step{k}.tex"
        path.write_text(figure_tex(k, n, edges, names, pos, snap, scan, None if args.no_heap else snap["heap"]["type"], with_graph=not args.no_graph), encoding="utf-8", newline="\n")
        written.append(path.name)
    print(f"Tong so buoc: {len(steps)}; da ghi {len(written)} file vao {out_dir}: {', '.join(written[:6])}{' ...' if len(written) > 6 else ''}")


if __name__ == "__main__":
    main()
