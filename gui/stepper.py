"""
stepper.py — Dựng danh sách "khung" (frame) cho Tab 1 từ đầu ra chi tiết của `bin/trace --detail 1`.

HAI MỨC BƯỚC
  - BƯỚC LỚN (mức Dijkstra): khởi tạo; extract-min (chốt một đỉnh); xét một cạnh (có thể kéo theo
    insert hoặc decrease-key); kết thúc.
  - BƯỚC NHỎ (mức cấu trúc dữ liệu): từng việc bên trong một thao tác heap — đặt vào ô cuối, đổi
    chỗ, đưa con lên danh sách gốc, gỡ nút min, ghép cây, gán khóa mới, cắt, đánh dấu, cắt dây chuyền...
Mỗi khung là MỘT bước nhỏ, gồm: ảnh chụp heap + dist/prev/state ngay sau việc đó (do chương trình C
chụp), các dòng mô tả (mỗi dòng có một mức thụt lề), và tập các nút cần tô sáng.

Mức của dòng mô tả (dùng để chọn phông chữ, màu, thụt lề trong ô lịch sử):
  1   = thao tác Dijkstra (bước lớn);
  2   = một việc của heap trong thao tác đó (bước nhỏ);
  3   = việc con bên trong một việc nhiều bước (ví dụ từng lần đổi chỗ của sift-up, từng lần cắt
        trong cắt dây chuyền, từng lần ghép cây khi gom cây);
  "r" = kết quả quay về Dijkstra (ví dụ "chốt đỉnh u").

Module này CHỈ xử lý dữ liệu (không vẽ), để có thể kiểm tra riêng:
    python gui/stepper.py data/small/cascade_demo.txt fh
"""

import copy

# Các sự kiện bên trong heap (mỗi sự kiện được chương trình C chụp ảnh ngay sau đó: dòng "micro").
HOOK_EVENTS = {"place", "root", "key", "swap", "promote", "remove", "link", "cut", "cascade", "mark"}


# --------------------------------------------------------------------------------------------- heap
def normalize_heap(h):
    """Đổi heap trong JSON thành dạng dùng chung cho cả module:
      Binary : {"type": "binary", "items": [(v, key), ...]}               (thứ tự = các ô a[0], a[1], ...)
      Fib    : {"type": "fib", "min": v hoặc None, "nodes": {v: (key, parent, mark)}}
    Chấp nhận cả dạng lồng cây (đầu ra không --detail) để module dùng được với mọi đầu ra."""
    if h["type"] == "binary":
        return {"type": "binary", "items": [(v, k) for v, k in h["items"]]}
    nodes = {}
    if "nodes" in h:                                   # dạng phẳng (--detail 1)
        for v, k, p, m in h["nodes"]:
            nodes[v] = (k, p, m)
    else:                                              # dạng lồng cây
        def walk(t, parent):
            nodes[t["v"]] = (t["key"], parent, t["mark"])
            for c in t["children"]:
                walk(c, t["v"])
        for r in h["roots"]:
            walk(r, -1)
    mn = h.get("min")
    return {"type": "fib", "min": None if mn is None or mn < 0 else mn, "nodes": nodes}


def empty_heap(kind):
    return {"type": "binary", "items": []} if kind == "bh" else {"type": "fib", "min": None, "nodes": {}}


def heap_size(h):
    return len(h["items"]) if h["type"] == "binary" else len(h["nodes"])


def heap_key(h, v):
    if h["type"] == "binary":
        return next(k for x, k in h["items"] if x == v)
    return h["nodes"][v][0]


def heap_min(h):
    """Đỉnh min (None nếu rỗng hoặc chưa xác định)."""
    if h["type"] == "binary":
        return h["items"][0][0] if h["items"] else None
    return h["min"]


def bh_index(h, v):
    return next(i for i, (x, _) in enumerate(h["items"]) if x == v)


def fib_parent(h, v):
    return h["nodes"][v][1]


def fib_degree(h, v):
    return sum(1 for _, (_, p, _) in h["nodes"].items() if p == v)


