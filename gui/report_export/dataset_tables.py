"""
dataset_tables.py — Sinh bảng LaTeX và số liệu biểu đồ mô tả các bộ dữ liệu THỰC cho báo cáo.

Đọc resources/*.info.json (do tools/prepare_real_data.py tạo) và ghi:
  report/tables/tab_datasets.tex    đặc tính từng bộ dữ liệu (n, m, bậc, trọng số, dung lượng)
  report/tables/tab_cleaning.tex    số lỗi/số phần tử đã xử lý ở từng bước làm sạch B1-B5
  report/plot/deg_hist.dat          phân bố bậc (phần trăm số đỉnh theo khoảng lũy thừa 2) cho pgfplots
Mọi con số trong báo cáo về dữ liệu thực đều lấy từ đây nên truy được về file .info.json.
Chạy (từ thư mục gốc dự án): python gui/report_export/dataset_tables.py      Chỉ dùng thư viện chuẩn.
"""

import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]      # thư mục gốc dự án (file này ở gui/report_export/)
BINS = ["1", "2-3", "4-7", "8-15", "16-31", "32-63", "64-127", "128-255"]
SHOW = ["road-NY", "road-CAL", "road-USA", "openflights"]          # các bộ vẽ trong biểu đồ phân bố bậc
TITLE = {"road-NY": "New York City", "road-COL": "Colorado", "road-CAL": "California + Nevada", "road-LKS": "Vùng Ngũ Đại Hồ",
         "road-E": "Miền Đông Mỹ", "road-W": "Miền Tây Mỹ", "road-CTR": "Miền Trung Mỹ", "road-USA": "Toàn nước Mỹ",
         "openflights": "Mạng đường bay (OpenFlights)"}
THIN = r"\,"      # khoảng cách mảnh của LaTeX để nhóm nghìn: 1\,234\,567


def num(x):
    return f"{int(x):,}".replace(",", THIN)


def load():
    infos = {}
    for p in sorted((ROOT / "resources").glob("*.info.json")):
        d = json.loads(p.read_text(encoding="utf-8"))
        infos[p.stem.rsplit("_", 1)[0]] = d
    return dict(sorted(infos.items(), key=lambda kv: kv[1]["stats"]["n"]))


def write_tabular(path, header, rows, colspec):
    path.parent.mkdir(parents=True, exist_ok=True)
    lines = [r"\begin{tabular}{" + colspec + "}", r"\toprule", " & ".join(header) + r" \\", r"\midrule"]
    lines += [" & ".join(r) + r" \\" for r in rows] + [r"\bottomrule", r"\end{tabular}"]
    path.write_text("\n".join(lines) + "\n", encoding="utf-8", newline="\n")


def main():
    for s in (sys.stdout, sys.stderr):
        try:
            s.reconfigure(encoding="utf-8", errors="replace")
        except AttributeError:
            pass
    infos = load()
    if not infos:
        print("Khong co file resources/*.info.json")
        return 1
    rows = []
    for key, d in infos.items():
        st = d["stats"]
        unit = "km" if key == "openflights" else "0,1 m"
        rows.append([r"\code{" + key + "}", TITLE.get(key, key), num(st["n"]), num(st["m"]), f"{st['avg_degree']:.2f}".replace(".", ","),
                     str(st["degree_max"]), num(st["weight_median"]), num(st["weight_max"]),
                     f"{d['output_mb']:.1f}".replace(".", ",")])
    write_tabular(ROOT / "report/tables/tab_datasets.tex",
                  ["Bộ dữ liệu", "Vùng", "$n$", "$m$", "Bậc TB", "Bậc max", "Trọng số trung vị", "Trọng số max", "MB"], rows, "llrrrrrrr")

    rows = []
    for key, d in infos.items():
        c = d["cleaning"]
        rows.append([r"\code{" + key + "}", num(c["input_arcs"]), num(c["B1_vertices_bad_coord"]), num(c["B2_self_loops_removed"]),
                     num(c["B3_parallel_or_reverse_arcs_merged"]), num(c["B3_edges_only_one_direction"]),
                     num(c["B4_weight_nonpositive_fixed"] + c["B4_weight_shorter_than_straight_line_fixed"]),
                     num(c["B5_components"]), num(c["B5_vertices_removed"]), num(c["output_edges"])])
    write_tabular(ROOT / "report/tables/tab_cleaning.tex",
                  ["Bộ dữ liệu", "Cung gốc", "B1", "B2", "B3a", "B3b", "B4", "B5a", "B5b", "Cạnh còn lại"], rows, "lrrrrrrrrr")

    out = ["bin " + " ".join(k.replace("-", "") for k in SHOW)]
    for i, b in enumerate(BINS):
        vals = []
        for k in SHOW:
            st = infos[k]["stats"] if k in infos else None
            vals.append(f"{100 * st['degree_histogram'].get(b, 0) / st['n']:.3f}" if st else "nan")
        out.append(f"b{i} " + " ".join(vals))       # nhãn ký hiệu b0..b7 (pgfplots: symbolic x coords)
    p = ROOT / "report/plot/deg_hist.dat"
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text("\n".join(out) + "\n", encoding="utf-8", newline="\n")
    print(f"Da ghi tab_datasets.tex, tab_cleaning.tex ({len(infos)} bo du lieu) va plot/deg_hist.dat")
    return 0


if __name__ == "__main__":
    sys.exit(main())
