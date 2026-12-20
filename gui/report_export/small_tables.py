"""
small_tables.py — Chạy `bin/trace` trên các đồ thị nhỏ với cả ba heap và sinh bảng LaTeX tóm tắt.

Mục đích: cho phần "Hoạt động của phần mềm ở các bộ dữ liệu nhỏ" trong báo cáo (Chương 4): với mỗi đồ thị
nhỏ, ba heap phải cho CÙNG mảng khoảng cách, và các bộ đếm thao tác cho thấy sự khác nhau về cách làm việc
(Binary Heap đổi chỗ; Fibonacci Heap ghép cây, cắt, cắt dây chuyền).

Ghi: report/tables/tab_small.tex. Chạy (từ thư mục gốc dự án): python gui/report_export/small_tables.py
Chỉ dùng thư viện chuẩn.
"""

import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]      # thư mục gốc dự án (file này ở gui/report_export/)
EXE = ROOT / "bin" / ("trace.exe" if sys.platform == "win32" else "trace")
GRAPHS = [("giao_trinh", "Giáo trình (6 đỉnh)"), ("nho_thua", "Thưa (8 đỉnh)"), ("nho_trung_binh", "Trung bình (10 đỉnh)"),
          ("nho_day", "Dày (12 đỉnh)"), ("doi_khang_8", "Đối kháng (8 đỉnh)"), ("cascade_demo", "Có cắt dây chuyền (12 đỉnh)")]
HEAPS = [("bh", "BH"), ("fh", "FH"), ("fhp", "FHP")]


def run(graph, heap):
    out = subprocess.run([str(EXE), "--input", str(ROOT / "data" / "small" / (graph + ".txt")), "--heap", heap,
                          "--source", "0"], capture_output=True, text=True, encoding="utf-8").stdout
    events = [json.loads(line) for line in out.splitlines() if line.startswith("{")]
    return next(e for e in events if e["ev"] == "done")


def main():
    for s in (sys.stdout, sys.stderr):
        try:
            s.reconfigure(encoding="utf-8", errors="replace")
        except AttributeError:
            pass
    lines = [r"\begin{tabular}{llrrrrrrrr}", r"\toprule",
             r"Đồ thị & Heap & insert & extract & decrease & so sánh & đổi chỗ & link & cut & cascade \\", r"\midrule"]
    ok = True
    for gi, (g, label) in enumerate(GRAPHS):
        res = {h: run(g, h) for h, _ in HEAPS}
        same = len({json.dumps(r["dist"]) for r in res.values()}) == 1
        ok &= same
        for hi, (h, hl) in enumerate(HEAPS):
            o = res[h]["ops"]
            first = (r"\multirow{3}{*}{" + label + "}") if hi == 0 else ""
            lines.append(f"{first} & {hl} & {o['insert']} & {o['extract']} & {o['decrease']} & {o['compare']} & {o['move']} & "
                         f"{o['link']} & {o['cut']} & {o['cascade']} " + r"\\")
        if gi < len(GRAPHS) - 1:
            lines.append(r"\midrule")
        print(f"{g:16s} dist giong nhau giua 3 heap: {same}; d = {res['bh']['dist']}")
    lines += [r"\bottomrule", r"\end{tabular}"]
    p = ROOT / "report" / "tables" / "tab_small.tex"
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text("\n".join(lines) + "\n", encoding="utf-8", newline="\n")
    print("Da ghi", p, "| tat ca khop:", ok)
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