# --------------------------------------------------------------------------------------------- dựng khung
class FrameBuilder:
    """Đọc lần lượt các sự kiện của trace và dựng self.frames, self.bigs.

    Mỗi khung (dict):
      snap    : {"heap", "dist", "prev", "state"} ngay sau bước này
      big     : số thứ tự bước lớn (0 = trạng thái ban đầu);   sub : số thứ tự bước nhỏ trong bước lớn
      label   : "Bước 7" (khung đầu của bước lớn) hoặc "7.3"
      lines   : [(mức, nội dung), ...]
      ev      : loại sự kiện của khung (để tìm nhanh, ví dụ "cascade")
      focus   : nút đang được thao tác;   new : nút/kết quả mới (nhấp nháy);   keychg : nút vừa đổi khóa
      removed : nút vừa rời heap;   next : nút sẽ được thao tác ở bước nhỏ kế tiếp (nhấp nháy)
      minchg  : True nếu min vừa đổi;   edge : cạnh đang xét (u, v) hoặc None;   gchg : đỉnh vừa đổi d/trạng thái
      counts  : số thao tác đã làm tính tới khung này;   path : đường đi tới đích (chỉ ở khung cuối)
    Mỗi bước lớn (dict): title, first, last (chỉ số khung đầu, cuối).
    """

    def __init__(self, events, names, kind):
        self.nm = names
        self.kind = kind
        self.n = len(names)
        self.frames, self.bigs = [], []
        self.cur = {"heap": empty_heap(kind), "dist": [None] * self.n, "prev": [-1] * self.n, "state": [0] * self.n}
        self.big = None            # bước lớn đang mở
        self.op = None             # thao tác heap đang chạy
        self.pending = None        # sự kiện heap đang chờ ảnh chụp "micro" của nó
        self.edge = None           # cạnh của bước lớn đang mở
        self.counts = {k: 0 for k in ("insert", "extract", "decrease", "swap", "promote", "link", "cut", "cascade", "mark")}
        self.source = 0
        self.final = None
        self._start()
        for ev in events:
            self._feed(ev)
        self._close_big()
        self._post()

    # -------------------------------------------------------------- tiện ích
    def N(self, v):
        return self.nm[v]

    def _new_frame(self, lines, ev, snap=None, **fx):
        b = self.bigs[-1]
        sub = len(self.frames) - b["first"]
        f = {"snap": snap or self.cur, "big": len(self.bigs) - 1, "sub": sub,
             "label": f"Bước {len(self.bigs) - 1}" if sub == 0 else f"{len(self.bigs) - 1}.{sub}",
             "lines": lines, "ev": ev, "focus": set(), "new": set(), "keychg": set(), "removed": set(),
             "next": set(), "minchg": False, "edge": self.edge, "gchg": set(), "path": None}
        for k, v in fx.items():
            f[k] = v
        prev = self.frames[-1]["snap"] if self.frames else None
        if prev is not None:                                   # đỉnh vừa đổi d hoặc trạng thái (nhấp nháy trên đồ thị)
            f["gchg"] = {v for v in range(self.n)
                         if prev["dist"][v] != f["snap"]["dist"][v] or prev["state"][v] != f["snap"]["state"][v]}
        f["counts"] = dict(self.counts)
        self.frames.append(f)
        return f

    def _open_big(self, title, edge=None):
        self._close_big()
        self.edge = edge
        self.bigs.append({"title": title, "first": len(self.frames), "last": len(self.frames)})
        self.big = self.bigs[-1]

    def _close_big(self):
        if self.big is not None:
            self.big["last"] = len(self.frames) - 1
            self.big = None
            self.edge = None

    def _start(self):
        self.bigs.append({"title": "Trạng thái ban đầu", "first": 0, "last": 0})
        self._new_frame([(1, "Trạng thái ban đầu: chưa có đỉnh nào được xét, heap rỗng.")], "start")
        self.big = None

    # -------------------------------------------------------------- đọc sự kiện
    def _feed(self, ev):
        t = ev["ev"]
        if t == "init":
            self.source = ev["source"]
        elif t == "scan":
            self._scan(ev)
        elif t == "op":
            self._op(ev)
        elif t in HOOK_EVENTS:
            self.pending = ev
            if t in self.counts:
                self.counts[t] += 1
        elif t == "micro":
            self._micro(ev)
        elif t == "snapshot":
            self._end_op(ev)
        elif t == "done":
            self._done(ev)
        # các dòng "insert"/"decrease"/"extract" (in SAU thao tác) không cần: đã có dòng "op" in TRƯỚC thao tác

    def _snap(self, ev):
        return {"heap": normalize_heap(ev["heap"]), "dist": ev["dist"], "prev": ev["prev"], "state": ev["state"]}

    def _scan(self, ev):
        N, u, v, w = self.N, ev["u"], ev["v"], ev["w"]
        old = "∞" if ev["old"] is None else ev["old"]
        res = ev["result"]
        if res == "skip_done":
            title = f"Xét cạnh {N(u)}–{N(v)} (w = {w}): {N(v)} đã chốt → bỏ qua"
        elif res == "no_improve":
            title = f"Xét cạnh {N(u)}–{N(v)} (w = {w}): d[{N(u)}] + {w} = {ev['new']} ≥ d[{N(v)}] = {old} → không cải thiện, bỏ qua"
        elif res == "insert":
            title = (f"Xét cạnh {N(u)}–{N(v)} (w = {w}): d[{N(u)}] + {w} = {ev['new']} < d[{N(v)}] = ∞ → cập nhật "
                     f"d[{N(v)}] = {ev['new']}, prev[{N(v)}] = {N(u)}; {N(v)} chưa có trong heap → gọi insert({N(v)}, {ev['new']})")
        else:
            title = (f"Xét cạnh {N(u)}–{N(v)} (w = {w}): d[{N(u)}] + {w} = {ev['new']} < d[{N(v)}] = {old} → cập nhật "
                     f"d[{N(v)}] = {ev['new']}, prev[{N(v)}] = {N(u)}; {N(v)} đang trong heap → gọi decrease-key({N(v)}, {ev['new']})")
        self._open_big(title, edge=(u, v))
        self._new_frame([(1, title)], "scan")
        if res in ("skip_done", "no_improve"):
            self._close_big()

    def _op(self, ev):
        N, op = self.N, ev["op"]
        # extract-min luôn là một bước lớn riêng; insert/decrease-key thuộc bước "xét cạnh" đang mở,
        # trừ lần insert nguồn lúc khởi tạo (chưa có bước lớn nào mở).
        if op == "extract" or self.big is None:
            if op == "extract":
                title = (f"extract-min: lấy ra đỉnh có khoảng cách tạm thời nhỏ nhất trong heap — đỉnh {N(ev['v'])} "
                         f"(d = {ev['key']}) — và CHỐT khoảng cách của nó")
                self._open_big(title)
                self._new_frame([(1, title)], "op", next={ev["v"]})
            else:
                s = ev["v"]
                title = f"Khởi tạo: d[{N(s)}] = 0, mọi đỉnh khác d = ∞; đưa nguồn vào heap: insert({N(s)}, 0)"
                self._open_big(title)
                self._new_frame([(1, title)], "op")
        self.op = {"op": op, "v": ev["v"], "key": ev.get("key"), "old": ev.get("old"), "new": ev.get("new"),
                   "pre": self.cur, "events": [], "hdr": set()}

    def _header(self, name, text, lines):
        """Thêm dòng tiêu đề mức 2 cho một việc nhiều bước (chỉ một lần trong mỗi thao tác)."""
        if name not in self.op["hdr"]:
            self.op["hdr"].add(name)
            lines.append((2, text))

    def _micro(self, ev):
        e, self.pending = self.pending, None
        before, snap = self.cur["heap"], self._snap(ev)
        after = snap["heap"]
        lines, fx = (self._micro_bh if self.kind == "bh" else self._micro_fib)(e, before, after)
        self.op["events"].append(e)
        self.cur = snap
        self._new_frame(lines, e["ev"], snap=snap, **fx)

    # -------------------------------------------------------------- Binary Heap: từng bước nhỏ
    def _micro_bh(self, e, A, B):
        N, t, lines = self.N, e["ev"], []
        if t == "place":
            v, i = e["v"], e["i"]
            lines.append((2, f"Đặt ({N(v)}, khóa {heap_key(B, v)}) vào ô trống cuối mảng a[{i}] — vị trí duy nhất giữ cho "
                             f"cây luôn gần đầy đủ"))
            return lines, {"focus": {v}, "new": {v}}
        if t == "key":
            v = e["v"]
            lines.append((2, f"Tìm ô của {N(v)} qua pos[{N(v)}] = {bh_index(B, v)} (O(1)); gán khóa mới: "
                             f"{self.op['old']} → {self.op['new']}"))
            return lines, {"focus": {v}, "keychg": {v}}
        if t == "root":
            v, z = e["v"], e["taken"]
            lines.append((2, f"Lấy gốc a[0] = ({N(z)}, khóa {heap_key(A, z)}) ra khỏi heap"))
            lines.append((2, f"Đưa phần tử cuối ({N(v)}, khóa {heap_key(B, v)}) từ ô a[{len(B['items'])}] lên gốc a[0] "
                             f"để lấp chỗ trống (bỏ ô cuối không làm hỏng hình dạng cây)"))
            return lines, {"focus": {v}, "removed": {z}}
        # swap: tìm phần tử đi lên / đi xuống bằng cách so vị trí trước và sau
        a, b = e["a"], e["b"]
        ia, ib = bh_index(A, a), bh_index(A, b)
        up, down = (a, b) if bh_index(B, a) < ia else (b, a)          # up: phần tử đi lên một tầng
        i_up, i_down = bh_index(A, up), bh_index(A, down)            # ô cũ của hai phần tử
        if self.op["op"] == "extract":                                # sift-down: phần tử đang theo dõi là `down`
            self._header("sift", "Sift-down (đẩy xuống): so phần tử với con NHỎ HƠN trong hai con; lớn hơn con thì "
                                 "đổi chỗ, lặp lại", lines)
            kids = [c for c in (2 * i_down + 1, 2 * i_down + 2) if c < len(A["items"])]
            x, kx = down, heap_key(A, down)
            if len(kids) == 2:
                (l, kl), (r, kr) = A["items"][kids[0]], A["items"][kids[1]]
                lines.append((3, f"Hai con của {N(x)} (khóa {kx}): {N(l)} ({kl}) và {N(r)} ({kr}); con nhỏ hơn là "
                                 f"{N(up)} ({heap_key(A, up)}) < {kx} → đổi chỗ: {N(up)} lên ô {i_down}, {N(x)} xuống ô {i_up}"))
            else:
                lines.append((3, f"{N(x)} (khóa {kx}) chỉ có một con {N(up)} ({heap_key(A, up)}) < {kx} → đổi chỗ: "
                                 f"{N(up)} lên ô {i_down}, {N(x)} xuống ô {i_up}"))
        else:                                                         # sift-up: phần tử đang theo dõi là `up`
            self._header("sift", "Sift-up (đẩy lên): so phần tử với CHA; nhỏ hơn cha thì đổi chỗ, lặp lại", lines)
            lines.append((3, f"{N(up)} (khóa {heap_key(A, up)}) < cha {N(down)} (khóa {heap_key(A, down)}) → đổi chỗ: "
                             f"{N(up)} lên ô {i_down}, {N(down)} xuống ô {i_up}"))
        return lines, {"focus": {a, b}}

    # -------------------------------------------------------------- Fibonacci Heap: từng bước nhỏ
    def _micro_fib(self, e, A, B):
        N, t, lines = self.N, e["ev"], []
        if t == "promote":
            c, z = e["v"], e["from"]
            self._header("promote", f"Bước 1 của extract-min: đưa MỌI con của {N(z)} lên danh sách gốc ({N(z)} sắp bị "
                                    f"xóa nên các con của nó thành gốc):", lines)
            lines.append((3, f"Đưa {N(c)} (khóa {heap_key(B, c)}) — cùng cây con của nó — lên danh sách gốc; bỏ liên kết "
                             f"cha, xóa dấu"))
            return lines, {"focus": {c}}
        if t == "remove":
            z = e["v"]
            had_kids = any(x["ev"] == "promote" for x in self.op["events"])
            lines.append((2, f"Gỡ {N(z)} khỏi danh sách gốc: {N(z)} ra khỏi heap" + ("" if had_kids else f" ({N(z)} không có con)")))
            if heap_size(B) > 0:
                lines.append((3, "Lúc này chưa biết gốc nào nhỏ nhất: con trỏ min sẽ được tìm lại sau bước gom cây"))
            return lines, {"removed": {z}}
        if t == "link":
            x, y = e["parent"], e["child"]
            d = fib_degree(A, x)
            self._header("link", "Gom cây (consolidate): hễ có hai gốc CÙNG BẬC thì ghép — gốc có khóa lớn hơn thành con "
                                 "của gốc có khóa nhỏ hơn — cho tới khi mọi gốc có bậc khác nhau:", lines)
            lines.append((3, f"{N(x)} và {N(y)} cùng bậc {d}: khóa {N(x)} = {heap_key(A, x)} ≤ khóa {N(y)} = "
                             f"{heap_key(A, y)} → {N(y)} thành con của {N(x)} ({N(x)} lên bậc {d + 1})"))
            return lines, {"focus": {x, y}}
        if t == "key":
            v = e["v"]
            lines.append((2, f"Tìm nút của {N(v)} qua node_of[{N(v)}] (O(1)); gán khóa mới: {self.op['old']} → {self.op['new']}"))
            return lines, {"focus": {v}, "keychg": {v}}
        if t == "cut":
            v, p = e["v"], e["from"]
            lines.append((2, f"{N(v)} (khóa {heap_key(B, v)}) < cha {N(p)} (khóa {heap_key(B, p)}): vi phạm tính chất heap → "
                             f"CẮT {N(v)} khỏi {N(p)}, đưa {N(v)} (cùng cây con) lên danh sách gốc, xóa dấu của {N(v)}"))
            return lines, {"focus": {v}}
        start = next(x["from"] for x in self.op["events"] if x["ev"] == "cut")
        self._header("cascade", f"Cắt dây chuyền (cascading cut) bắt đầu từ {N(start)} — nút vừa mất một con:", lines)
        if t == "mark":
            y = e["v"]
            lines.append((3, f"{N(y)} chưa có dấu → ĐÁNH DẤU {N(y)} (ghi nhớ: {N(y)} đã mất 1 con) và dừng"))
            return lines, {"focus": {y}, "new": {y}}
        y, z = e["v"], e["from"]                                      # cascade
        lines.append((3, f"{N(y)} đã có dấu (đây là con thứ HAI {N(y)} mất) → CẮT {N(y)} khỏi cha {N(z)}, đưa lên danh "
                         f"sách gốc, xóa dấu; xét tiếp {N(z)} (vừa mất con {N(y)})"))
        return lines, {"focus": {y}}

    # -------------------------------------------------------------- kết thúc một thao tác heap
    def _end_op(self, ev):
        snap = self._snap(ev)
        op, N = self.op, self.N
        A, B = op["pre"]["heap"], snap["heap"]
        lines, fx = (self._end_bh if self.kind == "bh" else self._end_fib)(op, A, B, snap)
        self.counts[op["op"]] += 1
        m_old, m_new = heap_min(A), heap_min(B)
        fx["minchg"] = m_old != m_new and m_new is not None
        if op["op"] == "extract":
            z = op["v"]
            lines.append(("r", f"→ Dijkstra: chốt {N(z)} — d[{N(z)}] = {snap['dist'][z]} là độ dài đường đi ngắn nhất "
                               f"từ nguồn tới {N(z)}"))
        self.cur = snap
        self._new_frame(lines, "end", snap=snap, **fx)
        self.op = None

    def _end_bh(self, op, A, B, snap):
        N, lines, swaps = self.N, [], sum(1 for e in op["events"] if e["ev"] == "swap")
        lvl = 3 if swaps else 2
        if op["op"] == "extract":
            z = op["v"]
            if not B["items"]:
                lines.append((2, f"Lấy gốc a[0] = ({N(z)}, khóa {heap_key(A, z)}) ra khỏi heap — heap không còn phần tử nào"))
                return lines, {"removed": {z}}
            x = next(e["v"] for e in op["events"] if e["ev"] == "root")
            i = bh_index(B, x)
            kids = [c for c in (2 * i + 1, 2 * i + 2) if c < len(B["items"])]
            if not kids:
                lines.append((lvl, f"{N(x)} là lá (không có con) → dừng"))
            else:
                c, kc = min((B["items"][c] for c in kids), key=lambda it: it[1])
                lines.append((lvl, f"{N(x)} (khóa {heap_key(B, x)}) ≤ con nhỏ hơn {N(c)} (khóa {kc}) → đúng thứ tự, dừng"))
            m = heap_min(B)
            lines.append((2, f"Min mới ở gốc a[0]: {N(m)} (khóa {heap_key(B, m)})"))
            return lines, {"focus": {m}}
        v = op["v"]
        i = bh_index(B, v)
        if i == 0:
            lines.append((lvl, f"{N(v)} đã ở gốc → dừng"))
        else:
            p, kp = B["items"][(i - 1) // 2]
            lines.append((lvl, f"{N(v)} (khóa {heap_key(B, v)}) ≥ cha {N(p)} (khóa {kp}) → đúng thứ tự, dừng"))
        m = heap_min(B)
        lines.append((2, f"Xong {op['op'] if op['op'] == 'insert' else 'decrease-key'}: heap có {len(B['items'])} phần tử, "
                         f"min = a[0] = {N(m)} (khóa {heap_key(B, m)})"))
        return lines, {"focus": {v}}

    def _end_fib(self, op, A, B, snap):
        N, lines = self.N, []
        m_old, m_new = heap_min(A), heap_min(B)
        if op["op"] == "insert":
            v, k = op["v"], op["key"]
            lines.append((2, f"Tạo nút {N(v)} (khóa {k}) — một cây chỉ có một nút — và thêm thẳng vào danh sách gốc: không "
                             f"so sánh, không sắp xếp (\"lười\", việc dọn dẹp để dành cho extract-min)"))
            if m_old is None:
                lines.append((2, f"Heap đang rỗng → {N(v)} là min"))
            elif m_new == v and m_old != v:
                lines.append((2, f"So với min cũ {N(m_old)} (khóa {heap_key(A, m_old)}): {k} < {heap_key(A, m_old)} → min = {N(v)}"))
            else:
                lines.append((2, f"So với min {N(m_old)} (khóa {heap_key(A, m_old)}): {k} ≥ {heap_key(A, m_old)} → min giữ nguyên"))
            return lines, {"focus": {v}, "new": {v}}
        if op["op"] == "decrease":
            v, new = op["v"], op["new"]
            evs = [e for e in op["events"] if e["ev"] in ("cut", "cascade", "mark")]
            if not evs:
                p = fib_parent(B, v)
                if p == -1:
                    lines.append((2, f"{N(v)} là gốc → không có cha để so sánh, không cần cắt"))
                else:
                    lines.append((2, f"{N(v)} (khóa {new}) ≥ cha {N(p)} (khóa {heap_key(B, p)}) → vẫn đúng tính chất heap, "
                                     f"không cần cắt"))
            elif evs[-1]["ev"] != "mark":                                # chuỗi cắt dừng vì gặp gốc
                y = evs[-1]["from"]
                if any(e["ev"] == "cascade" for e in evs):
                    lines.append((3, f"{N(y)} là gốc → dừng (gốc không cần đánh dấu)"))
                else:
                    lines.append((2, f"Cha {N(y)} là gốc → không đánh dấu, không có cắt dây chuyền"))
            if m_new == v and m_old != v:
                lines.append((2, f"So với min {N(m_old)} (khóa {heap_key(A, m_old)}): {new} < {heap_key(A, m_old)} → min = {N(v)}"))
            elif m_old == v:
                lines.append((2, f"{N(v)} vẫn là min"))
            else:
                lines.append((2, f"So với min {N(m_new)} (khóa {heap_key(B, m_new)}): {new} ≥ {heap_key(B, m_new)} → min giữ nguyên"))
            return lines, {"focus": {v}}
        z = op["v"]                                                     # extract
        links = sum(1 for e in op["events"] if e["ev"] == "link")
        if heap_size(B) == 0:
            lines.append((2, f"Heap rỗng sau khi lấy {N(z)} ra"))
            return lines, {}
        if links == 0:
            lines.append((2, "Gom cây (consolidate): không có hai gốc nào cùng bậc → không phải ghép"))
        lines.append((2, f"Dựng lại danh sách gốc từ các cây còn lại (mỗi bậc nhiều nhất một cây) và tìm min mới: "
                         f"{N(m_new)} (khóa {heap_key(B, m_new)})"))
        return lines, {"focus": {m_new}}

    # -------------------------------------------------------------- kết thúc
    def _done(self, ev):
        self.final = ev
        N, o = self.N, ev["ops"]
        stopped_early = any(s == 1 for s in self.cur["state"])
        title = ("Kết thúc sớm: đã chốt đỉnh đích" if stopped_early else
                 "Kết thúc: heap rỗng — mọi đỉnh tới được từ nguồn đều đã chốt")
        self._open_big(title)
        lines = [(1, title),
                 (2, f"Tổng số thao tác: insert {o['insert']}, extract-min {o['extract']}, decrease-key {o['decrease']}; "
                     f"bên trong heap: so sánh {o['compare']}, đổi chỗ {o['move']}, ghép cây {o['link']}, cắt {o['cut']}, "
                     f"cắt dây chuyền {o['cascade']}")]
        self._new_frame(lines, "done")

    # -------------------------------------------------------------- xử lý sau cùng
    def _post(self):
        """Điền tập `next` (nút sẽ được thao tác ở bước nhỏ kế tiếp trong cùng bước lớn) và thứ tự vẽ rừng."""
        for i in range(len(self.frames) - 1):
            f, g = self.frames[i], self.frames[i + 1]
            if g["big"] == f["big"]:
                f["next"] = set(f["next"]) | g["focus"] | g["removed"] | g["keychg"]
        if self.kind != "bh":
            order_fib_frames(self.frames)


def set_path(frames, names, target):
    """Gắn đường đi nguồn -> đích (theo prev của khung cuối) vào khung cuối, trả về danh sách đỉnh hoặc None."""
    if not frames or target is None:
        return None
    snap = frames[-1]["snap"]
    if snap["dist"][target] is None:
        return None
    path, v = [target], target
    while snap["prev"][v] != -1:
        v = snap["prev"][v]
        path.append(v)
    path.reverse()
    frames[-1]["path"] = path
    frames[-1]["lines"].append((2, "Đường đi ngắn nhất: " + " → ".join(names[x] for x in path) +
                                f"  (độ dài {snap['dist'][target]})"))
    return path


# --------------------------------------------------------------------------------------------- thứ tự vẽ rừng
def order_fib_frames(frames):
    """Gắn frame["order"] = {cha: [các con theo thứ tự vẽ]} (cha = -1 là danh sách gốc).

    Danh sách gốc / danh sách con là danh sách VÒNG: thứ tự không ảnh hưởng thuật toán. Để người xem
    dễ theo dõi, giữ thứ tự ỔN ĐỊNH giữa các khung: nút đã có giữ nguyên vị trí tương đối; nút mới
    thêm vào cuối hàng; riêng nút vừa được đưa lên danh sách gốc từ một cha đang là gốc (các con của
    min khi extract-min) thì đặt ngay sau cha đó, để thấy chúng "nổi lên" tại chỗ."""
    prev_order, prev_parent, origin = {}, {}, {}
    for f in frames:
        nodes = f["snap"]["heap"]["nodes"]
        kids = {}
        for v in sorted(nodes):
            kids.setdefault(nodes[v][1], []).append(v)
        order = {}
        for P, S in kids.items():
            sset = set(S)
            lst = [c for c in prev_order.get(P, []) if c in sset]
            have = set(lst)
            for c in S:
                if c in have:
                    continue
                pp = prev_parent.get(c)
                if P == -1 and pp is not None and pp in lst:
                    j = lst.index(pp) + 1
                    while j < len(lst) and origin.get(lst[j]) == pp:   # sau các anh em đã nổi lên trước
                        j += 1
                    lst.insert(j, c)
                    origin[c] = pp
                else:
                    lst.append(c)
                    origin.pop(c, None)
                have.add(c)
            order[P] = lst
        f["order"] = order
        prev_order = order
        prev_parent = {v: nodes[v][1] for v in nodes}


def build_frames(events, names, kind, target=None):
    """Hàm chính: trả về (frames, bigs, final)."""
    b = FrameBuilder(events, names, kind)
    set_path(b.frames, names, target)
    return b.frames, b.bigs, b.final


# --------------------------------------------------------------------------------------------- chạy thử
if __name__ == "__main__":
    import json
    import subprocess
    import sys
    from pathlib import Path

    sys.stdout.reconfigure(encoding="utf-8")
    root = Path(__file__).resolve().parents[1]
    gpath, kind = sys.argv[1], sys.argv[2]
    exe = root / "bin" / ("trace.exe" if sys.platform == "win32" else "trace")
    out = subprocess.run([str(exe), "--input", gpath, "--heap", kind, "--detail", "1"], capture_output=True, text=True).stdout
    evs = [json.loads(l) for l in out.splitlines() if l.startswith("{")]
    names = [l.split()[1] for l in Path(gpath).read_text(encoding="utf-8").splitlines()[1 + int(open(gpath).readline().split()[1]):] if l.strip()]
    frames, bigs, _ = build_frames(evs, names, kind)
    indent = {1: "", 2: "    ", 3: "        ", "r": "    "}
    for f in frames:
        for j, (lv, text) in enumerate(f["lines"]):
            print(f"{indent[lv]}{f['label'] + '  ' if j == 0 else ''}{text}")
    print(f"\n{len(bigs) - 1} bước lớn, {len(frames)} khung")
