"""
run_experiments.py — Chạy toàn bộ thực nghiệm khai báo trong benchmark/experiments.json.

Mỗi cấu hình gọi một lần `bin/benchmark ...` (3 heap, nhiều lần chạy) và ghi CSV thô vào
results/raw/<tag>.csv, log vào results/logs/<tag>.log.

CÁCH CHẠY (từ thư mục gốc dự án):
  python benchmark/run_experiments.py --list                 liệt kê cấu hình và trạng thái (xong/chưa)
  python benchmark/run_experiments.py --only E2              chỉ chạy các cấu hình có tag bắt đầu bằng "E2"
  python benchmark/run_experiments.py --only E3,E4           nhiều tiền tố, cách nhau dấu phẩy
  python benchmark/run_experiments.py --only =E3_N50k_d4     "=" ở đầu: khớp chính xác tên (không lấy E3_N50k_d4000)
  python benchmark/run_experiments.py --quick                chạy nhanh 3 lần/cấu hình, ghi vào results/raw_quick/
  python benchmark/run_experiments.py --force --only E6      chạy lại cả cấu hình đã xong

CHẠY TIẾP ĐƯỢC: trước mỗi cấu hình, đếm số lần chạy đã có trong CSV; đủ thì bỏ qua; thiếu thì
xóa CSV dở dang và chạy lại từ đầu (đơn giản, tránh lẫn seed giữa các đợt).
Chỉ dùng thư viện chuẩn của Python (>= 3.10).
"""

import argparse
import csv
import ctypes
import json
import os
import platform
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
EXE = ROOT / "bin" / ("benchmark.exe" if sys.platform == "win32" else "benchmark")
CONFIG = Path(__file__).resolve().parent / "experiments.json"
SEED = 2026          # seed cố định cho mọi cấu hình (ghi trong báo cáo)
HEAPS = "bh,fh,fhp"
QUICK_RUNS = 3


def stamp():
    return time.strftime("[%H:%M:%S]")


def count_runs(csv_path, heaps=3):
    """Số lần chạy ĐẦY ĐỦ (đủ dòng của cả 3 heap) đã có trong file CSV; 0 nếu chưa có file."""
    if not csv_path.exists():
        return 0
    per_run = {}
    try:
        with open(csv_path, encoding="utf-8", newline="") as f:
            for row in csv.DictReader(f):
                per_run[row["run"]] = per_run.get(row["run"], 0) + 1
    except (OSError, KeyError):
        return 0
    return sum(1 for c in per_run.values() if c >= heaps)


def build_command(cfg, out_csv, runs):
    """Ghép tham số dòng lệnh cho `benchmark` từ một cấu hình."""
    cmd = [str(EXE), "--type", cfg["type"], "--runs", str(runs), "--seed", str(SEED),
           "--heaps", HEAPS, "--out", str(out_csv), "--tag", cfg["tag"]]
    if cfg["type"] == "file":
        cmd += ["--input", str(ROOT / cfg["input"])]
    else:
        cmd += ["--n", str(cfg["n"])]
    if "m" in cfg:
        cmd += ["--m", str(cfg["m"])]
    if "k" in cfg:
        cmd += ["--k", str(cfg["k"])]
    if cfg.get("regen"):
        cmd += ["--regen", "1"]
    return cmd


def total_ram_gb():
    """Dung lượng RAM của máy (GB); None nếu không xác định được."""
    try:
        if sys.platform == "win32":
            class MemStatus(ctypes.Structure):
                _fields_ = [("dwLength", ctypes.c_ulong), ("dwMemoryLoad", ctypes.c_ulong),
                            ("ullTotalPhys", ctypes.c_ulonglong), ("ullAvailPhys", ctypes.c_ulonglong),
                            ("ullTotalPageFile", ctypes.c_ulonglong), ("ullAvailPageFile", ctypes.c_ulonglong),
                            ("ullTotalVirtual", ctypes.c_ulonglong), ("ullAvailVirtual", ctypes.c_ulonglong),
                            ("ullAvailExtendedVirtual", ctypes.c_ulonglong)]
            st = MemStatus()
            st.dwLength = ctypes.sizeof(MemStatus)
            ctypes.windll.kernel32.GlobalMemoryStatusEx(ctypes.byref(st))
            return round(st.ullTotalPhys / 2**30, 1)
        with open("/proc/meminfo") as f:
            return round(int(f.readline().split()[1]) / 2**20, 1)
    except Exception:
        return None


def run_text(cmd):
    """Chạy một lệnh ngắn lấy dòng đầu của đầu ra; None nếu lỗi."""
    try:
        out = subprocess.run(cmd, capture_output=True, text=True, timeout=20, cwd=ROOT).stdout.strip()
        return out.splitlines()[0] if out else None
    except Exception:
        return None


def write_environment(path):
    """Ghi thông tin môi trường chạy thực nghiệm (đưa vào báo cáo)."""
    cpu = None
    if sys.platform == "win32":
        cpu = run_text(["powershell", "-NoProfile", "-Command", "(Get-CimInstance Win32_Processor).Name"])
    info = {
        "date": time.strftime("%Y-%m-%d %H:%M:%S"),
        "cpu": cpu or platform.processor(),
        "cpu_logical_cores": os.cpu_count(),
        "ram_gb": total_ram_gb(),
        "os": platform.platform(),
        "python": platform.python_version(),
        "gcc": run_text(["gcc", "--version"]),
        "compile_flags": "-O2 -std=c11 -Wall -Wextra -static",
        "git_commit": run_text(["git", "rev-parse", "HEAD"]),
        "seed": SEED,
    }
    path.parent.mkdir(parents=True, exist_ok=True)
    with open(path, "w", encoding="utf-8") as f:
        json.dump(info, f, ensure_ascii=False, indent=2)
    return info


