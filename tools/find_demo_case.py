"""
find_demo_case.py — Tìm đồ thị NHỎ làm cho Fibonacci Heap thực hiện cascading-cut, để demo.

Cách làm: với n tăng dần, thử nhiều seed: `graphtool gen --type small` sinh đồ thị, `trace --heap fh`
chạy Dijkstra từ đỉnh 0, rồi đếm các sự kiện trong trace. Chọn đồ thị có
    >= 1 sự kiện "cascade"  và  >= 2 sự kiện "cut"
với n nhỏ nhất (cùng n thì m nhỏ nhất, rồi trace ngắn nhất). Kết quả lưu thành:
    data/small/cascade_demo.txt         đồ thị (định dạng chuẩn)
    data/small/cascade_demo.info.json   tham số đã dùng (n, m, seed, wmax, nguồn) để tái lập

CÁCH CHẠY (từ thư mục gốc dự án; cần bin/graphtool.exe và bin/trace.exe):
  python tools/find_demo_case.py                 tìm với n từ 12 tới 20 (cần cây bậc >= 3, tức >= 8 nút cùng trong heap)
  python tools/find_demo_case.py --max-n 20 --seeds 3000
Chỉ dùng thư viện chuẩn.
"""

import argparse
import json
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
EXT = ".exe" if sys.platform == "win32" else ""
EXE = {"gen": ROOT / "bin" / ("graphtool" + EXT), "trace": ROOT / "bin" / ("trace" + EXT)}
OUT = ROOT / "data" / "small"


def run(args):
    """args[0] = "gen" -> bin/graphtool gen ...;  args[0] = "trace" -> bin/trace ... (bỏ chữ "trace")."""
    cmd = [str(EXE["gen"])] + args if args[0] == "gen" else [str(EXE["trace"])] + args[1:]
    return subprocess.run(cmd, capture_output=True, text=True, encoding="utf-8").stdout


def count_events(trace_text):
    """Đếm số sự kiện cut, cascade và tổng số dòng của trace."""
    cut = cascade = lines = 0
    for line in trace_text.splitlines():
        if not line.startswith("{"):
            continue
        lines += 1
        if line.startswith('{"ev":"cut"'):
            cut += 1
        elif line.startswith('{"ev":"cascade"'):
            cascade += 1
    return cut, cascade, lines


def main():
    for s in (sys.stdout, sys.stderr):
        try:
            s.reconfigure(encoding="utf-8", errors="replace")
        except AttributeError:
            pass
    ap = argparse.ArgumentParser(description="Tìm đồ thị nhỏ có cascading-cut")
    ap.add_argument("--min-n", type=int, default=12)
    ap.add_argument("--max-n", type=int, default=20)
    ap.add_argument("--seeds", type=int, default=300, help="số seed thử cho mỗi cặp (n, m)")
    ap.add_argument("--wmax", type=int, default=20)
    args = ap.parse_args()
    if not all(p.exists() for p in EXE.values()):
        print(f"Chua co {EXE['gen']} hoac {EXE['trace']}. Hay chay build.bat truoc.")
        return 2

    tmp = Path(tempfile.mkdtemp(prefix="demo_case_"))
    tmp_graph = tmp / "g.txt"
    best = None
    for n in range(args.min_n, args.max_n + 1):
        max_m = n * (n - 1) // 2
        for m in sorted({min(max_m, c) for c in (2 * n, 3 * n)}):
            for seed in range(1, args.seeds + 1):
                run(["gen", "--type", "small", "--n", str(n), "--m", str(m), "--seed", str(seed),
                     "--wmax", str(args.wmax), "--out", str(tmp_graph)])
                cut, cascade, lines = count_events(run(["trace", "--input", str(tmp_graph), "--heap", "fh", "--source", "0"]))
                if cascade >= 1 and cut >= 2 and (best is None or lines < best["lines"]):
                    best = {"n": n, "m": m, "seed": seed, "wmax": args.wmax, "source": 0,
                            "cut": cut, "cascade": cascade, "lines": lines}
            if best:
                break
        print(f"n = {n}: {'tim thay ' + str(best) if best else 'chua thay'}", flush=True)
        if best:
            break
    if not best:
        print("Khong tim duoc. Thu tang --max-n hoac --seeds.")
        return 1

    OUT.mkdir(parents=True, exist_ok=True)
    run(["gen", "--type", "small", "--n", str(best["n"]), "--m", str(best["m"]), "--seed", str(best["seed"]),
         "--wmax", str(best["wmax"]), "--out", str(OUT / "cascade_demo.txt")])
    with open(OUT / "cascade_demo.info.json", "w", encoding="utf-8") as f:
        json.dump(best, f, ensure_ascii=False, indent=2)
    print(f"Da luu {OUT / 'cascade_demo.txt'} (n={best['n']}, m={best['m']}, seed={best['seed']}, "
          f"{best['cut']} cut, {best['cascade']} cascade)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
