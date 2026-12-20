"""
app.py — Điểm khởi động của phần mềm demo: so sánh Binary Heap và Fibonacci Heap trong Dijkstra.

Chạy:   python gui/app.py          (hoặc nhấp đúp run_demo.bat)
Ba tab:
  1. Mô phỏng từng bước  — xem Dijkstra và các thao tác trên heap ở đồ thị nhỏ.
  2. Thực nghiệm hiệu năng — đặt tham số, sinh/đọc đồ thị, chạy đo, xem đặc tính đồ thị và log tiến độ.
  3. Kết quả tổng hợp    — xem kết quả đã chạy sẵn (results/summary.csv).
Chỉ dùng thư viện chuẩn của Python (Tkinter có sẵn trong bộ cài python.org).

Tùy chọn kiểm tra/chụp ảnh:  python gui/app.py --screenshots THU_MUC   tự chụp ảnh từng tab rồi thoát.
"""

import sys
import tkinter as tk
from pathlib import Path
from tkinter import messagebox, ttk

sys.path.insert(0, str(Path(__file__).resolve().parent))   # để import các module cùng thư mục

from engine_runner import app_root, find_engine, missing_programs
from tab_bench import BenchTab
from tab_demo import DemoTab
from tab_results import ResultsTab


def main():
    try:                                                     # chữ không bị mờ trên màn hình độ phân giải cao (Windows)
        import ctypes
        ctypes.windll.shcore.SetProcessDpiAwareness(1)
    except Exception:
        pass
    root = tk.Tk()
    root.title("So sánh Binary Heap và Fibonacci Heap trong thuật toán Dijkstra — Nhóm 12")
    root.geometry("1320x860")
    root.minsize(1100, 720)

    missing = missing_programs()
    if missing:
        messagebox.showwarning("Thiếu chương trình C",
                               "Không tìm thấy: " + ", ".join(f"bin/{p}.exe" for p in missing) +
                               ".\nHãy chạy build.bat (cần gcc) để biên dịch, hoặc chép các tệp đó vào thư mục bin.")
    nb = ttk.Notebook(root)
    nb.pack(fill="both", expand=True)
    tabs = {"demo": DemoTab(nb), "bench": BenchTab(nb), "results": ResultsTab(nb)}
    nb.add(tabs["demo"], text="  1. Mô phỏng từng bước  ")
    nb.add(tabs["bench"], text="  2. Thực nghiệm hiệu năng  ")
    nb.add(tabs["results"], text="  3. Kết quả tổng hợp  ")
    engine = find_engine("benchmark")
    ttk.Label(root, text=f"Chương trình C: {engine.parent if engine else '(chưa có)'}   |   Thư mục dự án: {app_root()}",
              foreground="#666", font=("Segoe UI", 8)).pack(side="bottom", anchor="w", padx=6)

    if "--screenshots" in sys.argv:
        from snapshot import run_screenshot_session
        out = Path(sys.argv[sys.argv.index("--screenshots") + 1])
        root.after(500, lambda: run_screenshot_session(root, nb, tabs, out))
    root.mainloop()


if __name__ == "__main__":
    main()
