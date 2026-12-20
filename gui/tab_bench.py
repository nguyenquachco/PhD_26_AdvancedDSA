"""
tab_bench.py — Tab 2 "Thực nghiệm hiệu năng": đặt tham số, chạy `dsp bench`, xem đặc tính đồ thị
sinh ra, bảng kết quả cập nhật dần và nhật ký tiến độ.

Mọi tính toán do chương trình C làm; tab này chỉ gọi nó trong một tiến trình nền (EngineJob) và
đọc các dòng LOG / PROGRESS / GRAPH / RUN / DONE / ERROR để cập nhật giao diện.
"""

import ctypes
import math
import os
import statistics
import sys
import time
import tkinter as tk
from pathlib import Path
from tkinter import filedialog, messagebox, ttk

from charts import COLORS, LABELS, draw_bar_chart, draw_histogram, fmt_num
from engine_runner import EngineJob, app_root
from graphio import read_info_json

DENSITY = {"Thưa (d=4)": 4, "Trung bình thấp (d=16)": 16, "Trung bình (d=64)": 64, "Dày (d=256)": 256,
           "Rất dày (d=1024)": 1024, "Cực dày (d=4000)": 4000, "Tự nhập M": None}
MAX_M = 100_000_000
MAX_ADV_N = 14142
TABLE_COLS = [("heap", "Heap", 128), ("runs", "Số lần", 48), ("time", "Thời gian TB ± CI95 (ms)", 160),
              ("ins", "insert = extract", 92), ("dec", "decrease-key", 84), ("cmp", "so sánh", 84),
              ("mov", "đổi chỗ", 78), ("lnk", "link", 72), ("cut", "cut", 56), ("cas", "cascade", 60),
              ("mem", "heap (MB)", 66), ("C", "C", 52)]


def total_ram_gb():
    """Dung lượng RAM của máy (GB); None nếu không xác định được."""
    try:
        if sys.platform == "win32":
            class Mem(ctypes.Structure):
                _fields_ = [("dwLength", ctypes.c_ulong), ("dwMemoryLoad", ctypes.c_ulong),
                            ("ullTotalPhys", ctypes.c_ulonglong), ("ullAvailPhys", ctypes.c_ulonglong),
                            ("a", ctypes.c_ulonglong), ("b", ctypes.c_ulonglong), ("c", ctypes.c_ulonglong),
                            ("d", ctypes.c_ulonglong), ("e", ctypes.c_ulonglong)]
            m = Mem()
            m.dwLength = ctypes.sizeof(Mem)
            ctypes.windll.kernel32.GlobalMemoryStatusEx(ctypes.byref(m))
            return m.ullTotalPhys / 2 ** 30
        with open("/proc/meminfo") as f:
            return int(f.readline().split()[1]) / 2 ** 20
    except Exception:
        return None


def thousands(x):
    """Số nguyên có nhóm nghìn; dùng khoảng trắng không ngắt dòng (NBSP) để chữ số không bị tách ở cuối dòng."""
    return f"{x:,.0f}".replace(",", "\u00a0")


