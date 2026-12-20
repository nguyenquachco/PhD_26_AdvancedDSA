"""
results_tables.py — Đọc kết quả THÔ của benchmark và tạo bảng / số liệu biểu đồ cho BÁO CÁO (phần gui).

Đầu vào : results/raw/*.csv (do bin/benchmark ghi). Phép tính thống kê (trung bình, khoảng tin cậy,
          hồi quy...) dùng lại đúng các hàm của benchmark/aggregate.py, nên số liệu trong báo cáo
          trùng khớp với results/summary.csv.
Đầu ra  : report/plot/*.dat     bảng số cho pgfplots (cột cách nhau bằng khoảng trắng)
          report/tables/*.tex   bảng LaTeX (chỉ phần tabular, chú thích để ở chương)

CÁCH CHẠY (từ thư mục gốc dự án):
  python gui/report_export/results_tables.py           dữ liệu thật -> report/plot, report/tables
  python gui/report_export/results_tables.py --quick   dữ liệu chạy nhanh -> results/plot_quick, results/tables_quick
Chỉ dùng thư viện chuẩn (Python >= 3.10).
"""

import argparse
import math
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]          # thư mục gốc dự án (file này ở gui/report_export/)
sys.path.insert(0, str(ROOT / "benchmark"))         # để import benchmark/aggregate.py
from aggregate import HEAPS, HEAP_LABEL, OPS_DETAIL_TAGS, build_summary, all_regressions   # noqa: E402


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
    reg = all_regressions(summary)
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
    ap = argparse.ArgumentParser(description="Tạo bảng và số liệu biểu đồ cho báo cáo")
    ap.add_argument("--quick", action="store_true", help="dùng results/raw_quick, ghi vào results/plot_quick, results/tables_quick")
    args = ap.parse_args()
    if args.quick:
        raw_dir, plot_dir, table_dir = ROOT / "results" / "raw_quick", ROOT / "results" / "plot_quick", ROOT / "results" / "tables_quick"
    else:
        raw_dir, plot_dir, table_dir = ROOT / "results" / "raw", ROOT / "report" / "plot", ROOT / "report" / "tables"
    summary = build_summary(raw_dir, verbose=False)
    if not summary:
        print(f"Khong co du lieu trong {raw_dir}")
        return 1
    written, _ = build_outputs(summary, plot_dir, table_dir)
    print(f"Da ghi {len(written)} file .dat/.tex vao {plot_dir} va {table_dir}: {', '.join(written)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
