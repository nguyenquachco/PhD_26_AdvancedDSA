"""
tab_results.py — Tab 3 "Kết quả tổng hợp": xem kết quả thực nghiệm đầy đủ đã chạy sẵn.

Đọc results/summary.csv (do benchmark/aggregate.py tạo; nếu chưa có thì dùng summary_quick.csv của đợt
chạy nhanh). TẠI SAO cần tab này: thực nghiệm đầy đủ (>= 100 lần/cấu hình) mất nhiều giờ, khi
bảo vệ chỉ cần mở kết quả đã chạy sẵn; Tab 2 dùng để chạy minh họa trực tiếp ở quy mô vừa phải.
"""

import csv
import tkinter as tk
from tkinter import ttk

from charts import LABELS, draw_bar_chart, draw_line_chart
from engine_runner import app_root

GROUPS = {"E2": "E2 – Đồ thị thưa, số đỉnh tăng dần", "E3_N50k": "E3 – Quét mật độ (N = 50 nghìn)",
          "E3_N200k": "E3 – Quét mật độ (N = 200 nghìn)", "E4": "E4 – Đối kháng đầy đủ",
          "E5": "E5 – Đối kháng dạng dải", "E6": "E6 – Dữ liệu thực"}
X_VAR = {"E2": ("n", "số đỉnh n"), "E3_N50k": ("avg_deg", "bậc trung bình d"), "E3_N200k": ("avg_deg", "bậc trung bình d"),
         "E4": ("n", "số đỉnh n"), "E5": ("k", "độ rộng dải k"), "E6": ("n", "số đỉnh n")}
METRICS = {"Thời gian trung bình (ms)": ("time_mean", True), "Số phép toán cơ bản (ops)": ("ops", True),
           "Bộ nhớ heap (MB)": ("heap_mb", True), "Byte heap / đỉnh": ("heap_bytes_per_vertex", False),
           "Tỉ lệ decrease-key / m": ("dec_ratio", True), "Hằng số C của số phép toán": ("C_ops", False),
           "Hằng số C của thời gian (ns)": ("C_time_ns", False), "Tăng tốc so với Binary Heap (lần)": ("speedup_mean", False)}
NUMERIC = ["runs", "n", "m", "avg_deg", "time_mean", "time_std", "time_median", "time_ci95", "speedup_mean", "ops",
           "C_ops", "C_time_ns", "dec_ratio", "heap_mb", "heap_bytes_per_vertex", "n_decrease"]


def group_of(tag):
    if tag.startswith("E3_"):
        return "E3_" + tag.split("_")[1]
    return tag.split("_")[0]