class BenchTab(ttk.Frame):
    def __init__(self, parent):
        super().__init__(parent)
        self.job = None
        self.rows = {}            # heap -> danh sách dict RUN
        self.gstats = None        # dòng GRAPH gần nhất
        self.stopped = False
        self.dirty = False
        self.error_shown = False
        self.csv_path = None
        self.real = {}            # tên hiển thị -> đường dẫn tệp dữ liệu thực
        self.ram = total_ram_gb()
        self._build()
        self._scan_real()
        self._on_type()
        self._estimate()

    # ------------------------------------------------------------------ giao diện
    def _build(self):
        left = ttk.LabelFrame(self, text=" Tham số ")
        left.grid(row=0, column=0, sticky="ns", padx=8, pady=6)
        self.type_var = tk.StringVar(value="geo")
        for key, text in (("geo", "Ngẫu nhiên mô phỏng thực tế"), ("adv", "Đối kháng đầy đủ"),
                          ("band", "Đối kháng dải"), ("file", "Dữ liệu thực")):
            ttk.Radiobutton(left, text=text, value=key, variable=self.type_var, command=self._on_type).pack(anchor="w", padx=6)
        self.real_cb = ttk.Combobox(left, width=34, state="readonly")
        self.real_cb.pack(padx=6, pady=2)
        self.real_cb.bind("<<ComboboxSelected>>", lambda e: self._on_real())
        ttk.Button(left, text="Chọn tệp khác...", command=self._pick_file).pack(anchor="w", padx=6)
        self.real_info = ttk.Label(left, text="", foreground="#555", wraplength=250, justify="left")
        self.real_info.pack(anchor="w", padx=6)

        form = ttk.Frame(left)
        form.pack(fill="x", padx=6, pady=4)
        self.n_var, self.m_var, self.k_var = tk.StringVar(value="50000"), tk.StringVar(value="1600000"), tk.StringVar(value="100")
        self.runs_var, self.seed_var = tk.StringVar(value="10"), tk.StringVar(value="2026")
        self.dens_cb = ttk.Combobox(form, width=22, state="readonly", values=list(DENSITY))
        self.dens_cb.set("Trung bình (d=64)")
        self.dens_cb.bind("<<ComboboxSelected>>", lambda e: self._on_density())
        self.entries = {}
        for i, (label, var) in enumerate((("Số đỉnh N", self.n_var), ("Mật độ", None), ("Số cạnh M", self.m_var),
                                          ("k (dải)", self.k_var), ("Số lần chạy", self.runs_var), ("Seed", self.seed_var))):
            ttk.Label(form, text=label).grid(row=i, column=0, sticky="w", pady=1)
            if var is None:
                self.dens_cb.grid(row=i, column=1, sticky="w", padx=4)
            else:
                e = ttk.Entry(form, textvariable=var, width=14)
                e.grid(row=i, column=1, sticky="w", padx=4)
                self.entries[label] = e
                var.trace_add("write", lambda *a: self._on_edit())
        self.regen_var = tk.IntVar(value=1)
        ttk.Checkbutton(left, text="Sinh lại đồ thị mỗi lần chạy", variable=self.regen_var).pack(anchor="w", padx=6)
        hp = ttk.Frame(left)
        hp.pack(anchor="w", padx=6, pady=2)
        self.heap_vars = {k: tk.IntVar(value=1) for k in ("bh", "fh", "fhp")}
        for k, text in (("bh", "Binary"), ("fh", "Fibonacci"), ("fhp", "Fib-pool")):
            ttk.Checkbutton(hp, text=text, variable=self.heap_vars[k]).pack(side="left", padx=2)
        self.mem_lbl = ttk.Label(left, text="", wraplength=260, justify="left")
        self.mem_lbl.pack(anchor="w", padx=6, pady=2)
        bt = ttk.Frame(left)
        bt.pack(fill="x", padx=6, pady=6)
        self.run_btn = ttk.Button(bt, text="▶ Chạy", command=self.start)
        self.run_btn.pack(side="left", padx=2)
        self.stop_btn = ttk.Button(bt, text="■ Dừng", command=self.stop, state="disabled")
        self.stop_btn.pack(side="left", padx=2)
        ttk.Button(bt, text="Mở thư mục kết quả", command=self._open_folder).pack(side="left", padx=2)

        right = ttk.Frame(self)
        right.grid(row=0, column=1, sticky="nsew", padx=(0, 8), pady=6)
        self.columnconfigure(1, weight=1)
        self.rowconfigure(0, weight=1)
        stat = ttk.LabelFrame(right, text=" Đặc tính đồ thị ")
        stat.pack(fill="x")
        self.stat_lbls = {}
        keys = [("n", "Số đỉnh n"), ("m", "Số cạnh m"), ("avg_deg", "Bậc trung bình"), ("deg", "Bậc min / trung vị / max"),
                ("density", "Mật độ"), ("w", "Trọng số min / TB / max"), ("comp", "Thành phần liên thông"),
                ("mb", "Bộ nhớ đồ thị (CSR)"), ("load", "Thời gian sinh/đọc")]
        for i, (k, text) in enumerate(keys):
            ttk.Label(stat, text=text + ":").grid(row=i % 3, column=(i // 3) * 2, sticky="w", padx=(8, 2))
            self.stat_lbls[k] = ttk.Label(stat, text="-", font=("Segoe UI", 9, "bold"))
            self.stat_lbls[k].grid(row=i % 3, column=(i // 3) * 2 + 1, sticky="w", padx=(0, 16))
        hist = ttk.Frame(stat)                         # hai histogram nằm dưới các nhãn, giãn theo chiều rộng
        hist.grid(row=3, column=0, columnspan=6, sticky="ew", padx=6, pady=(4, 4))
        self.cv_deg = tk.Canvas(hist, width=300, height=112, bg="white", highlightthickness=1, highlightbackground="#bbb")
        self.cv_w = tk.Canvas(hist, width=300, height=112, bg="white", highlightthickness=1, highlightbackground="#bbb")
        self.cv_deg.pack(side="left", fill="x", expand=True, padx=2)
        self.cv_w.pack(side="left", fill="x", expand=True, padx=2)

        res = ttk.LabelFrame(right, text=" Kết quả (cập nhật khi mỗi lần chạy xong) ")
        res.pack(fill="both", expand=True, pady=(6, 0))
        self.table = ttk.Treeview(res, columns=[c[0] for c in TABLE_COLS], show="headings", height=3)
        for cid, text, w in TABLE_COLS:
            self.table.heading(cid, text=text)
            self.table.column(cid, width=w, anchor="center")
        self.table.pack(fill="x", padx=4, pady=4)
        self.cv_chart = tk.Canvas(res, bg="white", height=150, highlightthickness=0)
        self.cv_chart.pack(fill="both", expand=True, padx=4, pady=(0, 4))
        self.cv_chart.bind("<Configure>", lambda e: self._refresh_table())

        logf = ttk.LabelFrame(self, text=" Nhật ký ")
        logf.grid(row=1, column=0, columnspan=2, sticky="ew", padx=8, pady=(0, 8))
        self.log = tk.Text(logf, height=8, font=("Consolas", 9), bg="#101418", fg="#d8dde3", wrap="none")
        self.log.tag_configure("err", foreground="#ff6b6b")
        self.log.tag_configure("ok", foreground="#7ee787")
        sb = ttk.Scrollbar(logf, command=self.log.yview)
        self.log.configure(yscrollcommand=sb.set, state="disabled")
        sb.pack(side="right", fill="y")
        self.log.pack(fill="x", padx=2, pady=2)
        pb = ttk.Frame(logf)
        pb.pack(fill="x", padx=2, pady=2)
        self.pbar = ttk.Progressbar(pb, maximum=100)
        self.pbar.pack(side="left", fill="x", expand=True)
        self.pct_lbl = ttk.Label(pb, text="0%", width=24)
        self.pct_lbl.pack(side="left", padx=6)

    # ------------------------------------------------------------------ dữ liệu thực
    def _scan_real(self):
        self.real = {}
        for p in sorted((app_root() / "resources").glob("*_[0-9]*.txt"), key=lambda p: (p.stat().st_size, p.name)):
            digits = p.stem.rsplit("_", 1)[-1]
            if digits.isdigit():
                self.real[f"{p.stem.rsplit('_', 1)[0]}  ({thousands(int(digits))} đỉnh, {p.stat().st_size / 2 ** 20:.0f} MB)"] = str(p)
        vals = list(self.real) or ["(chưa có dữ liệu thực: chạy tools/prepare_real_data.py)"]
        self.real_cb["values"] = vals
        self.real_cb.set(vals[0])
        self._on_real()

    def _pick_file(self):
        path = filedialog.askopenfilename(title="Chọn tệp đồ thị định dạng chuẩn", filetypes=[("Tệp văn bản", "*.txt"), ("Tất cả", "*.*")])
        if path:
            self.real[Path(path).name] = path
            self.real_cb["values"] = list(self.real)
            self.real_cb.set(Path(path).name)
            self.type_var.set("file")
            self._on_type()

    def _real_path(self):
        return self.real.get(self.real_cb.get())

    def _on_real(self):
        p = self._real_path()
        info = read_info_json(p) if p else None
        if info:
            st = info["stats"]
            self.real_info.config(text=f"{info['description']}. n={thousands(st['n'])}, m={thousands(st['m'])}, bậc TB {st['avg_degree']:.2f}. "
                                       f"Trọng số: {info['weight_unit']}. Nguồn: {info['source']}.")
        else:
            self.real_info.config(text="")
        self._estimate()

    # ------------------------------------------------------------------ xử lý thay đổi tham số
    def _on_type(self):
        t = self.type_var.get()
        state = lambda ok: "normal" if ok else "disabled"
        self.entries["Số đỉnh N"].config(state=state(t != "file"))
        self.entries["Số cạnh M"].config(state=state(t == "geo" and DENSITY[self.dens_cb.get()] is None))
        self.entries["k (dải)"].config(state=state(t == "band"))
        self.dens_cb.config(state="readonly" if t == "geo" else "disabled")
        self.real_cb.config(state="readonly" if t == "file" else "disabled")
        self.regen_var.set(1 if t == "geo" else 0)
        if t == "file":
            self._on_real()
        else:
            self.real_info.config(text="")
        self._on_density()

    def _on_density(self):
        if self.type_var.get() == "geo":
            d = DENSITY[self.dens_cb.get()]
            self.entries["Số cạnh M"].config(state="normal" if d is None else "disabled")
            if d is not None:
                try:
                    self.m_var.set(str(int(d * int(self.n_var.get()) / 2)))
                except ValueError:
                    pass
        self._estimate()

    def _on_edit(self):
        if self.type_var.get() == "geo" and DENSITY[self.dens_cb.get()] is not None:
            self._on_density()
        else:
            self._estimate()

    def _ints(self):
        """Đọc các ô số; trả về dict hoặc None nếu có ô không hợp lệ."""
        try:
            return {"n": int(self.n_var.get()), "m": int(self.m_var.get()), "k": int(self.k_var.get()),
                    "runs": int(self.runs_var.get()), "seed": int(self.seed_var.get())}
        except ValueError:
            return None

    def _estimate_bytes(self):
        v, t = self._ints(), self.type_var.get()
        if t == "file":
            p = self._real_path()
            info = read_info_json(p) if p else None
            return 24 * info["stats"]["m"] + 150 * info["stats"]["n"] if info else None
        if not v:
            return None
        if t == "geo":
            return 40 * v["m"] + 120 * v["n"]
        if t == "adv":
            return 12 * v["n"] * (v["n"] - 1) + 40 * v["n"]
        return 12 * 2 * v["n"] * v["k"] + 40 * v["n"]

    def _estimate(self):
        b = self._estimate_bytes()
        if b is None:
            self.mem_lbl.config(text="Ước tính bộ nhớ: (chưa rõ)", foreground="#555")
            return
        gb = b / 2 ** 30
        text = f"Ước tính bộ nhớ cần: ~{gb:.2f} GB" + (f" / {self.ram:.1f} GB RAM" if self.ram else "")
        bad = self.ram is not None and gb > 0.7 * self.ram
        self.mem_lbl.config(text=text + ("  — QUÁ LỚN!" if bad else ""), foreground="#c00000" if bad else "#555")

    # ------------------------------------------------------------------ chạy / dừng
    def _validate(self):
        t, v = self.type_var.get(), self._ints()
        if t != "file" and not v:
            return "Các ô số phải là số nguyên."
        if not [k for k, x in self.heap_vars.items() if x.get()]:
            return "Hãy chọn ít nhất một heap."
        if v and v["runs"] < 1:
            return "Số lần chạy phải >= 1."
        if t == "file":
            return None if self._real_path() else "Chưa chọn tệp dữ liệu."
        if v["n"] < 2:
            return "N phải >= 2."
        if t == "geo":
            if v["m"] < v["n"]:
                return "M phải >= N (đồ thị cần liên thông)."
            if v["m"] > MAX_M:
                return f"M tối đa {MAX_M:,}.".replace(",", " ")
            if v["m"] > v["n"] * (v["n"] - 1) / 4:
                return "Mật độ quá cao cho loại ngẫu nhiên (M > N(N-1)/4); hãy dùng đồ thị đối kháng."
        if t == "adv" and v["n"] > MAX_ADV_N:
            return f"Đối kháng đầy đủ: n tối đa {MAX_ADV_N} (vì m = n(n-1)/2 <= 10^8)."
        if t == "band" and (v["k"] < 1 or v["n"] * v["k"] > MAX_M * 1.05):
            return "k >= 1 và n*k phải <= 10^8."
        return None

    def start(self):
        if self.job and self.job.running:
            return
        err = self._validate()
        if err:
            messagebox.showwarning("Tham số chưa hợp lệ", err)
            return
        b, gb = self._estimate_bytes(), None
        if b and self.ram and b / 2 ** 30 > 0.7 * self.ram:
            if not messagebox.askyesno("Cảnh báo bộ nhớ", f"Cần khoảng {b / 2 ** 30:.1f} GB, máy có {self.ram:.1f} GB RAM. Vẫn chạy?"):
                return
        t, v = self.type_var.get(), self._ints() or {}
        folder = app_root() / "results" / "gui"
        try:
            folder.mkdir(parents=True, exist_ok=True)
        except OSError:
            import tempfile
            folder = Path(tempfile.gettempdir())
        self.csv_path = folder / time.strftime("bench_%Y%m%d_%H%M%S.csv")
        heaps = ",".join(k for k in ("bh", "fh", "fhp") if self.heap_vars[k].get())
        args = ["bench", "--type", t, "--runs", v.get("runs", 1), "--seed", v.get("seed", 2026), "--heaps", heaps,
                "--out", self.csv_path, "--tag", "gui", "--regen", self.regen_var.get()]
        if t == "file":
            args += ["--input", self._real_path()]
        else:
            args += ["--n", v["n"]]
            if t == "geo":
                args += ["--m", v["m"]]
            if t == "band":
                args += ["--k", v["k"]]
        self.rows, self.gstats, self.stopped, self.error_shown = {}, None, False, False
        self._refresh_table()
        self.log.config(state="normal")
        self.log.delete("1.0", "end")
        self.log.config(state="disabled")
        self._log("Lệnh: dsp " + " ".join(str(a) for a in args))
        self.pbar["value"] = 0
        self.pct_lbl.config(text="0%")
        try:
            self.job = EngineJob(args)
            self.job.start()
        except FileNotFoundError as e:
            messagebox.showerror("Thiếu chương trình lõi", str(e))
            return
        self.run_btn.config(state="disabled")
        self.stop_btn.config(state="normal")
        self.after(100, self._poll)

    def stop(self):
        if self.job:
            self.stopped = True
            self.job.stop()

    # ------------------------------------------------------------------ nhận dữ liệu từ lõi C
    def _log(self, text, tag=None):
        self.log.config(state="normal")
        self.log.insert("end", time.strftime("[%H:%M:%S] ") + text + "\n", tag or ())
        if int(self.log.index("end-1c").split(".")[0]) > 3000:
            self.log.delete("1.0", "500.0")
        self.log.see("end")
        self.log.config(state="disabled")

    def _poll(self):
        if not self.job:
            return
        for kind, data in self.job.poll():
            if kind == "LOG":
                self._log(data)
            elif kind == "PROGRESS":
                done, total = data
                pct = 100.0 * done / total if total else 0
                self.pbar["value"] = pct
                self.pct_lbl.config(text=f"{pct:.0f}%  ({thousands(done)}/{thousands(total)})")
            elif kind == "GRAPH":
                self.gstats = data
                self._show_graph_stats(data)
            elif kind == "RUN":
                self.rows.setdefault(data["heap"], []).append(data)
                self.dirty = True
            elif kind == "DONE":
                self._log(data, "ok")
            elif kind == "ERROR":
                self._log("LỖI: " + data, "err")
                if not self.error_shown:
                    self.error_shown = True
                    messagebox.showerror("Lỗi", data)
            elif kind == "EXIT":
                self._finish(data)
        if self.dirty:
            self._refresh_table()
            self.dirty = False
        if self.job.running:
            self.after(100, self._poll)

    def _finish(self, code):
        self.run_btn.config(state="normal")
        self.stop_btn.config(state="disabled")
        if self.stopped:
            self._log("Đã dừng theo yêu cầu.", "err")
        elif code != 0 and not self.error_shown:
            self._log(f"Chương trình lõi kết thúc bất thường (mã {code}).", "err")
        elif code == 0:
            self.pbar["value"] = 100
            self._log(f"Kết quả thô đã lưu tại {self.csv_path}", "ok")

    # ------------------------------------------------------------------ hiển thị
    def _show_graph_stats(self, g):
        s = self.stat_lbls
        s["n"].config(text=thousands(g["n"]))
        s["m"].config(text=thousands(g["m"]))
        s["avg_deg"].config(text=f"{g['avg_deg']:.2f}")
        s["deg"].config(text=f"{g['deg_min']} / {g['deg_median']} / {g['deg_max']}")
        s["density"].config(text=f"{100 * g['density']:.4g} %")
        s["w"].config(text=f"{thousands(g['w_min'])} / {thousands(g['w_mean'])} / {thousands(g['w_max'])}")
        s["comp"].config(text=f"{g['components']} (lớn nhất: {thousands(g['largest_comp'])})")
        s["mb"].config(text=f"{g['graph_mb']:.1f} MB")
        s["load"].config(text=f"{g['load_ms'] / 1000:.2f} s")
        draw_histogram(self.cv_deg, g["deg_hist_labels"], g["deg_hist"], "Phân bố bậc đỉnh")
        lo, hi = g["w_min"], g["w_max"]
        labels = [fmt_num(lo + (hi - lo + 1) * i / 10) for i in range(10)]   # cận dưới của mỗi khoảng
        draw_histogram(self.cv_w, labels, g["w_hist"], "Phân bố trọng số", color="#b08d57")

    def _refresh_table(self):
        for r in self.table.get_children():
            self.table.delete(r)
        means = {}
        for h in ("bh", "fh", "fhp"):
            rs = self.rows.get(h)
            if not rs:
                continue
            times = [r["time_ms"] for r in rs]
            avg = lambda key: sum(r[key] for r in rs) / len(rs)
            ci = 1.96 * statistics.stdev(times) / math.sqrt(len(times)) if len(times) > 1 else 0.0
            ops = avg("n_compare") + avg("n_move") + avg("n_link") + avg("n_cut") + avg("n_cascade")
            c = ""
            if self.gstats:
                n, m, lg = self.gstats["n"], self.gstats["m"], math.log2(max(self.gstats["n"], 2))
                c = f"{ops / (((n + m) * lg) if h == 'bh' else (m + n * lg)):.3f}"
            means[h] = statistics.mean(times)
            self.table.insert("", "end", values=(LABELS[h], len(rs), f"{means[h]:.2f} ± {ci:.2f}", thousands(avg("n_insert")),
                              thousands(avg("n_decrease")), thousands(avg("n_compare")),
                              thousands(avg("n_move")), thousands(avg("n_link")), thousands(avg("n_cut")), thousands(avg("n_cascade")),
                              f"{avg('heap_bytes_peak') / 2 ** 20:.2f}", c))
        draw_bar_chart(self.cv_chart, ["Thời gian trung bình (ms)"], {h: [v] for h, v in means.items()},
                       title="So sánh thời gian chạy Dijkstra", y_label="ms")

    def _open_folder(self):
        folder = (self.csv_path.parent if self.csv_path else app_root() / "results")
        folder.mkdir(parents=True, exist_ok=True)
        try:
            if sys.platform == "win32":
                os.startfile(folder)
            else:
                import subprocess
                subprocess.Popen(["xdg-open", str(folder)])
        except OSError as e:
            messagebox.showinfo("Thư mục kết quả", f"{folder}\n({e})")
