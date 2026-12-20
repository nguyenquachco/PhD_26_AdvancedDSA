"""
aggregate.py — Tổng hợp CSV thô thành số liệu cho báo cáo.

Đầu vào : results/raw/*.csv   (mỗi dòng = một lần chạy của một heap; do `dsp bench` ghi)
Đầu ra  : results/summary.csv     mỗi dòng = một (cấu hình, heap): trung bình, độ lệch, khoảng tin cậy...
          results/regression.csv  hằng số nhân a và chi phí chuẩn bị b từ hồi quy tuyến tính
          report/plot/*.dat       bảng số cho pgfplots (cột cách nhau bằng khoảng trắng)
          report/tables/*.tex     bảng LaTeX (chỉ phần tabular, chú thích để ở chương)

CÁCH CHẠY (từ thư mục gốc dự án):
  python tools/aggregate.py             tổng hợp dữ liệu thật  (results/raw)
  python tools/aggregate.py --quick     tổng hợp dữ liệu chạy nhanh (results/raw_quick) và ghi vào
                                        results/*_quick, KHÔNG đụng tới thư mục report/

ĐỊNH NGHĨA CÁC ĐẠI LƯỢNG (ghi nguyên văn trong báo cáo):
  ops          = n_compare + n_move + n_link + n_cut + n_cascade
                 (tổng các phép "cơ bản" bên trong heap: so sánh khóa, đổi chỗ, ghép cây, cắt, cắt dây chuyền)
  C_ops        = ops / ((n+m) log2 n)   với Binary Heap      [mô hình lý thuyết O((n+m) log n)]
                 ops / (m + n log2 n)   với Fibonacci Heap   [mô hình lý thuyết O(m + n log n)]
  C_time_ns    = time_ms * 1e6 / (cùng mẫu số)  -> nano-giây trên một "đơn vị lý thuyết"
  dec_ratio    = n_decrease / m          tỉ lệ cạnh thực sự gây decrease-key
  dec_theory   = n ln(m/n) / m           giá trị dự báo cho đồ thị ngẫu nhiên (Noshita 1985)
  speedup      = trung bình theo TỪNG LẦN CHẠY của time_BH / time_heap   (so sánh cặp)
  CI95         = 1,96 * độ lệch chuẩn / căn(số lần chạy)
Chỉ dùng thư viện chuẩn (Python >= 3.10).
"""

import argparse
import csv
import math
import statistics as stt
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
HEAPS = ["bh", "fh", "fhp"]
HEAP_LABEL = {"bh": "BH", "fh": "FH", "fhp": "FHP"}
COUNTERS = ["n_insert", "n_extract", "n_decrease", "n_relax_scan", "n_compare", "n_move",
            "n_link", "n_cut", "n_cascade", "n_root_scan"]
# Các cấu hình dùng để in bảng chi tiết số phép toán (nếu có mặt trong dữ liệu)
OPS_DETAIL_TAGS = ["E3_N50k_d4", "E3_N50k_d256", "E3_N50k_d4000", "E4_adv_n4000", "E6_road_CAL"]


# ----------------------------------------------------------------------------------------
# Thống kê cơ bản
# ----------------------------------------------------------------------------------------
def mean(xs):
    return sum(xs) / len(xs) if xs else float("nan")


def stdev(xs):
    return stt.stdev(xs) if len(xs) > 1 else 0.0


def ci95(xs):
    return 1.96 * stdev(xs) / math.sqrt(len(xs)) if len(xs) > 1 else 0.0


def theory_unit(heap, n, m):
    """Mẫu số của mô hình lý thuyết: (n+m) log2 n cho BH, m + n log2 n cho Fibonacci Heap."""
    lg = math.log2(n)
    return (n + m) * lg if heap == "bh" else m + n * lg


