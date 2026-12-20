"""
tab_demo.py — Tab 1 "Mô phỏng từng bước": xem Dijkstra chạy trên đồ thị nhỏ, và xem từng thao tác
trên heap làm thay đổi heap như thế nào.

Cách hoạt động
  1. Bấm "Chạy mô phỏng" -> gọi `bin/trace --detail 1` (chạy NGAY các heap C của lõi đã kiểm thử).
     Chương trình C in mọi sự kiện, kèm ảnh chụp heap sau MỖI việc nhỏ bên trong heap.
  2. stepper.build_frames dựng danh sách KHUNG: mỗi khung là một bước nhỏ; các khung được nhóm thành
     BƯỚC LỚN (một thao tác của Dijkstra: extract-min, xét một cạnh...).
  3. Các nút Tiến/Lùi chỉ đổi khung đang xem và vẽ lại (không chạy lại chương trình C).
     Đi tới khung kề bên thì có hoạt hình: nút di chuyển từ vị trí cũ tới vị trí mới; sau đó nút
     mới/khóa mới nhấp nháy vài lần, nút sẽ thao tác ở bước kế tiếp nhấp nháy liên tục.
  4. Ô lịch sử ghi lại mọi bước đã xem kể từ lúc bấm "Chạy mô phỏng" (3 mức thụt lề: thao tác Dijkstra,
     việc của heap, việc con). Lùi lại thì ô lịch sử cuộn tới đúng dòng và tô vàng; bấm vào một dòng
     để nhảy tới bước đó. Bấm "Chạy mô phỏng" lại thì lịch sử được xóa.
Phím tắt (khi đang ở tab này): → / ← = bước nhỏ, Shift+→ / Shift+← = bước lớn.
"""

import tempfile
import tkinter as tk
from pathlib import Path
from tkinter import filedialog, messagebox, ttk

from draw import draw_graph, draw_heap_frame, fib_span, heap_layout
from engine_runner import app_root, run_blocking
from graphio import graph_stats, read_small_graph
from stepper import build_frames

FRIENDLY = {"giao_trinh": "Ví dụ giáo trình (6 đỉnh)", "nho_thua": "Nhỏ - thưa (8 đỉnh)",
            "nho_trung_binh": "Nhỏ - trung bình (10 đỉnh)", "nho_day": "Nhỏ - dày (12 đỉnh)",
            "doi_khang_8": "Đối kháng đầy đủ (8 đỉnh)", "cascade_demo": "Có cascading-cut (12 đỉnh)"}
HEAP_NAMES = {"bh": "Binary Heap", "fh": "Fibonacci Heap", "fhp": "Fibonacci Heap (pool)"}
STATE_NAMES = ["chưa gặp", "trong heap", "đã chốt"]
GLYPH = {1: "■ ", 2: "▸ ", 3: "· ", "r": ""}              # ký hiệu đầu dòng theo mức