class ResultsTab(ttk.Frame):
    def __init__(self, parent):
        super().__init__(parent)
        self.rows = []
        self.source = None
        self._build()
        self.reload()

    def _build(self):
        top = ttk.Frame(self)
        top.pack(fill="x", padx=8, pady=8)
        ttk.Button(top, text="Nạp lại kết quả", command=self.reload).pack(side="left")
        self.src_lbl = ttk.Label(top, text="", foreground="#555")
        self.src_lbl.pack(side="left", padx=10)
        ttk.Label(top, text="Nhóm:").pack(side="left", padx=(20, 2))
        self.group_cb = ttk.Combobox(top, width=38, state="readonly")
        self.group_cb.pack(side="left")
        ttk.Label(top, text="Đại lượng:").pack(side="left", padx=(14, 2))
        self.metric_cb = ttk.Combobox(top, width=32, state="readonly", values=list(METRICS))
        self.metric_cb.set("Thời gian trung bình (ms)")
        self.metric_cb.pack(side="left")
        self.logx, self.logy = tk.IntVar(value=1), tk.IntVar(value=1)
        ttk.Checkbutton(top, text="log x", variable=self.logx, command=self.show).pack(side="left", padx=(12, 2))
        ttk.Checkbutton(top, text="log y", variable=self.logy, command=self.show).pack(side="left")
        for cb in (self.group_cb, self.metric_cb):
            cb.bind("<<ComboboxSelected>>", lambda e: self.show())

        cols = [("tag", "Cấu hình", 150), ("heap", "Heap", 60), ("n", "n", 95), ("m", "m", 100), ("time", "Thời gian TB ± CI95 (ms)", 170),
                ("ops", "ops", 110), ("dec", "decrease-key", 100), ("mem", "bộ nhớ heap (MB)", 105), ("spd", "so với BH", 80), ("runs", "số lần", 55)]
        tf = ttk.Frame(self)
        tf.pack(fill="x", padx=8)
        self.table = ttk.Treeview(tf, columns=[c[0] for c in cols], show="headings", height=8)
        for cid, text, w in cols:
            self.table.heading(cid, text=text)
            self.table.column(cid, width=w, anchor="center")
        sb = ttk.Scrollbar(tf, command=self.table.yview)
        self.table.configure(yscrollcommand=sb.set)
        sb.pack(side="right", fill="y")
        self.table.pack(side="left", fill="x", expand=True)
        self.cv = tk.Canvas(self, bg="white", highlightthickness=1, highlightbackground="#bbb")
        self.cv.pack(fill="both", expand=True, padx=8, pady=8)
        self.cv.bind("<Configure>", lambda e: self.show())

    def reload(self):
        base = app_root() / "results"
        self.rows, self.source = [], None
        for name in ("summary.csv", "summary_quick.csv"):
            p = base / name
            if p.exists():
                with open(p, encoding="utf-8", newline="") as f:
                    self.rows = list(csv.DictReader(f))
                self.source = p
                break
        for r in self.rows:
            for c in NUMERIC:
                if c in r:
                    r[c] = float(r[c])
            if r["tag"].startswith("E5_"):
                r["k"] = float(r["tag"].rsplit("k", 1)[1])
            r["group"] = group_of(r["tag"])
        present = [g for g in GROUPS if any(r["group"] == g for r in self.rows)]
        self.group_cb["values"] = [GROUPS[g] for g in present]
        if present:
            self.group_cb.set(GROUPS[present[0]])
        label = "Chưa có kết quả. Hãy chạy benchmark/run_experiments.py rồi benchmark/aggregate.py." if not self.source else \
            f"Nguồn: {self.source.name}" + ("  (đợt chạy nhanh, 3 lần/cấu hình)" if "quick" in self.source.name else "")
        self.src_lbl.config(text=label)
        self.show()

    def show(self):
        for r in self.table.get_children():
            self.table.delete(r)
        gkey = next((g for g, t in GROUPS.items() if t == self.group_cb.get()), None)
        rows = [r for r in self.rows if r["group"] == gkey]
        if not rows:
            self.cv.delete("all")
            return
        xname, xlabel = X_VAR[gkey]
        order = {"bh": 0, "fh": 1, "fhp": 2}
        rows.sort(key=lambda r: (r[xname], order[r["heap"]]))
        for r in rows:
            self.table.insert("", "end", values=(r["tag"], r["heap"].upper(), f"{r['n']:,.0f}".replace(",", " "), f"{r['m']:,.0f}".replace(",", " "),
                              f"{r['time_mean']:.2f} ± {r['time_ci95']:.2f}", f"{r['ops']:,.0f}".replace(",", " "),
                              f"{r['n_decrease']:,.0f}".replace(",", " "), f"{r['heap_mb']:.2f}", f"{r['speedup_mean']:.2f}×", f"{r['runs']:.0f}"))
        col, _default_log = METRICS[self.metric_cb.get()]
        xs = sorted({r[xname] for r in rows})
        series = {h: [next((r[col] for r in rows if r["heap"] == h and r[xname] == x), None) for x in xs] for h in ("bh", "fh", "fhp")}
        series = {h: s for h, s in series.items() if any(v is not None for v in s)}
        title = f"{self.metric_cb.get()} — {GROUPS[gkey]}"
        if len(xs) >= 2:
            draw_line_chart(self.cv, xs, series, title=title, x_label=xlabel, y_label="", log_x=bool(self.logx.get()), log_y=bool(self.logy.get()))
        else:
            draw_bar_chart(self.cv, [f"{xs[0]:g}"], {h: [s[0]] for h, s in series.items()}, title=title)