# ----------------------------------------------------------------------------------------
# Đọc dữ liệu và tính đại lượng
# ----------------------------------------------------------------------------------------
def read_raw(raw_dir):
    """Trả về {tag: {heap: [row, ...]}} với row là dict đã đổi số, sắp theo run."""
    data = {}
    for path in sorted(raw_dir.glob("*.csv")):
        with open(path, encoding="utf-8", newline="") as f:
            for r in csv.DictReader(f):
                row = {"tag": r["tag"], "graph_type": r["graph_type"], "heap": r["heap"], "run": int(r["run"]),
                       "source": int(r["source"]), "time_ms": float(r["time_ms"]), "avg_deg": float(r["avg_deg"]),
                       "n": int(r["n"]), "m": int(r["m"]), "reached": int(r["reached"]),
                       "heap_bytes_peak": int(r["heap_bytes_peak"]), "graph_bytes": int(r["graph_bytes"]),
                       "proc_peak_mb": float(r["proc_peak_mb"]), "dist_checksum": r["dist_checksum"]}
                for c in COUNTERS:
                    row[c] = int(r[c])
                data.setdefault(r["tag"], {}).setdefault(r["heap"], []).append(row)
    for by_heap in data.values():
        for rows in by_heap.values():
            rows.sort(key=lambda x: x["run"])
    return data


def summarize(tag, by_heap):
    """Tính một dòng tổng hợp cho mỗi heap của cấu hình `tag`."""
    out = []
    bh_time = {r["run"]: r["time_ms"] for r in by_heap.get("bh", [])}
    for heap in HEAPS:
        rows = by_heap.get(heap)
        if not rows:
            continue
        times = [r["time_ms"] for r in rows]
        ops = [r["n_compare"] + r["n_move"] + r["n_link"] + r["n_cut"] + r["n_cascade"] for r in rows]
        c_ops = [o / theory_unit(heap, r["n"], r["m"]) for o, r in zip(ops, rows)]
        c_time = [r["time_ms"] * 1e6 / theory_unit(heap, r["n"], r["m"]) for r in rows]
        dec = [r["n_decrease"] / r["m"] for r in rows]
        dec_th = [r["n"] * math.log(r["m"] / r["n"]) / r["m"] if r["m"] > r["n"] else 0.0 for r in rows]
        ratios = [bh_time[r["run"]] / r["time_ms"] for r in rows if r["run"] in bh_time and r["time_ms"] > 0]
        s = {
            "tag": tag, "group": tag.split("_")[0], "graph_type": rows[0]["graph_type"], "heap": heap,
            "runs": len(rows), "n": mean([r["n"] for r in rows]), "m": mean([r["m"] for r in rows]),
            "avg_deg": mean([r["avg_deg"] for r in rows]), "reached": mean([r["reached"] for r in rows]),
            "time_mean": mean(times), "time_std": stdev(times), "time_median": stt.median(times), "time_ci95": ci95(times),
            "speedup_mean": mean(ratios), "speedup_ci95": ci95(ratios),
            "ops": mean(ops), "C_ops": mean(c_ops), "C_time_ns": mean(c_time),
            "dec_ratio": mean(dec), "dec_theory": mean(dec_th),
            "heap_mb": mean([r["heap_bytes_peak"] for r in rows]) / 2**20,
            "heap_bytes_per_vertex": mean([r["heap_bytes_peak"] / r["n"] for r in rows]),
            "graph_mb": mean([r["graph_bytes"] for r in rows]) / 2**20,
            "proc_peak_mb": mean([r["proc_peak_mb"] for r in rows]),
        }
        for c in COUNTERS:
            s[c] = mean([r[c] for r in rows])
        out.append(s)
    return out


SUMMARY_COLS = ["tag", "group", "graph_type", "heap", "runs", "n", "m", "avg_deg", "reached",
                "time_mean", "time_std", "time_median", "time_ci95", "speedup_mean", "speedup_ci95"] + COUNTERS + \
               ["ops", "C_ops", "C_time_ns", "dec_ratio", "dec_theory", "heap_mb", "heap_bytes_per_vertex",
                "graph_mb", "proc_peak_mb"]


