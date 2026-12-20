"""
aggregate.py — Tổng hợp kết quả THÔ của benchmark thành số liệu thống kê (phần benchmark).

Đầu vào : results/raw/*.csv   (mỗi dòng = một lần chạy của một heap; do bin/benchmark ghi)
Đầu ra  : results/summary.csv     mỗi dòng = một (cấu hình, heap): trung bình, độ lệch, khoảng tin cậy...
          results/regression.csv  hằng số nhân a và chi phí chuẩn bị b từ hồi quy tuyến tính
Bảng LaTeX và số liệu biểu đồ cho báo cáo do gui/report_export/results_tables.py tạo (dùng lại các
hàm của file này).

CÁCH CHẠY (từ thư mục gốc dự án):
  python benchmark/aggregate.py             tổng hợp dữ liệu thật  (results/raw)
  python benchmark/aggregate.py --quick     tổng hợp dữ liệu chạy nhanh (results/raw_quick) -> results/*_quick.csv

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


def build_summary(raw_dir, verbose=True):
    """Đọc mọi CSV thô trong raw_dir, kiểm tra nhất quán, trả về danh sách dòng tổng hợp."""
    data = read_raw(raw_dir)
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
        if verbose:
            print(f"{tag:18s} heaps={sorted(by_heap)} so lan chay={sorted(runs)} dong lech checksum={bad}")
        summary += summarize(tag, by_heap)
    return summary


def all_regressions(summary):
    """Hai nhóm hồi quy dùng trong báo cáo: E2 (ngẫu nhiên thưa) và E6 (đường bộ thật)."""
    reg = regression(summary, lambda t: t.startswith("E2_"), "E2 (đồ thị ngẫu nhiên thưa)")
    reg += regression(summary, lambda t: t.startswith("E6_road_"), "E6 (đường bộ thật)")
    return reg


def main():
    for s in (sys.stdout, sys.stderr):
        try:
            s.reconfigure(encoding="utf-8", errors="replace")
        except AttributeError:
            pass
    ap = argparse.ArgumentParser(description="Tổng hợp kết quả thực nghiệm")
    ap.add_argument("--quick", action="store_true", help="dùng results/raw_quick và ghi ra results/*_quick.csv")
    args = ap.parse_args()
    sfx = "_quick" if args.quick else ""
    raw_dir = ROOT / "results" / ("raw" + sfx)
    summary_path = ROOT / "results" / f"summary{sfx}.csv"
    reg_path = ROOT / "results" / f"regression{sfx}.csv"

    summary = build_summary(raw_dir)
    if not summary:
        print(f"Khong co du lieu trong {raw_dir}")
        return 1
    write_summary(summary_path, summary)
    reg = all_regressions(summary)
    with open(reg_path, "w", encoding="utf-8", newline="") as f:
        w = csv.writer(f)
        w.writerow(["group", "heap", "points", "a_ns_per_unit", "b_ms", "r2"])
        for r in reg:
            w.writerow([r["group"], r["heap"], r["points"], f"{r['a_ns_per_unit']:.6g}", f"{r['b_ms']:.6g}", f"{r['r2']:.6g}"])
    print(f"Da ghi {summary_path} ({len(summary)} dong) va {reg_path}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
