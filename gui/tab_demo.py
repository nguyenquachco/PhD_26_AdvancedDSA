"""
tab_demo.py — Tab 1 "Mô phỏng từng bước": xem Dijkstra chạy trên đồ thị nhỏ với từng loại heap.

Cách hoạt động: bấm "Chạy mô phỏng" -> gọi `dsp trace` (chạy NGAY MÃ C đã kiểm thử), nhận về mọi
sự kiện và ảnh chụp heap, rồi chỉ "phát lại": Tiến/Lùi chỉ đổi chỉ số bước và vẽ lại,
không chạy lại chương trình C. Mỗi ảnh chụp (snapshot) là một bước.
"""

import tempfile
import tkinter as tk
from pathlib import Path
from tkinter import filedialog, messagebox, ttk

from draw import draw_graph, draw_heap
from engine_runner import app_root, run_blocking
from graphio import graph_stats, read_small_graph

FRIENDLY = {"giao_trinh": "Ví dụ giáo trình (6 đỉnh)", "nho_thua": "Nhỏ - thưa (8 đỉnh)",
            "nho_trung_binh": "Nhỏ - trung bình (10 đỉnh)", "nho_day": "Nhỏ - dày (12 đỉnh)",
            "doi_khang_8": "Đối kháng đầy đủ (8 đỉnh)", "cascade_demo": "Có cascading-cut (12 đỉnh)"}
HEAP_NAMES = {"bh": "Binary Heap", "fh": "Fibonacci Heap", "fhp": "Fibonacci Heap (pool)"}
STATE_NAMES = ["chưa gặp", "trong heap", "đã chốt"]