def write_summary(path, rows):
    path.parent.mkdir(parents=True, exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="") as f:
        w = csv.writer(f)
        w.writerow(SUMMARY_COLS)
        for r in rows:
            w.writerow([f"{r[c]:.6g}" if isinstance(r[c], float) else r[c] for c in SUMMARY_COLS])


# ----------------------------------------------------------------------------------------
# Hồi quy: time = a * f(n, m) + b
#   a : hằng số nhân (ns trên một đơn vị lý thuyết); b : chi phí chuẩn bị cố định (ms)
# ----------------------------------------------------------------------------------------
def regression(summary, tag_filter, label):
    out = []
    for heap in HEAPS:
        pts = [(theory_unit(heap, s["n"], s["m"]), s["time_mean"]) for s in summary
               if s["heap"] == heap and tag_filter(s["tag"])]
        if len(pts) < 3 or len({p[0] for p in pts}) < 3:
            continue
        xs, ys = zip(*pts)
        slope, intercept = stt.linear_regression(xs, ys)
        r2 = stt.correlation(xs, ys) ** 2
        out.append({"group": label, "heap": heap, "points": len(pts), "a_ns_per_unit": slope * 1e6,
                    "b_ms": intercept, "r2": r2})
    return out


# ----------------------------------------------------------------------------------------
# Ghi file .dat (pgfplots) và .tex (bảng)
# ----------------------------------------------------------------------------------------
def write_dat(path, header, rows):
    path.parent.mkdir(parents=True, exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write(" ".join(header) + "\n")
        for r in rows:
            f.write(" ".join("nan" if (isinstance(v, float) and math.isnan(v)) else
                             (f"{v:.6g}" if isinstance(v, float) else str(v)) for v in r) + "\n")


def tex_int(x):
    """Số nguyên có nhóm nghìn bằng dấu cách mảnh: 1\\,234\\,567."""
    return f"{int(round(x)):,}".replace(",", "\\,")


def tex_f(x, nd=2):
    # dấu thập phân là dấu phẩy, thống nhất với phần văn bản của báo cáo (file .dat vẫn dùng dấu chấm cho pgfplots)
    return "--" if x is None or (isinstance(x, float) and math.isnan(x)) else f"{x:.{nd}f}".replace(".", ",")


def write_tex(path, header, rows, colspec):
    path.parent.mkdir(parents=True, exist_ok=True)
    lines = [f"\\begin{{tabular}}{{{colspec}}}", "\\toprule", " & ".join(header) + " \\\\", "\\midrule"]
    lines += [" & ".join(r) + " \\\\" for r in rows]
    lines += ["\\bottomrule", "\\end{tabular}"]
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")


def by_tag(summary):
    """{tag: {heap: summary_row}} giữ thứ tự xuất hiện."""
    d = {}
    for s in summary:
        d.setdefault(s["tag"], {})[s["heap"]] = s
    return d


def any_heap(h):
    return h.get("bh") or h.get("fh") or h.get("fhp")


def time_cells(h):
    """Các ô thời gian 'trung bình ± CI' của 3 heap cho bảng .tex."""
    cells = []
    for hp in HEAPS:
        s = h.get(hp)
        cells.append("--" if not s else f"{tex_f(s['time_mean'], 2)} $\\pm$ {tex_f(s['time_ci95'], 2)}")
    return cells


def dat_time_row(x, h):
    """Một dòng .dat: x m bh bh_ci fh fh_ci fhp fhp_ci."""
    a = any_heap(h)
    row = [x, a["m"]]
    for hp in HEAPS:
        s = h.get(hp)
        row += [s["time_mean"], s["time_ci95"]] if s else [float("nan"), float("nan")]
    return row


DAT_TIME_HEADER = ["x", "m", "bh", "bh_ci", "fh", "fh_ci", "fhp", "fhp_ci"]


def build_outputs(summary, plot_dir, table_dir):
    tags = by_tag(summary)
    written = []

    def dat(name, header, rows):
        if rows:
            write_dat(plot_dir / name, header, rows)
            written.append(name)

    def tex(name, header, rows, colspec):
        if rows:
            write_tex(table_dir / name, header, rows, colspec)
            written.append(name)

    # ---- E2: đồ thị thưa, n tăng dần ----
    e2 = sorted([t for t in tags if t.startswith("E2_")], key=lambda t: any_heap(tags[t])["n"])
    dat("E2_time.dat", ["n"] + DAT_TIME_HEADER[1:], [dat_time_row(any_heap(tags[t])["n"], tags[t]) for t in e2])
    dat("E2_C.dat", ["n", "bh_cops", "fh_cops", "fhp_cops", "bh_ctime", "fh_ctime", "fhp_ctime"],
        [[any_heap(tags[t])["n"]] + [tags[t][hp]["C_ops"] if hp in tags[t] else float("nan") for hp in HEAPS] +
         [tags[t][hp]["C_time_ns"] if hp in tags[t] else float("nan") for hp in HEAPS] for t in e2])
    tex("tab_E2.tex", ["$n$", "$m$", "BH (ms)", "FH (ms)", "FHP (ms)", "$C_{ops}$ BH", "$C_{ops}$ FH", "$C_{ops}$ FHP"],
        [[tex_int(any_heap(tags[t])["n"]), tex_int(any_heap(tags[t])["m"])] + time_cells(tags[t]) +
         [tex_f(tags[t][hp]["C_ops"], 3) if hp in tags[t] else "--" for hp in HEAPS] for t in e2], "rrcccrrr")

    # ---- E3: quét mật độ (một bảng cho mỗi N) ----
    for prefix in sorted({t.rsplit("_", 1)[0] for t in tags if t.startswith("E3_")}):
        ts = sorted([t for t in tags if t.startswith(prefix + "_")], key=lambda t: any_heap(tags[t])["avg_deg"])
        dat(f"{prefix}_time.dat", ["d"] + DAT_TIME_HEADER[1:], [dat_time_row(any_heap(tags[t])["avg_deg"], tags[t]) for t in ts])
        dat(f"{prefix}_ops.dat", ["d", "m", "bh", "fh", "fhp"],
            [[any_heap(tags[t])["avg_deg"], any_heap(tags[t])["m"]] + [tags[t][hp]["ops"] if hp in tags[t] else float("nan") for hp in HEAPS] for t in ts])
        dat(f"{prefix}_dec.dat", ["d", "m", "dec", "dec_ratio", "dec_theory"],
            [[any_heap(tags[t])["avg_deg"], any_heap(tags[t])["m"], any_heap(tags[t])["n_decrease"],
              any_heap(tags[t])["dec_ratio"], any_heap(tags[t])["dec_theory"]] for t in ts])
        tex(f"tab_{prefix}.tex", ["$d$", "$m$", "BH (ms)", "FH (ms)", "FHP (ms)", "decrease-key/$m$ (\\%)", "dự báo (\\%)"],
            [[tex_f(any_heap(tags[t])["avg_deg"], 1), tex_int(any_heap(tags[t])["m"])] + time_cells(tags[t]) +
             [tex_f(100 * any_heap(tags[t])["dec_ratio"], 2), tex_f(100 * any_heap(tags[t])["dec_theory"], 2)] for t in ts], "rrcccrr")

    # ---- E4: đối kháng đầy đủ ----
    e4 = sorted([t for t in tags if t.startswith("E4_")], key=lambda t: any_heap(tags[t])["n"])
    dat("E4_time.dat", ["n"] + DAT_TIME_HEADER[1:], [dat_time_row(any_heap(tags[t])["n"], tags[t]) for t in e4])
    dat("E4_ops.dat", ["n", "m", "bh", "fh", "fhp"],
        [[any_heap(tags[t])["n"], any_heap(tags[t])["m"]] + [tags[t][hp]["ops"] if hp in tags[t] else float("nan") for hp in HEAPS] for t in e4])
    tex("tab_E4.tex", ["$n$", "$m$", "BH (ms)", "FH (ms)", "FHP (ms)", "số decrease-key", "ops BH", "ops FH"],
        [[tex_int(any_heap(tags[t])["n"]), tex_int(any_heap(tags[t])["m"])] + time_cells(tags[t]) +
         [tex_int(any_heap(tags[t])["n_decrease"]), tex_int(tags[t]["bh"]["ops"]) if "bh" in tags[t] else "--",
          tex_int(tags[t]["fh"]["ops"]) if "fh" in tags[t] else "--"] for t in e4], "rrcccrrr")

    # ---- E5: đối kháng dạng dải (x = k lấy từ tên tag E5_band_k<k>) ----
    def band_k(t):
        return int(t.rsplit("k", 1)[1])
    e5 = sorted([t for t in tags if t.startswith("E5_")], key=band_k)
    dat("E5_time.dat", ["k"] + DAT_TIME_HEADER[1:], [dat_time_row(band_k(t), tags[t]) for t in e5])
    tex("tab_E5.tex", ["$k$", "$m$", "BH (ms)", "FH (ms)", "FHP (ms)", "số decrease-key"],
        [[str(band_k(t)), tex_int(any_heap(tags[t])["m"])] + time_cells(tags[t]) + [tex_int(any_heap(tags[t])["n_decrease"])] for t in e5], "rrcccr")

    # ---- E6: dữ liệu thực ----
    e6 = sorted([t for t in tags if t.startswith("E6_")], key=lambda t: any_heap(tags[t])["n"])
    dat("E6_time.dat", ["n"] + DAT_TIME_HEADER[1:], [dat_time_row(any_heap(tags[t])["n"], tags[t]) for t in e6])
    tex("tab_E6.tex", ["Bộ dữ liệu", "$n$", "$m$", "BH (ms)", "FH (ms)", "FHP (ms)", "FH/BH"],
        [[t[3:].replace("_", "\\_"), tex_int(any_heap(tags[t])["n"]), tex_int(any_heap(tags[t])["m"])] + time_cells(tags[t]) +
         [tex_f(tags[t]["fh"]["time_mean"] / tags[t]["bh"]["time_mean"], 2) if "fh" in tags[t] and "bh" in tags[t] else "--"] for t in e6], "lrrcccr")
    dat("mem.dat", ["n", "bh_mb", "fh_mb", "fhp_mb", "bh_bpv", "fh_bpv", "fhp_bpv", "graph_mb"],
        [[any_heap(tags[t])["n"]] + [tags[t][hp]["heap_mb"] if hp in tags[t] else float("nan") for hp in HEAPS] +
         [tags[t][hp]["heap_bytes_per_vertex"] if hp in tags[t] else float("nan") for hp in HEAPS] +
         [any_heap(tags[t])["graph_mb"]] for t in e6])
    tex("tab_mem.tex", ["Bộ dữ liệu", "$n$", "BH (B/đỉnh)", "FH (B/đỉnh)", "FHP (B/đỉnh)", "BH (MB)", "FH (MB)", "FHP (MB)", "CSR (MB)"],
        [[t[3:].replace("_", "\\_"), tex_int(any_heap(tags[t])["n"])] +
         [tex_f(tags[t][hp]["heap_bytes_per_vertex"], 1) if hp in tags[t] else "--" for hp in HEAPS] +
         [tex_f(tags[t][hp]["heap_mb"], 1) if hp in tags[t] else "--" for hp in HEAPS] + [tex_f(any_heap(tags[t])["graph_mb"], 1)] for t in e6], "lrrrrrrrr")

    # ---- Bảng chi tiết số phép toán cho vài cấu hình tiêu biểu ----
    detail_rows = []
    for t in OPS_DETAIL_TAGS:
        for hp in HEAPS:
            if t in tags and hp in tags[t]:
                s = tags[t][hp]
                detail_rows.append([t.replace("_", "\\_"), HEAP_LABEL[hp]] + [tex_int(s[c]) for c in
                                   ["n_insert", "n_extract", "n_decrease", "n_compare", "n_move", "n_link", "n_cut", "n_cascade", "n_root_scan"]])
    tex("tab_opsdetail.tex", ["Cấu hình", "Heap", "insert", "extract", "decrease", "so sánh", "đổi chỗ", "link", "cut", "cascade", "duyệt gốc"],
        detail_rows, "llrrrrrrrrr")

    # ---- Hồi quy ----
    reg = regression(summary, lambda t: t.startswith("E2_"), "E2 (đồ thị ngẫu nhiên thưa)")
    reg += regression(summary, lambda t: t.startswith("E6_road_"), "E6 (đường bộ thật)")
    tex("tab_regression.tex", ["Nhóm dữ liệu", "Heap", "Số điểm", "$a$ (ns/đơn vị)", "$b$ (ms)", "$R^2$"],
        [[r["group"].replace("_", "\\_"), HEAP_LABEL[r["heap"]], str(r["points"]), tex_f(r["a_ns_per_unit"], 2),
          tex_f(r["b_ms"], 2), tex_f(r["r2"], 4)] for r in reg], "llrrrr")
    return written, reg


def main():
    for s in (sys.stdout, sys.stderr):
        try:
            s.reconfigure(encoding="utf-8", errors="replace")
        except AttributeError:
            pass
    ap = argparse.ArgumentParser(description="Tổng hợp kết quả thực nghiệm")
    ap.add_argument("--quick", action="store_true", help="dùng results/raw_quick và ghi ra results/*_quick")
    args = ap.parse_args()
    if args.quick:
        raw_dir = ROOT / "results" / "raw_quick"
        summary_path = ROOT / "results" / "summary_quick.csv"
        reg_path = ROOT / "results" / "regression_quick.csv"
        plot_dir, table_dir = ROOT / "results" / "plot_quick", ROOT / "results" / "tables_quick"
    else:
        raw_dir = ROOT / "results" / "raw"
        summary_path = ROOT / "results" / "summary.csv"
        reg_path = ROOT / "results" / "regression.csv"
        plot_dir, table_dir = ROOT / "report" / "plot", ROOT / "report" / "tables"

    data = read_raw(raw_dir)
    if not data:
        print(f"Khong co du lieu trong {raw_dir}")
        return 1
    summary = []
    for tag in sorted(data):
        by_heap = data[tag]
        # Kiểm tra nhất quán: mọi heap cùng số lần chạy và cùng checksum ở từng lần chạy
        runs = {len(v) for v in by_heap.values()}
        sums = {}
        for hp, rows in by_heap.items():
            for r in rows:
                sums.setdefault(r["run"], set()).add(r["dist_checksum"])
        bad = sum(1 for s in sums.values() if len(s) > 1)
        print(f"{tag:18s} heaps={sorted(by_heap)} so lan chay={sorted(runs)} dong lech checksum={bad}")
        summary += summarize(tag, by_heap)

    write_summary(summary_path, summary)
    written, reg = build_outputs(summary, plot_dir, table_dir)
    with open(reg_path, "w", encoding="utf-8", newline="") as f:
        w = csv.writer(f)
        w.writerow(["group", "heap", "points", "a_ns_per_unit", "b_ms", "r2"])
        for r in reg:
            w.writerow([r["group"], r["heap"], r["points"], f"{r['a_ns_per_unit']:.6g}", f"{r['b_ms']:.6g}", f"{r['r2']:.6g}"])
    print(f"Da ghi {summary_path} ({len(summary)} dong), {reg_path}, va {len(written)} file .dat/.tex: {', '.join(written)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