class DemoTab(ttk.Frame):
    def __init__(self, parent):
        super().__init__(parent)
        self.g = None               # đồ thị đang xem (dict của graphio)
        self.kind = "fh"            # loại heap của lần chạy gần nhất
        self.frames, self.bigs = [], []
        self.k = 0                  # khung đang xem
        self.hist_upto = -1         # khung cuối cùng đã ghi vào ô lịch sử
        self.span = 1.0             # bề rộng rừng lớn nhất (Fibonacci) trong lần chạy
        self.playing = False
        self.files = {}             # tên hiển thị -> đường dẫn
        self._jobs = {}             # các lệnh after đang chờ: "anim", "blink", "play", "resize"
        self._lay_cache = {}
        self._build()
        self._scan_files()
        self.bind_all("<Right>", lambda e: self._key(e, 1, False), add="+")
        self.bind_all("<Left>", lambda e: self._key(e, -1, False), add="+")
        self.bind_all("<Shift-Right>", lambda e: self._key(e, 1, True), add="+")
        self.bind_all("<Shift-Left>", lambda e: self._key(e, -1, True), add="+")

    # ================================================================== giao diện
    def _build(self):
        top = ttk.Frame(self)
        top.pack(fill="x", padx=8, pady=(8, 2))
        ttk.Label(top, text="Đồ thị:").pack(side="left")
        self.graph_cb = ttk.Combobox(top, width=30, state="readonly")
        self.graph_cb.pack(side="left", padx=4)
        self.graph_cb.bind("<<ComboboxSelected>>", lambda e: self.load(self.files[self.graph_cb.get()]))
        ttk.Button(top, text="Mở tệp...", command=self.open_file).pack(side="left", padx=2)
        ttk.Separator(top, orient="vertical").pack(side="left", fill="y", padx=8)
        ttk.Label(top, text="Sinh ngẫu nhiên:  n").pack(side="left")
        self.gen_n, self.gen_m, self.gen_seed = tk.StringVar(value="8"), tk.StringVar(value="14"), tk.StringVar(value="1")
        for var, w, lab in ((self.gen_n, 4, ""), (self.gen_m, 4, " m"), (self.gen_seed, 5, " seed")):
            if lab:
                ttk.Label(top, text=lab).pack(side="left")
            ttk.Entry(top, textvariable=var, width=w).pack(side="left", padx=2)
        ttk.Button(top, text="Sinh", command=self.gen_random).pack(side="left", padx=4)

        row = ttk.Frame(self)
        row.pack(fill="x", padx=8, pady=2)
        ttk.Label(row, text="Heap:").pack(side="left")
        self.heap_var = tk.StringVar(value="fh")
        for key, text in (("bh", "Binary"), ("fh", "Fibonacci"), ("fhp", "Fib-pool")):
            ttk.Radiobutton(row, text=text, value=key, variable=self.heap_var).pack(side="left", padx=3)
        ttk.Label(row, text="   Nguồn:").pack(side="left")
        self.src_cb = ttk.Combobox(row, width=6, state="readonly")
        self.src_cb.pack(side="left", padx=2)
        ttk.Label(row, text="Đích:").pack(side="left")
        self.dst_cb = ttk.Combobox(row, width=9, state="readonly")
        self.dst_cb.pack(side="left", padx=2)
        ttk.Button(row, text="▶ Chạy mô phỏng", command=self.run).pack(side="left", padx=10)
        self.stats_lbl = ttk.Label(row, text="", foreground="#444")
        self.stats_lbl.pack(side="left", padx=10)

        # Hai nửa trên/dưới kéo được đường chia
        paned = ttk.PanedWindow(self, orient="vertical")
        paned.pack(fill="both", expand=True, padx=8, pady=(2, 8))
        mid = ttk.Frame(paned)
        low = ttk.Frame(paned)
        paned.add(mid, weight=3)
        paned.add(low, weight=2)

        mid.columnconfigure(0, weight=1)
        mid.columnconfigure(1, weight=1)
        mid.rowconfigure(1, weight=1)
        ttk.Label(mid, text="Đồ thị", font=("Segoe UI", 9, "bold")).grid(row=0, column=0)
        self.heap_title = ttk.Label(mid, text="Cấu trúc heap", font=("Segoe UI", 9, "bold"))
        self.heap_title.grid(row=0, column=1)
        self.cv_graph = tk.Canvas(mid, bg="white", highlightthickness=1, highlightbackground="#bbb", height=260)
        self.cv_heap = tk.Canvas(mid, bg="white", highlightthickness=1, highlightbackground="#bbb", height=260)
        self.cv_graph.grid(row=1, column=0, sticky="nsew", padx=(0, 4))
        self.cv_heap.grid(row=1, column=1, sticky="nsew", padx=(4, 0))
        self.cv_graph.bind("<Configure>", self._on_resize)
        self.cv_heap.bind("<Configure>", self._on_resize)

        ctl = ttk.Frame(low)
        ctl.pack(fill="x", pady=(4, 2))
        for text, cmd in (("⏮", lambda: self.goto(0, animate=False)),
                          ("◀◀ Bước lớn", lambda: self.step_big(-1)),
                          ("◀ Bước nhỏ", lambda: self.step(-1)),
                          ("Bước nhỏ ▶", lambda: self.step(1)),
                          ("Bước lớn ▶▶", lambda: self.step_big(1)),
                          ("⏭", lambda: self.goto(len(self.frames) - 1, animate=False))):
            ttk.Button(ctl, text=text, width=-1, command=cmd).pack(side="left", padx=2)   # width âm: vừa đủ chữ
        self.play_btn = ttk.Button(ctl, text="▶ Tự chạy", width=-10, command=self.toggle_play)
        self.play_btn.pack(side="left", padx=(10, 2))
        ttk.Label(ctl, text="theo").pack(side="left")
        self.play_mode = ttk.Combobox(ctl, width=9, state="readonly", values=["bước nhỏ", "bước lớn"])
        self.play_mode.set("bước nhỏ")
        self.play_mode.pack(side="left", padx=2)
        ttk.Label(ctl, text="  Tốc độ:").pack(side="left")
        self.speed = tk.Scale(ctl, from_=1, to=10, orient="horizontal", length=110, showvalue=False)
        self.speed.set(4)
        self.speed.pack(side="left")
        self.step_lbl = ttk.Label(ctl, text="", font=("Segoe UI", 9, "bold"))
        self.step_lbl.pack(side="left", padx=10)

        # Bước đang xem: tiêu đề bước lớn + nội dung bước nhỏ
        self.now_big = tk.Label(low, text="", font=("Segoe UI", 10, "bold"), fg="#0b3d91", anchor="w", justify="left")
        self.now_big.pack(fill="x")
        self.now_small = tk.Label(low, text="", font=("Segoe UI", 10), fg="#7a3500", anchor="w", justify="left")
        self.now_small.pack(fill="x")
        low.bind("<Configure>", lambda e: (self.now_big.config(wraplength=e.width - 10),
                                           self.now_small.config(wraplength=e.width - 10)))
        self.counter_lbl = ttk.Label(low, text="", foreground="#444")
        self.counter_lbl.pack(fill="x", pady=(0, 2))

        bot = ttk.Frame(low)
        bot.pack(fill="both", expand=True)
        self.tree = ttk.Treeview(bot, columns=("v", "d", "prev", "st"), show="headings", height=8)
        for col, text, w in (("v", "Đỉnh", 52), ("d", "d", 60), ("prev", "Đỉnh trước", 80), ("st", "Trạng thái", 86)):
            self.tree.heading(col, text=text)
            self.tree.column(col, width=w, anchor="center")
        self.tree.tag_configure("chg", background="#d9f7d9")
        self.tree.pack(side="left", fill="y")

        histf = ttk.Frame(bot)
        histf.pack(side="left", fill="both", expand=True, padx=(8, 0))
        leg = tk.Text(histf, height=1, font=("Segoe UI", 9), bg=self.winfo_toplevel().cget("bg"), relief="flat",
                      highlightthickness=0)
        leg.pack(fill="x")
        self.hist = tk.Text(histf, height=8, wrap="word", font=("Segoe UI", 9), bg="#fcfcf4", cursor="arrow",
                            padx=4, pady=2)
        sb = ttk.Scrollbar(histf, command=self.hist.yview)
        self.hist.configure(yscrollcommand=sb.set)
        sb.pack(side="right", fill="y")
        self.hist.pack(side="left", fill="both", expand=True)
        for w in (leg, self.hist):                                  # kiểu chữ cho từng mức
            w.tag_configure("L1", font=("Segoe UI", 10, "bold"), foreground="#0b3d91", spacing1=6, lmargin1=4, lmargin2=70)
            w.tag_configure("L2", font=("Segoe UI", 9), foreground="#222222", lmargin1=28, lmargin2=70)
            w.tag_configure("L3", font=("Segoe UI", 9), foreground="#7a4a00", lmargin1=56, lmargin2=96)
            w.tag_configure("Lr", font=("Segoe UI", 9, "bold"), foreground="#137a2a", lmargin1=28, lmargin2=70)
            w.tag_configure("num", font=("Consolas", 9, "bold"), foreground="#666666")
        self.hist.tag_configure("cur", background="#ffe97a")
        self.hist.tag_configure("future", foreground="#b0b0b0")
        self.hist.tag_raise("future")
        self.hist.tag_raise("cur")
        leg.insert("end", "Lịch sử:  ")
        leg.insert("end", "■ thao tác Dijkstra", "L1")
        leg.insert("end", "    ▸ việc của heap", "L2")
        leg.insert("end", "    · việc con", "L3")
        leg.insert("end", "    → kết quả cho Dijkstra", "Lr")
        leg.insert("end", "    (bấm vào một dòng để nhảy tới bước đó)")
        leg.configure(state="disabled")
        self.hist.configure(state="disabled")
        self.hist.bind("<Button-1>", self._on_hist_click)

    # ================================================================== nạp đồ thị
    def _scan_files(self):
        folder = app_root() / "data" / "small"
        self.files = {}
        for p in sorted(folder.glob("*.txt")):
            if not p.stem.startswith("_"):
                self.files[FRIENDLY.get(p.stem, p.stem)] = str(p)
        self.graph_cb["values"] = list(self.files)
        first = next(iter(self.files), None)
        if first:
            self.graph_cb.set(first)
            self.load(self.files[first])

    def open_file(self):
        path = filedialog.askopenfilename(title="Chọn tệp đồ thị (định dạng chuẩn)", filetypes=[("Tệp văn bản", "*.txt"), ("Tất cả", "*.*")])
        if path:
            self.graph_cb.set(Path(path).name)
            self.load(path)

    def load(self, path):
        try:
            self.g = read_small_graph(path)
        except (OSError, ValueError) as e:
            messagebox.showerror("Không đọc được đồ thị", str(e))
            return
        names = self.g["names"]
        self.src_cb["values"] = names
        self.src_cb.set(names[0])
        self.dst_cb["values"] = ["(không)"] + names
        self.dst_cb.set("(không)")
        s = graph_stats(self.g)
        self.stats_lbl.config(text=f"n={s['n']}  m={s['m']}  bậc TB={s['avg_deg']:.1f} (min {s['deg_min']}, max {s['deg_max']})  "
                                   f"mật độ={100 * s['density']:.0f}%  trọng số {s['w_min']}..{s['w_max']} (TB {s['w_mean']:.1f})")
        self.stop_play()
        self._cancel("anim", "blink")
        self.frames, self.bigs, self.k = [], [], 0
        self._clear_history()
        self.show()

    def gen_random(self):
        try:
            n, m, seed = int(self.gen_n.get()), int(self.gen_m.get()), int(self.gen_seed.get())
        except ValueError:
            messagebox.showwarning("Tham số", "n, m, seed phải là số nguyên")
            return
        out = str(Path(tempfile.gettempdir()) / "dsp_demo_random.txt")      # file tạm, không làm bẩn data/
        code, msgs = run_blocking("graphtool", ["gen", "--type", "small", "--n", n, "--m", m, "--seed", seed, "--out", out])
        errs = [x[1] for x in msgs if x[0] == "ERROR"]
        if code != 0 or errs:
            messagebox.showerror("Không sinh được", "\n".join(errs) or f"mã thoát {code}")
            return
        self.graph_cb.set("(đồ thị ngẫu nhiên vừa sinh)")
        self.load(out)

    # ================================================================== chạy mô phỏng
    def run(self):
        if not self.g:
            return
        names = self.g["names"]
        heap = self.heap_var.get()
        args = ["--input", self.g["path"], "--heap", heap, "--source", names.index(self.src_cb.get()), "--detail", 1]
        target = names.index(self.dst_cb.get()) if self.dst_cb.get() != "(không)" else None
        if target is not None:
            args += ["--target", target]
        try:
            code, msgs = run_blocking("trace", args)
        except Exception as e:                                   # không có bin/trace, hết thời gian...
            messagebox.showerror("Lỗi", str(e))
            return
        errs = [x[1] for x in msgs if x[0] == "ERROR"]
        if code != 0 or errs:
            messagebox.showerror("Lỗi khi chạy mô phỏng", "\n".join(errs) or f"mã thoát {code}")
            return
        events = [x[1] for x in msgs if x[0] == "TRACE"]
        try:
            self.frames, self.bigs, _ = build_frames(events, names, heap, target)
        except Exception as e:                                   # phòng khi đầu ra lạ: báo rõ thay vì treo giao diện
            messagebox.showerror("Lỗi khi dựng các bước", f"{type(e).__name__}: {e}")
            self.frames, self.bigs = [], []
            return
        self.kind = heap
        self.span = max((fib_span(f["order"]) for f in self.frames if "order" in f), default=1.0)
        self._lay_cache.clear()
        self.heap_title.config(text=f"Cấu trúc heap — {HEAP_NAMES[heap]}")
        self.stop_play()
        self._clear_history()                                   # chạy lại từ đầu: xóa lịch sử
        self.k = 0
        self.goto(0, animate=False)

    # ================================================================== di chuyển giữa các khung
    def step(self, d):
        """Sang bước nhỏ kế tiếp (d = 1) hoặc lùi một bước nhỏ (d = -1)."""
        if self.frames:
            self.goto(self.k + d)

    def step_big(self, d):
        """Bước lớn: tới khung CUỐI của bước lớn kế tiếp (d = 1) / trước đó (d = -1), tức là xem kết quả
        của cả thao tác Dijkstra. Đang ở giữa một bước lớn thì "tiến" tới cuối chính bước lớn đó."""
        if not self.frames:
            return
        b = self.frames[self.k]["big"]
        if d > 0:
            nb = b if self.k < self.bigs[b]["last"] else min(b + 1, len(self.bigs) - 1)
        else:
            nb = max(b - 1, 0)
        self.goto(self.bigs[nb]["last"], animate=False)

    def goto(self, k, animate=True):
        if not self.frames:
            return
        k = max(0, min(k, len(self.frames) - 1))
        prev, self.k = self.k, k
        self._cancel("anim", "blink")
        self._update_history()
        self._update_side()
        if animate and abs(k - prev) == 1:
            self._animate(prev, k)
        else:
            self._draw(k)
            self._start_blink()

    def show(self):
        """Vẽ lại khung hiện tại (hoặc đồ thị trống khi chưa chạy)."""
        if not self.g:
            return
        if not self.frames:
            draw_graph(self.cv_graph, self.g)
            self.cv_heap.delete("all")
            self.step_lbl.config(text="")
            self.now_big.config(text="Chọn heap, nguồn (và đích nếu muốn) rồi bấm “Chạy mô phỏng”; sau đó dùng các nút "
                                     "Bước nhỏ / Bước lớn hoặc phím → ←.")
            self.now_small.config(text="")
            self.counter_lbl.config(text="")
            for row in self.tree.get_children():
                self.tree.delete(row)
            return
        self._draw(self.k)

    # ================================================================== vẽ, hoạt hình, nhấp nháy
    def _layout(self, i):
        w, h = max(self.cv_heap.winfo_width(), 300), max(self.cv_heap.winfo_height(), 220)
        key = (i, w, h)
        if key not in self._lay_cache:
            f = self.frames[i]
            self._lay_cache[key] = heap_layout(f["snap"]["heap"], w, h, order=f.get("order"), span=self.span,
                                               cap=self.g["n"])
        return self._lay_cache[key]

    def _fx(self, f):
        return {"focus": f["focus"], "new": f["new"], "keychg": f["keychg"], "next": f["next"],
                "min_unknown": f["snap"]["heap"]["type"] == "fib" and f["snap"]["heap"]["min"] is None}

    def _draw(self, i, a=None, t=1.0, new_on=True, next_on=False):
        f = self.frames[i]
        draw_graph(self.cv_graph, self.g, f["snap"], f["edge"], f["path"], hl=f["gchg"], blink_on=new_on)
        fa = self.frames[a] if a is not None else None
        draw_heap_frame(self.cv_heap, self.g["names"], f["snap"]["heap"], self._layout(i),
                        fa["snap"]["heap"] if fa else None, self._layout(a) if fa else None, t,
                        self._fx(f), new_on, next_on)

    def _anim_ms(self):
        return int(1800 / self.speed.get())          # tốc độ 1: 1,8 s; tốc độ 4: 0,45 s; tốc độ 10: 0,18 s

    def _animate(self, a, b):
        """Chuyển động từ khung a sang khung b: vẽ khoảng 30 hình/giây, t đi từ 0 đến 1."""
        total = self._anim_ms()
        frames = max(1, total // 33)

        def tick(s):
            if s >= frames:
                self._draw(b)
                self._start_blink()
                return
            self._draw(b, a, s / frames, new_on=False)
            self._jobs["anim"] = self.after(33, lambda: tick(s + 1))
        tick(0)

    def _start_blink(self):
        """Nhấp nháy: nút/khóa mới nhấp nháy 3 lần rồi giữ màu; vòng "sẽ thao tác tiếp" nhấp nháy liên tục."""
        f = self.frames[self.k]
        has_next = bool(f["next"])

        def tick(n):
            self._draw(self.k, new_on=(n >= 6 or n % 2 == 0), next_on=(n % 2 == 0))
            if n < 6 or has_next:
                self._jobs["blink"] = self.after(320, lambda: tick(n + 1))
        tick(0)

    def _cancel(self, *names):
        for nm in names:
            job = self._jobs.pop(nm, None)
            if job:
                self.after_cancel(job)

    # ================================================================== bảng, nhãn, bộ đếm
    def _update_side(self):
        f = self.frames[self.k]
        names, snap = self.g["names"], f["snap"]
        big = self.bigs[f["big"]]
        nsub = big["last"] - big["first"]
        self.step_lbl.config(text=f"Bước lớn {f['big']} / {len(self.bigs) - 1}   ·   bước nhỏ {f['sub']} / {nsub}")
        self.now_big.config(text=f"Bước {f['big']}: {big['title']}")
        small = "   •   ".join(t for lv, t in f["lines"] if lv != 1)
        self.now_small.config(text=(f"{f['label']}:  {small}" if f["sub"] > 0 and small else
                                    (small if small else "")))
        for row in self.tree.get_children():
            self.tree.delete(row)
        for i in range(self.g["n"]):
            d, p, st = snap["dist"][i], snap["prev"][i], snap["state"][i]
            self.tree.insert("", "end", values=(names[i], "∞" if d is None else d, "-" if p < 0 else names[p], STATE_NAMES[st]),
                             tags=("chg",) if i in f["gchg"] else ())
        c = f["counts"]
        inner = (f"đổi chỗ {c['swap']}" if self.kind == "bh" else
                 f"đưa con lên gốc {c['promote']} | ghép cây {c['link']} | cắt {c['cut']} | cắt dây chuyền {c['cascade']} | "
                 f"đánh dấu {c['mark']}")
        self.counter_lbl.config(text=f"Đã làm — Dijkstra: insert {c['insert']} | extract-min {c['extract']} | "
                                     f"decrease-key {c['decrease']}     Bên trong heap: {inner}")

    # ================================================================== ô lịch sử
    def _clear_history(self):
        self.hist.configure(state="normal")
        self.hist.delete("1.0", "end")
        self.hist.configure(state="disabled")
        self.hist_upto = -1

    def _update_history(self):
        """Ghi thêm các khung mới tới khung đang xem; tô vàng khung đang xem, làm mờ các khung "phía sau"
        (khi đã lùi lại), rồi cuộn để khung đang xem hiện rõ."""
        h = self.hist
        h.configure(state="normal")
        for i in range(self.hist_upto + 1, self.k + 1):
            f = self.frames[i]
            for j, (lv, text) in enumerate(f["lines"]):
                tag = "Lr" if lv == "r" else f"L{lv}"
                h.insert("end", GLYPH[lv], (tag, f"f{i}"))
                if j == 0:                                      # số hiệu bước ở dòng đầu của khung
                    h.insert("end", f["label"] + "  ", ("num", tag, f"f{i}"))
                h.insert("end", text + "\n", (tag, f"f{i}"))
        self.hist_upto = max(self.hist_upto, self.k)
        h.tag_remove("cur", "1.0", "end")
        h.tag_remove("future", "1.0", "end")
        rng = h.tag_ranges(f"f{self.k}")
        if rng:
            first, last = rng[0], rng[-1]
            h.tag_add("cur", first, last)
            if self.k < self.hist_upto:
                h.tag_add("future", last, "end")
            h.see(last)
            h.see(first)
        h.configure(state="disabled")

    def _on_hist_click(self, event):
        idx = self.hist.index(f"@{event.x},{event.y}")
        for tag in self.hist.tag_names(idx):
            if tag.startswith("f") and tag[1:].isdigit():
                self.stop_play()
                self.goto(int(tag[1:]), animate=False)
                return "break"
        return "break"

    # ================================================================== tự chạy
    def toggle_play(self):
        if self.playing:
            self.stop_play()
        elif self.frames:
            if self.k >= len(self.frames) - 1:
                self._clear_history()
                self.goto(0, animate=False)
            self.playing = True
            self.play_btn.config(text="⏸ Dừng")
            self._jobs["play"] = self.after(self._anim_ms() // 2, self._tick)

    def stop_play(self):
        self.playing = False
        self._cancel("play")
        self.play_btn.config(text="▶ Tự chạy")

    def _tick(self):
        if not self.playing:
            return
        if self.k >= len(self.frames) - 1:
            self.stop_play()
            return
        if self.play_mode.get() == "bước lớn":
            self.step_big(1)
        else:
            self.step(1)
        self._jobs["play"] = self.after(self._anim_ms() + int(2600 / self.speed.get()), self._tick)

    # ================================================================== phím tắt, đổi kích thước
    def _key(self, event, d, big):
        if not self.winfo_ismapped() or not self.frames:
            return None
        if event.widget.winfo_class() in ("TEntry", "Entry", "TCombobox", "Spinbox", "Text") and event.widget is not self.hist:
            return None
        self.stop_play()
        if big:
            self.step_big(d)
        else:
            self.step(d)
        return "break"

    def _on_resize(self, _event):
        self._cancel("resize")
        self._jobs["resize"] = self.after(80, lambda: (self._lay_cache.clear(), self.show()))