def run_one(cfg, raw_dir, log_dir, runs):
    """Chạy một cấu hình; trả về True nếu thành công."""
    out_csv = raw_dir / (cfg["tag"] + ".csv")
    log_path = log_dir / (cfg["tag"] + ".log")
    if out_csv.exists():
        out_csv.unlink()                       # xóa kết quả dở dang
    cmd = build_command(cfg, out_csv, runs)
    print(f"{stamp()} === {cfg['tag']}: benchmark {' '.join(cmd[1:])}", flush=True)
    t0 = time.time()
    with open(log_path, "w", encoding="utf-8") as log:
        p = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                             encoding="utf-8", errors="replace", bufsize=1, cwd=ROOT)
        last_print = 0.0
        for line in p.stdout:
            kind = line.split(" ", 1)[0]
            if kind == "RUN":                  # dữ liệu đã có trong CSV, không ghi vào log
                continue
            log.write(line)
            if kind == "PROGRESS":
                continue
            show = line.rstrip()[:150] + (" ..." if kind == "GRAPH" else "")
            # LOG tiến độ từng lần chạy: in tối đa mỗi 5 giây một dòng cho gọn màn hình
            if kind == "LOG" and "[run " in line and time.time() - last_print < 5 and "/" in line:
                done_all = line.split("[run ")[1].split("]")[0].split("/")
                if done_all[0] != done_all[1]:
                    continue
            last_print = time.time()
            print(f"{stamp()}   {show}", flush=True)
        p.wait()
    ok = p.returncode == 0 and count_runs(out_csv) == runs
    print(f"{stamp()} {'XONG' if ok else 'LOI (ma thoat %d)' % p.returncode}: {cfg['tag']} sau {time.time() - t0:.0f} s", flush=True)
    return ok


def main():
    for s in (sys.stdout, sys.stderr):
        try:
            s.reconfigure(encoding="utf-8", errors="replace")
        except AttributeError:
            pass
    ap = argparse.ArgumentParser(description="Chạy thực nghiệm so sánh BH / FH / FHP")
    ap.add_argument("--only", default="", help="chỉ chạy tag bắt đầu bằng một trong các tiền tố (cách nhau dấu phẩy)")
    ap.add_argument("--quick", action="store_true", help=f"chạy nhanh {QUICK_RUNS} lần/cấu hình vào results/raw_quick")
    ap.add_argument("--list", action="store_true", help="liệt kê cấu hình và trạng thái")
    ap.add_argument("--force", action="store_true", help="chạy lại cả cấu hình đã xong")
    args = ap.parse_args()

    configs = json.load(open(CONFIG, encoding="utf-8"))
    prefixes = [p for p in args.only.split(",") if p]

    def matches(tag, p):
        """Tiền tố thông thường; hoặc khớp CHÍNH XÁC nếu bắt đầu bằng '=' (ví dụ =E3_N50k_d4 không khớp E3_N50k_d4000)."""
        return tag == p[1:] if p.startswith("=") else tag.startswith(p)

    if prefixes:
        configs = [c for c in configs if any(matches(c["tag"], p) for p in prefixes)]
    raw_dir = ROOT / "results" / ("raw_quick" if args.quick else "raw")
    log_dir = ROOT / "results" / ("logs_quick" if args.quick else "logs")

    if args.list:
        for c in configs:
            want = QUICK_RUNS if args.quick else c["runs"]
            have = count_runs(raw_dir / (c["tag"] + ".csv"))
            state = "xong" if have >= want else f"chua ({have}/{want})"
            print(f"{c['tag']:18s} {c['type']:5s} {state}")
        return 0

    if not EXE.exists():
        print(f"Chua co {EXE}. Hay chay build.bat truoc.")
        return 2
    raw_dir.mkdir(parents=True, exist_ok=True)
    log_dir.mkdir(parents=True, exist_ok=True)
    env_path = ROOT / "results" / "environment.json"
    if not env_path.exists() and not args.quick:
        print(f"{stamp()} Ghi thong tin moi truong -> {env_path}")
        write_environment(env_path)

    failed, skipped, done = [], 0, 0
    t_all = time.time()
    for cfg in configs:
        want = QUICK_RUNS if args.quick else cfg["runs"]
        if cfg["type"] == "file" and not (ROOT / cfg["input"]).exists():
            print(f"{stamp()} BO QUA {cfg['tag']}: thieu file {cfg['input']}. "
                  f"Hay chay: python tools/prepare_real_data.py --all")
            failed.append(cfg["tag"])
            continue
        if not args.force and count_runs(raw_dir / (cfg["tag"] + ".csv")) >= want:
            skipped += 1
            continue
        if run_one(cfg, raw_dir, log_dir, want):
            done += 1
        else:
            failed.append(cfg["tag"])
    print(f"{stamp()} TONG KET: chay {done}, bo qua (da xong) {skipped}, loi {len(failed)} "
          f"{failed if failed else ''} - {time.time() - t_all:.0f} s")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