class DemoTab(ttk.Frame):
    def __init__(self, parent):
        super().__init__(parent)
        self.g = None               # đồ thị đang xem (dict của graphio)
        self.steps = []             # danh sách bước: {"snap":..., "scan":..., "events":[...]}
        self.final = None           # sự kiện "done"
        self.k = 0                  # bước hiện tại (0 = trạng thái ban đầu)
        self.playing = False
        self.files = {}             # tên hiển thị -> đường dẫn
        self._redraw_job = None
        self._build()
        self._scan_files()

    # ------------------------------------------------------------------ giao diện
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

        mid = ttk.Frame(self)
        mid.pack(fill="both", expand=True, padx=8, pady=2)
        mid.columnconfigure(0, weight=1)
        mid.columnconfigure(1, weight=1)
        mid.rowconfigure(1, weight=1)
        ttk.Label(mid, text="Đồ thị", font=("Segoe UI", 9, "bold")).grid(row=0, column=0)
        self.heap_title = ttk.Label(mid, text="Cấu trúc heap", font=("Segoe UI", 9, "bold"))
        self.heap_title.grid(row=0, column=1)
        self.cv_graph = tk.Canvas(mid, bg="white", highlightthickness=1, highlightbackground="#bbb", height=280)
        self.cv_heap = tk.Canvas(mid, bg="white", highlightthickness=1, highlightbackground="#bbb", height=280)
        self.cv_graph.grid(row=1, column=0, sticky="nsew", padx=(0, 4))
        self.cv_heap.grid(row=1, column=1, sticky="nsew", padx=(4, 0))
        self.cv_graph.bind("<Configure>", self._on_resize)
        self.cv_heap.bind("<Configure>", self._on_resize)

        ctl = ttk.Frame(self)
        ctl.pack(fill="x", padx=8, pady=2)
        for text, cmd in (("⏮", lambda: self.goto(0)), ("◀ Lùi", lambda: self.goto(self.k - 1)),
                          ("Tiến ▶", lambda: self.goto(self.k + 1)), ("⏭", lambda: self.goto(len(self.steps)))):
            ttk.Button(ctl, text=text, width=7, command=cmd).pack(side="left", padx=2)
        self.play_btn = ttk.Button(ctl, text="▶▶ Tự chạy", command=self.toggle_play)
        self.play_btn.pack(side="left", padx=8)
        ttk.Label(ctl, text="Tốc độ:").pack(side="left")
        self.speed = tk.Scale(ctl, from_=1, to=10, orient="horizontal", length=120, showvalue=False)
        self.speed.set(4)
        self.speed.pack(side="left")
        self.step_lbl = ttk.Label(ctl, text="Bước 0 / 0", font=("Segoe UI", 10, "bold"))
        self.step_lbl.pack(side="left", padx=14)
        self.counter_lbl = ttk.Label(ctl, text="", foreground="#444")
        self.counter_lbl.pack(side="left", padx=6)

        bot = ttk.Frame(self)
        bot.pack(fill="both", padx=8, pady=(2, 8))
        self.tree = ttk.Treeview(bot, columns=("v", "d", "prev", "st"), show="headings", height=6)
        for col, text, w in (("v", "Đỉnh", 60), ("d", "d", 70), ("prev", "Đỉnh trước", 90), ("st", "Trạng thái", 100)):
            self.tree.heading(col, text=text)
            self.tree.column(col, width=w, anchor="center")
        self.tree.pack(side="left", fill="y")
        logf = ttk.Frame(bot)
        logf.pack(side="left", fill="both", expand=True, padx=(8, 0))
        self.log = tk.Text(logf, height=6, wrap="word", font=("Segoe UI", 9), bg="#fcfcf4")
        sb = ttk.Scrollbar(logf, command=self.log.yview)
        self.log.configure(yscrollcommand=sb.set, state="disabled")
        sb.pack(side="right", fill="y")
        self.log.pack(side="left", fill="both", expand=True)

    # ------------------------------------------------------------------ nạp đồ thị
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
        self.steps, self.final, self.k = [], None, 0
        self.stop_play()
        self.show()

    def gen_random(self):
        try:
            n, m, seed = int(self.gen_n.get()), int(self.gen_m.get()), int(self.gen_seed.get())
        except ValueError:
            messagebox.showwarning("Tham số", "n, m, seed phải là số nguyên")
            return
        out = str(Path(tempfile.gettempdir()) / "dsp_demo_random.txt")      # file tạm, không làm bẩn data/
        code, msgs = run_blocking(["gen", "--type", "small", "--n", n, "--m", m, "--seed", seed, "--out", out])
        errs = [x[1] for x in msgs if x[0] == "ERROR"]
        if code != 0 or errs:
            messagebox.showerror("Không sinh được", "\n".join(errs) or f"mã thoát {code}")
            return
        self.graph_cb.set("(đồ thị ngẫu nhiên vừa sinh)")
        self.load(out)

    # ------------------------------------------------------------------ chạy mô phỏng
    def run(self):
        if not self.g:
            return
        names = self.g["names"]
        heap = self.heap_var.get()
        args = ["trace", "--input", self.g["path"], "--heap", heap, "--source", names.index(self.src_cb.get())]
        if self.dst_cb.get() != "(không)":
            args += ["--target", names.index(self.dst_cb.get())]
        try:
            code, msgs = run_blocking(args)
        except Exception as e:                                   # không có bin/dsp, hết thời gian...
            messagebox.showerror("Lỗi", str(e))
            return
        errs = [x[1] for x in msgs if x[0] == "ERROR"]
        if code != 0 or errs:
            messagebox.showerror("Lỗi khi chạy mô phỏng", "\n".join(errs) or f"mã thoát {code}")
            return
        events = [x[1] for x in msgs if x[0] == "TRACE"]
        self.steps, buf, scan = [], [], None
        for ev in events:
            if ev["ev"] == "snapshot":
                self.steps.append({"snap": ev, "scan": scan, "events": buf})
                buf, scan = [], None
            elif ev["ev"] == "done":
                self.final = ev
            else:
                buf.append(ev)
                if ev["ev"] == "scan":
                    scan = (ev["u"], ev["v"])
        self.heap_title.config(text=f"Cấu trúc heap — {HEAP_NAMES[heap]}")
        self.stop_play()
        self.goto(0)

    # ------------------------------------------------------------------ hiển thị một bước
    def goto(self, k):
        self.k = max(0, min(k, len(self.steps)))
        self.show()

    def describe(self, ev):
        nm = self.g["names"]
        d = lambda x: "∞" if x is None else str(x)
        t = ev["ev"]
        if t == "insert":   return f"insert: đỉnh {nm[ev['v']]} vào heap với khóa {ev['key']}"
        if t == "extract":  return f"extract-min: lấy đỉnh {nm[ev['v']]} (khóa {ev['key']}) và chốt khoảng cách của nó"
        if t == "decrease": return f"decrease-key: đỉnh {nm[ev['v']]}: {d(ev['old'])} → {ev['new']}"
        if t == "scan":
            r = {"insert": "chưa gặp → insert", "decrease": "nhỏ hơn → decrease-key", "skip_done": "đã chốt → bỏ qua",
                 "no_improve": "không cải thiện"}[ev["result"]]
            return f"xét cạnh {nm[ev['u']]}–{nm[ev['v']]} (w={ev['w']}): {d(ev['old'])} so với {ev['new']} → {r}"
        if t == "swap":     return f"đổi chỗ {nm[ev['a']]} ↔ {nm[ev['b']]} trong mảng"
        if t == "link":     return f"ghép cây: {nm[ev['child']]} thành con của {nm[ev['parent']]} (cùng bậc)"
        if t == "cut":      return f"cắt {nm[ev['v']]} khỏi cha {nm[ev['from']]}, đưa lên danh sách gốc"
        if t == "cascade":  return f"CẮT DÂY CHUYỀN: {nm[ev['v']]} (đã bị đánh dấu) khỏi cha {nm[ev['from']]}"
        if t == "mark":     return f"đánh dấu nút {nm[ev['v']]} (đã mất 1 con)"
        return str(ev)

    def show(self):
        g = self.g
        if not g:
            return
        names, n, k = g["names"], g["n"], self.k
        snap = self.steps[k - 1]["snap"] if k > 0 else None
        scan = self.steps[k - 1]["scan"] if k > 0 else None
        path = None
        if k == len(self.steps) and self.steps and self.final and self.dst_cb.get() != "(không)":
            tgt, prev = names.index(self.dst_cb.get()), self.final["prev"]
            if self.final["dist"][tgt] is not None:
                path, v = [tgt], tgt
                while prev[v] != -1:
                    v = prev[v]
                    path.append(v)
                path.reverse()
        draw_graph(self.cv_graph, g, snap, scan, path)
        draw_heap(self.cv_heap, snap["heap"] if snap else None, names)

        self.step_lbl.config(text=f"Bước {k} / {len(self.steps)}")
        for row in self.tree.get_children():
            self.tree.delete(row)
        for i in range(n):
            d = snap["dist"][i] if snap else None
            p = snap["prev"][i] if snap else -1
            st = snap["state"][i] if snap else 0
            self.tree.insert("", "end", values=(names[i], "∞" if d is None else d, "-" if p < 0 else names[p], STATE_NAMES[st]))

        lines = []
        if k == 0:
            lines.append("Trạng thái ban đầu. Chọn heap, nguồn (và đích nếu muốn) rồi bấm “Chạy mô phỏng”, sau đó dùng Tiến/Lùi.")
        else:
            lines += [self.describe(e) for e in self.steps[k - 1]["events"]]
            if k == len(self.steps) and self.final:
                o = self.final["ops"]
                lines.append(f"HOÀN TẤT. Tổng: insert={o['insert']} extract={o['extract']} decrease={o['decrease']} "
                             f"so sánh={o['compare']} đổi chỗ={o['move']} link={o['link']} cut={o['cut']} cascade={o['cascade']}")
                if path:
                    lines.append("Đường đi ngắn nhất: " + " → ".join(names[v] for v in path) + f"  (độ dài {self.final['dist'][path[-1]]})")
        self.log.config(state="normal")
        self.log.delete("1.0", "end")
        self.log.insert("1.0", "\n".join(lines))
        self.log.config(state="disabled")

        cnt = {}
        for s in self.steps[:k]:
            for e in s["events"]:
                cnt[e["ev"]] = cnt.get(e["ev"], 0) + 1
        self.counter_lbl.config(text="đã làm: insert %d | extract %d | decrease %d | swap %d | link %d | cut %d | cascade %d" % (
            cnt.get("insert", 0), cnt.get("extract", 0), cnt.get("decrease", 0), cnt.get("swap", 0),
            cnt.get("link", 0), cnt.get("cut", 0), cnt.get("cascade", 0)))

    # ------------------------------------------------------------------ tự chạy
    def toggle_play(self):
        if self.playing:
            self.stop_play()
        elif self.steps:
            if self.k >= len(self.steps):
                self.goto(0)
            self.playing = True
            self.play_btn.config(text="⏸ Dừng")
            self._tick()

    def stop_play(self):
        self.playing = False
        self.play_btn.config(text="▶▶ Tự chạy")

    def _tick(self):
        if not self.playing:
            return
        if self.k >= len(self.steps):
            self.stop_play()
            return
        self.goto(self.k + 1)
        self.after(int(1400 / self.speed.get()), self._tick)

    # ------------------------------------------------------------------ vẽ lại khi đổi kích thước
    def _on_resize(self, _event):
        if self._redraw_job:
            self.after_cancel(self._redraw_job)
        self._redraw_job = self.after(80, self.show)
