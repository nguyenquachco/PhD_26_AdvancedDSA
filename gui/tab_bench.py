"""
tab_bench.py — Tab 2 "Thực nghiệm hiệu năng": đặt tham số, chạy `bin/benchmark`, xem đặc tính đồ thị
sinh ra, bảng kết quả cập nhật dần và nhật ký tiến độ.

Mọi tính toán do chương trình C làm; tab này chỉ gọi nó trong một tiến trình nền (EngineJob) và
đọc các dòng LOG / PROGRESS / GRAPH / RUN / DONE / ERROR để cập nhật giao diện.

Chạy nhiều cấu hình: các ô N, M, k nhận một dãy giá trị cách nhau bằng dấu ";" (ví dụ
"10000; 50000; 100000"); với dữ liệu thực có ô "Chạy tất cả bộ dữ liệu thực". Mỗi cấu hình là
một lần gọi `benchmark` (lõi C chỉ nhận một cấu hình), chạy lần lượt và ghi chung vào một file
CSV (cột `tag` = gui_1, gui_2, ...). Ô "Xem cấu hình" chọn cấu hình để hiện đặc tính đồ thị và
bảng kết quả; biểu đồ kết quả (chọn chỉ số: thời gian, số phép toán, bộ nhớ, ... như Tab 3) hiện tất cả các
cấu hình cùng lúc.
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

from charts import COLORS, LABELS, compact_label, draw_bar_chart, draw_histogram, fmt_num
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
FIELD_NAME = {"n": "Số đỉnh N", "m": "Số cạnh M", "k": "k (dải)"}


def theory_unit(heap, n, m):
    """Mẫu số của mô hình lý thuyết (giống benchmark/aggregate.py): (n+m) log2 n cho BH, m + n log2 n cho FH/FHP."""
    lg = math.log2(max(n, 2))
    return (n + m) * lg if heap == "bh" else m + n * lg


def _ops(r):
    """Số phép toán cơ bản của một lần chạy (so sánh + đổi chỗ + link + cut + cascade), như aggregate.py."""
    return r["n_compare"] + r["n_move"] + r["n_link"] + r["n_cut"] + r["n_cascade"]


def _speedup(rs, bh):
    """Tăng tốc so với BH, ghép cặp theo lần chạy (cùng đồ thị): trung bình của time_BH / time_heap."""
    t_bh = {r["run"]: r["time_ms"] for r in bh}
    ratios = [t_bh[r["run"]] / r["time_ms"] for r in rs if r["run"] in t_bh and r["time_ms"] > 0]
    return statistics.mean(ratios) if ratios else None


# Chỉ số cho biểu đồ kết quả (cùng ý nghĩa với Tab 3 "Kết quả tổng hợp").
# Mỗi hàm nhận (rs = các dòng RUN của một heap, h = tên heap, bh = các dòng RUN của Binary Heap,
# g = dòng GRAPH của cấu hình: n, m lấy từ đây vì dòng RUN không có) và trả về một số hoặc None.
# Khi "Sinh lại đồ thị mỗi lần chạy", m của các lần chạy chênh nhau rất ít; dùng m của dòng GRAPH gần nhất.
BENCH_METRICS = {
    "Thời gian trung bình (ms)": lambda rs, h, bh, g: statistics.mean(r["time_ms"] for r in rs),
    "Số phép toán cơ bản (ops)": lambda rs, h, bh, g: statistics.mean(_ops(r) for r in rs),
    "Số lần so sánh khóa": lambda rs, h, bh, g: statistics.mean(r["n_compare"] for r in rs),
    "Số lần decrease-key": lambda rs, h, bh, g: statistics.mean(r["n_decrease"] for r in rs),
    "Tỉ lệ decrease-key / m": lambda rs, h, bh, g: statistics.mean(r["n_decrease"] for r in rs) / g["m"] if g and g["m"] else None,
    "Bộ nhớ heap (MB)": lambda rs, h, bh, g: statistics.mean(r["heap_bytes_peak"] for r in rs) / 2 ** 20,
    "Byte heap / đỉnh": lambda rs, h, bh, g: statistics.mean(r["heap_bytes_peak"] for r in rs) / g["n"] if g else None,
    "Hằng số C của số phép toán": lambda rs, h, bh, g:
        statistics.mean(_ops(r) for r in rs) / theory_unit(h, g["n"], g["m"]) if g else None,
    "Hằng số C của thời gian (ns)": lambda rs, h, bh, g:
        statistics.mean(r["time_ms"] for r in rs) * 1e6 / theory_unit(h, g["n"], g["m"]) if g else None,
    "Tăng tốc so với Binary Heap (lần)": lambda rs, h, bh, g: _speedup(rs, bh) if bh else None,
}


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


def parse_seq(text):
    """Đọc một ô số: "50000" -> [50000]; "10000; 50000 ;100000" -> [10000, 50000, 100000].
    Ném ValueError nếu ô rỗng hoặc có phần tử không phải số nguyên."""
    vals = [int(p) for p in (s.strip() for s in text.split(";")) if p]
    if not vals:
        raise ValueError("rỗng")
    return vals


def cfg_label(c, short=False):
    """Tên một cấu hình. short=True: tên gọn nhiều dòng cho trục biểu đồ (ví dụ "N=50k\\nM=1.6M")."""
    t = c["type"]
    if t == "file":
        return c["name"]
    f = fmt_num if short else thousands
    sep = "\n" if short else ", "
    if t == "geo":
        return f"N={f(c['n'])}{sep}M={f(c['m'])}"
    if t == "band":
        return f"N={f(c['n'])}{sep}k={c['k']}"
    return f"N={f(c['n'])}" if short else f"N={f(c['n'])} (M={f(c['m'])})"


class BenchTab(ttk.Frame):
    def __init__(self, parent):
        super().__init__(parent)
        self.job = None
        self.busy = False         # True trong suốt loạt cấu hình (kể cả lúc chuyển giữa hai cấu hình)
        self.cfgs = []            # các cấu hình của lần bấm Chạy gần nhất (dict: type, n, m, k, input, ...)
        self.res = []             # kết quả theo cấu hình: {"rows": {heap: [dict RUN]}, "gstats": dict GRAPH, "status": str}
        self.cur = -1             # chỉ số cấu hình đang chạy
        self.follow = True        # ô "Xem cấu hình" tự chuyển theo cấu hình đang chạy cho tới khi người dùng tự chọn
        self.heaps = ""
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
        self.all_real_var = tk.IntVar(value=0)
        self.all_real_chk = ttk.Checkbutton(left, text="Chạy tất cả bộ dữ liệu thực (lần lượt)",
                                            variable=self.all_real_var, command=self._on_real)
        self.all_real_chk.pack(anchor="w", padx=6)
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
                e = ttk.Entry(form, textvariable=var, width=25 if label in FIELD_NAME.values() else 14)
                e.grid(row=i, column=1, sticky="w", padx=4)
                self.entries[label] = e
                var.trace_add("write", lambda *a: self._on_edit())
        ttk.Label(left, text="N, M, k: nhập nhiều giá trị cách nhau bằng dấu ; (ví dụ 10000; 50000; 100000) "
                             "để chạy lần lượt; các dãy phải có cùng số phần tử.",
                  foreground="#555", wraplength=260, justify="left").pack(anchor="w", padx=6)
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
        vf = ttk.Frame(right)                          # chọn cấu hình để xem đặc tính đồ thị và bảng kết quả
        vf.pack(fill="x", pady=(0, 4))
        ttk.Label(vf, text="Xem cấu hình:").pack(side="left", padx=(2, 4))
        self.view_cb = ttk.Combobox(vf, width=52, state="readonly", values=["(chưa chạy)"])
        self.view_cb.current(0)
        self.view_cb.pack(side="left")
        self.view_cb.bind("<<ComboboxSelected>>", lambda e: self._on_view())
        ttk.Label(vf, text="Biểu đồ:").pack(side="left", padx=(14, 4))
        self.metric_cb = ttk.Combobox(vf, width=32, state="readonly", values=list(BENCH_METRICS))
        self.metric_cb.set("Thời gian trung bình (ms)")
        self.metric_cb.pack(side="left")
        self.metric_cb.bind("<<ComboboxSelected>>", lambda e: self._refresh_table())
        self.log_var = tk.IntVar(value=0)            # thang log (khi các cấu hình chênh nhau nhiều)
        ttk.Checkbutton(vf, text="thang log", variable=self.log_var,
                        command=self._refresh_table).pack(side="left", padx=8)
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
        self.cv_deg = tk.Canvas(hist, width=300, height=132, bg="white", highlightthickness=1, highlightbackground="#bbb")
        self.cv_w = tk.Canvas(hist, width=300, height=132, bg="white", highlightthickness=1, highlightbackground="#bbb")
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
        self.log.tag_configure("cfg", foreground="#79c0ff")
        sb = ttk.Scrollbar(logf, command=self.log.yview)
        self.log.configure(yscrollcommand=sb.set, state="disabled")
        sb.pack(side="right", fill="y")
        self.log.pack(fill="x", padx=2, pady=2)
        pb = ttk.Frame(logf)
        pb.pack(fill="x", padx=2, pady=2)
        self.pbar = ttk.Progressbar(pb, maximum=100)
        self.pbar.pack(side="left", fill="x", expand=True)
        self.pct_lbl = ttk.Label(pb, text="0%", width=34)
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
            self.all_real_var.set(0)
            self.type_var.set("file")
            self._on_type()

    def _real_path(self):
        return self.real.get(self.real_cb.get())

    def _on_real(self):
        all_real = self.type_var.get() == "file" and self.all_real_var.get()
        if self.type_var.get() == "file":
            self.real_cb.config(state="disabled" if all_real else "readonly")
        p = self._real_path()
        info = read_info_json(p) if p else None
        if all_real:
            names = [k.split("  (")[0] for k in self.real]
            self.real_info.config(text=f"Sẽ chạy lần lượt {len(names)} bộ (từ nhỏ đến lớn): {', '.join(names)}.")
        elif info:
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
        self.all_real_chk.config(state=state(t == "file"))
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
            if d is not None:                          # M = d*N/2 cho từng giá trị của dãy N
                try:
                    self.m_var.set("; ".join(str(int(d * n / 2)) for n in parse_seq(self.n_var.get())))
                except ValueError:
                    pass
        self._estimate()

    def _on_edit(self):
        if self.type_var.get() == "geo" and DENSITY[self.dens_cb.get()] is not None:
            self._on_density()
        else:
            self._estimate()

    def _configs(self):
        """Đọc các ô tham số thành danh sách cấu hình; trả về (danh sách, None) hoặc (None, thông báo lỗi).

        Bước 1: Số lần chạy, Seed là một giá trị (dùng chung cho mọi cấu hình).
        Bước 2: dữ liệu thực: một cấu hình cho tệp đang chọn, hoặc mỗi bộ dữ liệu một cấu hình.
        Bước 3: các ô N, M (khi tự nhập), k được đọc thành dãy; dãy nào có > 1 phần tử thì mọi dãy
                như vậy phải cùng độ dài L; ô chỉ có một giá trị dùng chung cho cả L cấu hình.
        Bước 4: cấu hình thứ i lấy phần tử thứ i của mỗi dãy; M tính từ mật độ (d*N/2) hoặc n(n-1)/2.
        """
        t = self.type_var.get()
        try:
            runs, seed = int(self.runs_var.get()), int(self.seed_var.get())
        except ValueError:
            return None, "Số lần chạy và Seed phải là một số nguyên (không nhập dãy)."
        if t == "file":
            if self.all_real_var.get():
                items = list(self.real.items())
            else:
                items = [(self.real_cb.get(), self._real_path())] if self._real_path() else []
            if not items:
                return None, "Chưa chọn tệp dữ liệu."
            return [{"type": t, "input": p, "name": name.split("  (")[0], "runs": runs, "seed": seed}
                    for name, p in items], None
        d = DENSITY[self.dens_cb.get()] if t == "geo" else None
        keys = ["n"] + (["m"] if t == "geo" and d is None else []) + (["k"] if t == "band" else [])
        seqs = {}
        for key in keys:
            text = {"n": self.n_var, "m": self.m_var, "k": self.k_var}[key].get()
            try:
                seqs[key] = parse_seq(text)
            except ValueError:
                return None, f"Ô \"{FIELD_NAME[key]}\" phải là số nguyên hoặc dãy số nguyên cách nhau bằng dấu ;"
        L = max(len(v) for v in seqs.values())
        if any(len(v) not in (1, L) for v in seqs.values()):
            detail = ", ".join(f"{FIELD_NAME[k]} có {len(v)}" for k, v in seqs.items())
            return None, f"Các dãy giá trị phải có cùng số phần tử ({detail})."
        cfgs = []
        for i in range(L):
            c = {"type": t, "runs": runs, "seed": seed}
            for key, v in seqs.items():
                c[key] = v[i] if len(v) > 1 else v[0]
            if t == "geo" and d is not None:
                c["m"] = int(d * c["n"] / 2)
            if t == "adv":
                c["m"] = c["n"] * (c["n"] - 1) // 2
            cfgs.append(c)
        return cfgs, None

    def _cfg_bytes(self, c):
        """Ước tính bộ nhớ (byte) cho một cấu hình; None nếu không biết."""
        t = c["type"]
        if t == "file":
            info = read_info_json(c["input"])
            return 24 * info["stats"]["m"] + 150 * info["stats"]["n"] if info else None
        if t == "geo":
            return 40 * c["m"] + 120 * c["n"]
        if t == "adv":
            return 12 * c["n"] * (c["n"] - 1) + 40 * c["n"]
        return 12 * 2 * c["n"] * c["k"] + 40 * c["n"]

    def _estimate_bytes(self):
        """Bộ nhớ của cấu hình lớn nhất (các cấu hình chạy lần lượt nên không cộng dồn)."""
        cfgs, err = self._configs()
        if err:
            return None, 0
        bs = [b for b in (self._cfg_bytes(c) for c in cfgs) if b is not None]
        return (max(bs) if bs else None), len(cfgs)

    def _estimate(self):
        b, count = self._estimate_bytes()
        if b is None:
            self.mem_lbl.config(text="Ước tính bộ nhớ: (chưa rõ)", foreground="#555")
            return
        gb = b / 2 ** 30
        text = f"Ước tính bộ nhớ cần: ~{gb:.2f} GB" + (f" / {self.ram:.1f} GB RAM" if self.ram else "")
        if count > 1:
            text += f" (cấu hình lớn nhất trong {count} cấu hình chạy lần lượt)"
        bad = self.ram is not None and gb > 0.7 * self.ram
        self.mem_lbl.config(text=text + ("  — QUÁ LỚN!" if bad else ""), foreground="#c00000" if bad else "#555")

    # ------------------------------------------------------------------ chạy / dừng
    def _validate_one(self, c):
        """Kiểm tra một cấu hình; trả về thông báo lỗi hoặc None."""
        t = c["type"]
        if c["runs"] < 1:
            return "Số lần chạy phải >= 1."
        if t == "file":
            return None
        if c["n"] < 2:
            return "N phải >= 2."
        if t == "geo":
            if c["m"] < c["n"]:
                return "M phải >= N (đồ thị cần liên thông)."
            if c["m"] > MAX_M:
                return f"M tối đa {MAX_M:,}.".replace(",", " ")
            if c["m"] > c["n"] * (c["n"] - 1) / 4:
                return "Mật độ quá cao cho loại ngẫu nhiên (M > N(N-1)/4); hãy dùng đồ thị đối kháng."
        if t == "adv" and c["n"] > MAX_ADV_N:
            return f"Đối kháng đầy đủ: n tối đa {MAX_ADV_N} (vì m = n(n-1)/2 <= 10^8)."
        if t == "band" and (c["k"] < 1 or c["n"] * c["k"] > MAX_M * 1.05):
            return "k >= 1 và n*k phải <= 10^8."
        return None

    def _validate(self):
        cfgs, err = self._configs()
        if err:
            return err
        if not [k for k, x in self.heap_vars.items() if x.get()]:
            return "Hãy chọn ít nhất một heap."
        for i, c in enumerate(cfgs):
            e = self._validate_one(c)
            if e:
                return e if len(cfgs) == 1 else f"Cấu hình {i + 1} ({cfg_label(c)}): {e}"
        return None

    def start(self):
        if self.busy:
            return
        err = self._validate()
        if err:
            messagebox.showwarning("Tham số chưa hợp lệ", err)
            return
        b, _ = self._estimate_bytes()
        if b and self.ram and b / 2 ** 30 > 0.7 * self.ram:
            if not messagebox.askyesno("Cảnh báo bộ nhớ", f"Cần khoảng {b / 2 ** 30:.1f} GB, máy có {self.ram:.1f} GB RAM. Vẫn chạy?"):
                return
        folder = app_root() / "results" / "gui"
        try:
            folder.mkdir(parents=True, exist_ok=True)
        except OSError:
            import tempfile
            folder = Path(tempfile.gettempdir())
        stem = time.strftime("bench_%Y%m%d_%H%M%S")
        self.csv_path = folder / f"{stem}.csv"
        k = 2
        while self.csv_path.exists():                  # hai lần bấm Chạy trong cùng một giây: không ghi chung file
            self.csv_path = folder / f"{stem}_{k}.csv"
            k += 1
        self.heaps = ",".join(k for k in ("bh", "fh", "fhp") if self.heap_vars[k].get())
        self.cfgs, _ = self._configs()
        self.res = [{"rows": {}, "gstats": None, "status": "chờ"} for _ in self.cfgs]
        self.stopped, self.error_shown, self.follow = False, False, True
        self.log.config(state="normal")
        self.log.delete("1.0", "end")
        self.log.config(state="disabled")
        if len(self.cfgs) > 1:
            self._log(f"Chạy lần lượt {len(self.cfgs)} cấu hình, ghi chung vào {self.csv_path.name} "
                      f"(cột tag = gui_1 ... gui_{len(self.cfgs)}).", "cfg")
        self.pbar["value"] = 0
        self.pct_lbl.config(text="0%")
        self.busy = True
        self.run_btn.config(state="disabled")
        self.stop_btn.config(state="normal")
        self._update_view_values(select=0)
        self._on_view(user=False)
        self._start_cfg(0)
        self.after(100, self._poll)

    def _start_cfg(self, i):
        """Gọi `benchmark` cho cấu hình thứ i (các cấu hình ghi chung một file CSV, tag riêng)."""
        c = self.cfgs[i]
        self.cur = i
        self.res[i]["status"] = "đang chạy"
        tag = "gui" if len(self.cfgs) == 1 else f"gui_{i + 1}"
        args = ["--type", c["type"], "--runs", c["runs"], "--seed", c["seed"], "--heaps", self.heaps,
                "--out", self.csv_path, "--tag", tag, "--regen", self.regen_var.get()]
        if c["type"] == "file":
            args += ["--input", c["input"]]
        else:
            args += ["--n", c["n"]]
            if c["type"] == "geo":
                args += ["--m", c["m"]]
            if c["type"] == "band":
                args += ["--k", c["k"]]
        if len(self.cfgs) > 1:
            self._log(f"=== Cấu hình {i + 1}/{len(self.cfgs)}: {cfg_label(c)} ===", "cfg")
        self._log("Lệnh: benchmark " + " ".join(str(a) for a in args))
        if self.follow:
            self._update_view_values(select=i)
            self._on_view(user=False)
        else:
            self._update_view_values()
        try:
            self.job = EngineJob("benchmark", args)
            self.job.start()
        except FileNotFoundError as e:
            messagebox.showerror("Thiếu chương trình lõi", str(e))
            self.res[i]["status"] = "lỗi"
            self._end_series()

    def stop(self):
        if self.job and self.busy:
            self.stopped = True
            self.job.stop()

    def _cfg_done(self, code):
        """Một cấu hình kết thúc: ghi trạng thái, rồi chạy cấu hình kế tiếp hoặc kết thúc loạt."""
        r = self.res[self.cur]
        if self.stopped:
            r["status"] = "đã dừng"
            self._log("Đã dừng theo yêu cầu.", "err")
        elif code != 0:
            r["status"] = "lỗi"
            if not self.error_shown:
                self._log(f"Chương trình lõi kết thúc bất thường (mã {code}).", "err")
        else:
            r["status"] = "xong"
        if not self.stopped and self.cur + 1 < len(self.cfgs):
            self._start_cfg(self.cur + 1)              # lỗi ở một cấu hình không chặn các cấu hình sau
        else:
            self._end_series()

    def _end_series(self):
        self.busy = False
        self.run_btn.config(state="normal")
        self.stop_btn.config(state="disabled")
        self._update_view_values()
        if not self.stopped and all(r["status"] == "xong" for r in self.res):
            self.pbar["value"] = 100
            self.pct_lbl.config(text="100%" + (f"  ({len(self.cfgs)} cấu hình)" if len(self.cfgs) > 1 else ""))
        if self.csv_path and self.csv_path.exists():
            self._log(f"Kết quả thô đã lưu tại {self.csv_path}", "ok")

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
            r = self.res[self.cur]
            if kind == "LOG":
                self._log(data)
            elif kind == "PROGRESS":                   # tiến độ chung = (số cấu hình xong + phần của cấu hình này) / L
                done, total = data
                L = len(self.cfgs)
                pct = 100.0 * (self.cur + (done / total if total else 0)) / L
                self.pbar["value"] = pct
                extra = f"cấu hình {self.cur + 1}/{L}: " if L > 1 else ""
                self.pct_lbl.config(text=f"{pct:.0f}%  ({extra}{thousands(done)}/{thousands(total)})")
            elif kind == "GRAPH":
                r["gstats"] = data
                if self._view_idx() == self.cur:
                    self._show_graph_stats(data)
            elif kind == "RUN":
                r["rows"].setdefault(data["heap"], []).append(data)
                self.dirty = True
            elif kind == "DONE":
                self._log(data, "ok")
            elif kind == "ERROR":
                self._log("LỖI: " + data, "err")
                if not self.error_shown:
                    self.error_shown = True
                    messagebox.showerror("Lỗi", data)
            elif kind == "EXIT":
                self._cfg_done(data)                   # có thể khởi động cấu hình kế tiếp (self.job đổi)
        if self.dirty:
            self._refresh_table()
            self.dirty = False
        if self.busy:
            self.after(100, self._poll)

    # ------------------------------------------------------------------ chọn cấu hình để xem
    def _view_idx(self):
        i = self.view_cb.current()
        return i if 0 <= i < len(self.res) else -1

    def _update_view_values(self, select=None):
        """Cập nhật danh sách trong ô "Xem cấu hình" (kèm trạng thái), giữ hoặc đổi mục đang chọn."""
        keep = self._view_idx() if select is None else select
        vals = [f"#{i + 1}  {cfg_label(c)}  — {r['status']}" for i, (c, r) in enumerate(zip(self.cfgs, self.res))]
        self.view_cb["values"] = vals or ["(chưa chạy)"]
        self.view_cb.current(max(0, min(keep, len(vals) - 1)) if vals else 0)

    def _on_view(self, user=True):
        """Hiện đặc tính đồ thị và bảng kết quả của cấu hình đang chọn."""
        i = self._view_idx()
        if user and self.busy:
            self.follow = (i == self.cur)              # tự chọn cấu hình khác -> thôi tự chuyển theo cấu hình đang chạy
        g = self.res[i]["gstats"] if i >= 0 else None
        if g:
            self._show_graph_stats(g)
        else:
            self._clear_graph_stats()
        self._refresh_table()

    # ------------------------------------------------------------------ hiển thị
    def _clear_graph_stats(self):
        for lbl in self.stat_lbls.values():
            lbl.config(text="-")
        draw_histogram(self.cv_deg, [], [], "Phân bố bậc đỉnh")
        draw_histogram(self.cv_w, [], [], "Phân bố trọng số", color="#b08d57")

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
        # Khoảng chia do chương trình C chọn theo dữ liệu thực tế (xem print_hist trong
        # tools/graphlib/graph_stats.c); ở đây chỉ rút gọn số lớn trong nhãn rồi vẽ.
        draw_histogram(self.cv_deg, [compact_label(s) for s in g["deg_hist_labels"]], g["deg_hist"],
                       "Phân bố bậc đỉnh", full_labels=g["deg_hist_labels"])
        draw_histogram(self.cv_w, [compact_label(s) for s in g["w_hist_labels"]], g["w_hist"],
                       "Phân bố trọng số", color="#b08d57", full_labels=g["w_hist_labels"])

    def _refresh_table(self):
        """Bảng: các heap của cấu hình đang chọn. Biểu đồ cột: chỉ số đang chọn của MỌI cấu hình."""
        for r in self.table.get_children():
            self.table.delete(r)
        i = self._view_idx()
        rows = self.res[i]["rows"] if i >= 0 else {}
        gstats = self.res[i]["gstats"] if i >= 0 else None
        for h in ("bh", "fh", "fhp"):
            rs = rows.get(h)
            if not rs:
                continue
            times = [r["time_ms"] for r in rs]
            avg = lambda key: sum(r[key] for r in rs) / len(rs)
            ci = 1.96 * statistics.stdev(times) / math.sqrt(len(times)) if len(times) > 1 else 0.0
            ops = avg("n_compare") + avg("n_move") + avg("n_link") + avg("n_cut") + avg("n_cascade")
            c = ""
            if gstats:
                n, m, lg = gstats["n"], gstats["m"], math.log2(max(gstats["n"], 2))
                c = f"{ops / (((n + m) * lg) if h == 'bh' else (m + n * lg)):.3f}"
            self.table.insert("", "end", values=(LABELS[h], len(rs), f"{statistics.mean(times):.2f} ± {ci:.2f}", thousands(avg("n_insert")),
                              thousands(avg("n_decrease")), thousands(avg("n_compare")),
                              thousands(avg("n_move")), thousands(avg("n_link")), thousands(avg("n_cut")), thousands(avg("n_cascade")),
                              f"{avg('heap_bytes_peak') / 2 ** 20:.2f}", c))
        # Biểu đồ cột: chỉ số đang chọn của MỌI cấu hình (mỗi nhóm cột một cấu hình, mỗi màu một heap).
        name = self.metric_cb.get()
        fn = BENCH_METRICS[name]
        series = {}
        for h in ("bh", "fh", "fhp"):
            vals = []
            for res in self.res:
                rs = res["rows"].get(h)
                vals.append(fn(rs, h, res["rows"].get("bh"), res["gstats"]) if rs else None)
            if any(v is not None for v in vals):
                series[h] = vals
        log = bool(self.log_var.get())
        if len(self.cfgs) > 1:
            draw_bar_chart(self.cv_chart, [cfg_label(c, short=True) for c in self.cfgs], series,
                           title=name, highlight=i, log_scale=log)
        else:
            draw_bar_chart(self.cv_chart, [name], series, title=name, log_scale=log)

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
