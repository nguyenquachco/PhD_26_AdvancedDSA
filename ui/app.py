"""
Ứng dụng Demo Bài tập lớn: So sánh Binary Heap và Fibonacci Heap trong thuật toán Dijkstra.
Chỉ sử dụng thư viện chuẩn Python 3 (tkinter, ttk, scrolledtext, json, subprocess, threading).
Gọi chương trình lõi C độc lập `bin/dijkstra_engine.exe` để đảm bảo hiệu năng thực và dễ giải thích.
"""
import json
import os
import subprocess
import threading
import tkinter as tk
from tkinter import messagebox, scrolledtext, ttk

from presets import PRESETS, generate_random_small_graph
from visualizer import draw_benchmark_bars, draw_binary_heap, draw_fib_heap, draw_graph

ROOT_DIR = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ENGINE_EXE = os.path.join(ROOT_DIR, "bin", "dijkstra_engine.exe")
TEMP_GRAPH = os.path.join(ROOT_DIR, "bin", "_ui_graph.txt")
TEMP_TRACE = os.path.join(ROOT_DIR, "bin", "_ui_trace.json")
RESULTS_DIR = os.path.join(ROOT_DIR, "results")


class DijkstraDemoApp:
    def __init__(self, root):
        self.root = root
        self.root.title("Demo BTL CTDL&TT Nâng cao — So sánh Binary Heap vs Fibonacci Heap (Dijkstra)")
        self.root.geometry("1280x780")
        self.root.minsize(1060, 660)

        # Trạng thái mô phỏng Tab 1
        self.cur_graph = None
        self.trace_data = None
        self.step_idx = 0
        self.is_playing = False
        self.play_job = None

        # Trạng thái Benchmark Tab 2
        self.bench_running = False
        self.last_summary = None

        self._build_ui()
        # Nạp mặc định Preset 1 (Ví dụ Slide Bài giảng 12)
        self.load_selected_preset()

    def _build_ui(self):
        self.notebook = ttk.Notebook(self.root)
        self.notebook.pack(fill=tk.BOTH, expand=True, padx=6, pady=6)

        self.tab_demo = ttk.Frame(self.notebook)
        self.tab_bench = ttk.Frame(self.notebook)
        self.notebook.add(self.tab_demo, text="  1. Mô phỏng Từng bước (Đồ thị + 2 Heap)  ")
        self.notebook.add(self.tab_bench, text="  2. Thực nghiệm & So sánh Hiệu năng (Benchmark)  ")

        self._build_tab1_demo()
        self._build_tab2_bench()

    # =========================================================================
    # TAB 1: MÔ PHỎNG TỪNG BƯỚC (STEP-BY-STEP)
    # =========================================================================
    def _build_tab1_demo(self):
        # Thanh chọn đồ thị mẫu & nút điều khiển
        top_bar = ttk.Frame(self.tab_demo, padding=6)
        top_bar.pack(fill=tk.X)

        ttk.Label(top_bar, text="Đồ thị mẫu:").pack(side=tk.LEFT)
        self.preset_var = tk.StringVar(value=list(PRESETS.keys())[0])
        self.preset_combo = ttk.Combobox(
            top_bar, textvariable=self.preset_var, values=list(PRESETS.keys()),
            state="readonly", width=48
        )
        self.preset_combo.pack(side=tk.LEFT, padx=6)
        self.preset_combo.bind("<<ComboboxSelected>>", lambda _e: self.load_selected_preset())

        ttk.Button(top_bar, text="Sinh ngẫu nhiên (7 đỉnh)", command=self.load_random_small).pack(side=tk.LEFT, padx=4)
        ttk.Button(top_bar, text="Nạp lại", command=self.load_selected_preset).pack(side=tk.LEFT, padx=4)

        # Khung nội dung chính: Trái (Đồ thị + giải thích) | Phải (Binary Heap trên + Fibonacci Heap dưới)
        paned = ttk.PanedWindow(self.tab_demo, orient=tk.HORIZONTAL)
        paned.pack(fill=tk.BOTH, expand=True, padx=6, pady=4)

        left_frame = ttk.Frame(paned)
        right_frame = ttk.Frame(paned)
        paned.add(left_frame, weight=45)
        paned.add(right_frame, weight=55)

        # Canvas vẽ Đồ thị
        graph_box = ttk.LabelFrame(left_frame, text="Trạng thái Đồ thị (Dijkstra)")
        graph_box.pack(fill=tk.BOTH, expand=True, pady=(0, 6))
        self.canvas_graph = tk.Canvas(graph_box, bg="#ffffff", highlightthickness=0)
        self.canvas_graph.pack(fill=tk.BOTH, expand=True)
        self.canvas_graph.bind("<Configure>", lambda _e: self.render_current_step())

        # Khung giải thích phép toán đang thực hiện
        info_box = ttk.LabelFrame(left_frame, text="Phép toán đang thực hiện & Diễn giải từng bước")
        info_box.pack(fill=tk.X, pady=(0, 4))
        self.lbl_step_counter = ttk.Label(info_box, text="Bước 0 / 0", font=("Segoe UI", 9, "bold"))
        self.lbl_step_counter.pack(anchor="w", padx=8, pady=(4, 2))
        self.txt_explain = tk.Text(info_box, height=5, wrap=tk.WORD, font=("Segoe UI", 9), bg="#f8fafc")
        self.txt_explain.pack(fill=tk.X, padx=8, pady=(0, 6))
        self.txt_explain.config(state=tk.DISABLED)

        # Thanh nút điều khiển bước chạy
        ctrl = ttk.Frame(left_frame)
        ctrl.pack(fill=tk.X, pady=2)
        ttk.Button(ctrl, text="|< Đầu", width=8, command=self.step_first).pack(side=tk.LEFT, padx=2)
        ttk.Button(ctrl, text="<< Trước", width=10, command=self.step_prev).pack(side=tk.LEFT, padx=2)
        self.btn_play = ttk.Button(ctrl, text="▶ Tự động", width=11, command=self.toggle_play)
        self.btn_play.pack(side=tk.LEFT, padx=2)
        ttk.Button(ctrl, text="Tiếp >>", width=10, command=self.step_next).pack(side=tk.LEFT, padx=2)
        ttk.Button(ctrl, text="Cuối >|", width=8, command=self.step_last).pack(side=tk.LEFT, padx=2)

        ttk.Label(ctrl, text="Tốc độ(ms):").pack(side=tk.LEFT, padx=(10, 2))
        self.speed_var = tk.IntVar(value=850)
        ttk.Spinbox(ctrl, from_=200, to=2500, increment=150, textvariable=self.speed_var, width=6).pack(side=tk.LEFT)

        self.step_slider = ttk.Scale(left_frame, from_=0, to=0, orient=tk.HORIZONTAL, command=self._on_slider)
        self.step_slider.pack(fill=tk.X, padx=4, pady=(2, 4))

        # Bên phải: Binary Heap (trên) & Fibonacci Heap (dưới)
        right_paned = ttk.PanedWindow(right_frame, orient=tk.VERTICAL)
        right_paned.pack(fill=tk.BOTH, expand=True)

        bin_box = ttk.LabelFrame(right_paned, text="Cấu trúc 1: Binary Min-Heap (Cây + Mảng data[] / pos[])")
        fib_box = ttk.LabelFrame(right_paned, text="Cấu trúc 2: Fibonacci Heap (Rừng cây + Thế năng Φ(H))")
        right_paned.add(bin_box, weight=48)
        right_paned.add(fib_box, weight=52)

        self.canvas_bin = tk.Canvas(bin_box, bg="#ffffff", highlightthickness=0)
        self.canvas_bin.pack(fill=tk.BOTH, expand=True)
        self.canvas_bin.bind("<Configure>", lambda _e: self.render_current_step())

        self.canvas_fib = tk.Canvas(fib_box, bg="#ffffff", highlightthickness=0)
        self.canvas_fib.pack(fill=tk.BOTH, expand=True)
        self.canvas_fib.bind("<Configure>", lambda _e: self.render_current_step())

    def _run_trace_on_graph(self, graph_cfg):
        """Ghi file đồ thị tạm, gọi dijkstra_engine.exe trace và nạp file JSON kết quả."""
        self.stop_play()
        if not os.path.exists(ENGINE_EXE):
            messagebox.showerror("Thiếu file biên dịch C", f"Không tìm thấy {ENGINE_EXE}.\nHãy chạy build.bat trước!")
            return

        os.makedirs(os.path.dirname(TEMP_GRAPH), exist_ok=True)
        with open(TEMP_GRAPH, "w", encoding="utf-8") as f:
            f.write(f"{graph_cfg['num_vertices']} {len(graph_cfg['edges'])} {graph_cfg['is_directed']}\n")
            for (u, v, wt) in graph_cfg["edges"]:
                f.write(f"{u} {v} {wt}\n")

        cmd = [
            ENGINE_EXE, "trace", TEMP_GRAPH,
            str(graph_cfg["source"]), str(graph_cfg["target"]), TEMP_TRACE
        ]
        res = subprocess.run(cmd, capture_output=True, text=True, encoding="utf-8", errors="replace")
        if res.returncode != 0:
            messagebox.showerror("Lỗi chạy engine C", res.stderr or res.stdout)
            return

        with open(TEMP_TRACE, "r", encoding="utf-8") as f:
            self.trace_data = json.load(f)

        self.cur_graph = graph_cfg
        self.step_idx = 0
        max_step = max(len(self.trace_data["binary_trace"]), len(self.trace_data["fib_trace"])) - 1
        self.step_slider.config(from_=0, to=max(0, max_step))
        self.step_slider.set(0)
        self.render_current_step()

    def load_selected_preset(self):
        name = self.preset_var.get()
        if name in PRESETS:
            self._run_trace_on_graph(PRESETS[name])

    def load_random_small(self):
        g = generate_random_small_graph(num_vertices=7, density=0.45, is_directed=0)
        self._run_trace_on_graph(g)

    def _max_step_idx(self):
        if not self.trace_data:
            return 0
        return max(len(self.trace_data["binary_trace"]), len(self.trace_data["fib_trace"])) - 1

    def render_current_step(self):
        if not self.cur_graph or not self.trace_data:
            return
        b_list = self.trace_data["binary_trace"]
        f_list = self.trace_data["fib_trace"]
        b_step = b_list[min(self.step_idx, len(b_list) - 1)]
        f_step = f_list[min(self.step_idx, len(f_list) - 1)]

        # Vẽ đồ thị (dùng trạng thái Fibonacci Heap làm chuẩn hiển thị đồ thị)
        draw_graph(self.canvas_graph, self.cur_graph, f_step)
        draw_binary_heap(self.canvas_bin, b_step["bin_heap"])
        draw_fib_heap(self.canvas_fib, f_step["fib_heap"])

        total = self._max_step_idx()
        self.lbl_step_counter.config(
            text=f"Bước {self.step_idx} / {total}   |   Binary: [{b_step['op_type']}]   |   Fibonacci: [{f_step['op_type']}]"
        )
        msg = f"• Binary Heap: {b_step['op_detail']}\n• Fibonacci Heap: {f_step['op_detail']}"
        self.txt_explain.config(state=tk.NORMAL)
        self.txt_explain.delete("1.0", tk.END)
        self.txt_explain.insert(tk.END, msg)
        self.txt_explain.config(state=tk.DISABLED)

    def _on_slider(self, val):
        new_idx = int(round(float(val)))
        if new_idx != self.step_idx:
            self.step_idx = new_idx
            self.render_current_step()

    def step_first(self):
        self.stop_play()
        self.step_idx = 0
        self.step_slider.set(0)
        self.render_current_step()

    def step_prev(self):
        self.stop_play()
        if self.step_idx > 0:
            self.step_idx -= 1
            self.step_slider.set(self.step_idx)
            self.render_current_step()

    def step_next(self):
        if self.step_idx < self._max_step_idx():
            self.step_idx += 1
            self.step_slider.set(self.step_idx)
            self.render_current_step()
        else:
            self.stop_play()

    def step_last(self):
        self.stop_play()
        self.step_idx = self._max_step_idx()
        self.step_slider.set(self.step_idx)
        self.render_current_step()

    def toggle_play(self):
        if self.is_playing:
            self.stop_play()
        else:
            self.is_playing = True
            self.btn_play.config(text="⏸ Tạm dừng")
            self._auto_tick()

    def stop_play(self):
        self.is_playing = False
        if self.play_job is not None:
            self.root.after_cancel(self.play_job)
            self.play_job = None
        if hasattr(self, "btn_play"):
            self.btn_play.config(text="▶ Tự động")

    def _auto_tick(self):
        if not self.is_playing:
            return
        if self.step_idx < self._max_step_idx():
            self.step_next()
            self.play_job = self.root.after(max(150, int(self.speed_var.get())), self._auto_tick)
        else:
            self.stop_play()

    # =========================================================================
    # TAB 2: SO SÁNH HIỆU NĂNG THỰC NGHIỆM (BENCHMARK & CONSOLE)
    # =========================================================================
    def _build_tab2_bench(self):
        cfg_box = ttk.LabelFrame(self.tab_bench, text="Cấu hình Thực nghiệm (Chạy trực tiếp bằng lõi C11 -O2)", padding=8)
        cfg_box.pack(fill=tk.X, padx=6, pady=6)

        row1 = ttk.Frame(cfg_box)
        row1.pack(fill=tk.X, pady=2)

        ttk.Label(row1, text="Loại đồ thị:").pack(side=tk.LEFT)
        self.gtype_var = tk.StringVar(value="sparse_road")
        gtypes = [
            "sparse_road",
            "medium_random",
            "dense_random",
            "dense_adversarial",
        ]
        self.gtype_combo = ttk.Combobox(row1, textvariable=self.gtype_var, values=gtypes, state="readonly", width=20)
        self.gtype_combo.pack(side=tk.LEFT, padx=(4, 12))
        self.gtype_combo.bind("<<ComboboxSelected>>", self._on_gtype_changed)

        ttk.Label(row1, text="Số đỉnh V:").pack(side=tk.LEFT)
        self.v_var = tk.StringVar(value="1000")
        ttk.Entry(row1, textvariable=self.v_var, width=8).pack(side=tk.LEFT, padx=(4, 12))

        ttk.Label(row1, text="Mật độ / Bậc TB:").pack(side=tk.LEFT)
        self.param_var = tk.StringVar(value="3.5")
        ttk.Entry(row1, textvariable=self.param_var, width=8).pack(side=tk.LEFT, padx=(4, 12))

        ttk.Label(row1, text="Số nguồn TB:").pack(side=tk.LEFT)
        self.src_var = tk.StringVar(value="3")
        ttk.Entry(row1, textvariable=self.src_var, width=5).pack(side=tk.LEFT, padx=(4, 12))

        ttk.Label(row1, text="Seed:").pack(side=tk.LEFT)
        self.seed_var = tk.StringVar(value="42")
        ttk.Entry(row1, textvariable=self.seed_var, width=6).pack(side=tk.LEFT, padx=4)

        row2 = ttk.Frame(cfg_box)
        row2.pack(fill=tk.X, pady=(6, 0))
        self.btn_run_one = ttk.Button(row2, text="▶ Chạy Benchmark Đơn", command=self.run_single_bench)
        self.btn_run_one.pack(side=tk.LEFT, padx=4)
        self.btn_run_all4 = ttk.Button(row2, text="▶▶ So sánh cả 4 Dạng Đồ thị (cùng V)", command=self.run_all4_bench)
        self.btn_run_all4.pack(side=tk.LEFT, padx=4)
        self.btn_run_suite = ttk.Button(row2, text="📊 Chạy Bộ Thực nghiệm Tổng hợp (Suite → CSV)", command=self.run_suite_bench)
        self.btn_run_suite.pack(side=tk.LEFT, padx=4)
        ttk.Button(row2, text="Xóa Console", command=self.clear_console).pack(side=tk.RIGHT, padx=4)

        # Khung hiển thị: Trái (Ô Console ScrolledText) | Phải (Biểu đồ Canvas)
        body = ttk.PanedWindow(self.tab_bench, orient=tk.HORIZONTAL)
        body.pack(fill=tk.BOTH, expand=True, padx=6, pady=(0, 6))

        con_box = ttk.LabelFrame(body, text="Cửa sổ Console — Kết quả So sánh chi tiết từ Chương trình C")
        chart_box = ttk.LabelFrame(body, text="Biểu đồ Trực quan lần chạy gần nhất")
        body.add(con_box, weight=66)
        body.add(chart_box, weight=34)

        self.console = scrolledtext.ScrolledText(
            con_box, font=("Consolas", 9), bg="#0f172a", fg="#e2e8f0",
            insertbackground="#ffffff", wrap=tk.NONE
        )
        self.console.pack(fill=tk.BOTH, expand=True, padx=4, pady=4)

        self.canvas_chart = tk.Canvas(chart_box, bg="#ffffff", highlightthickness=0)
        self.canvas_chart.pack(fill=tk.BOTH, expand=True, padx=4, pady=4)
        self.canvas_chart.bind("<Configure>", lambda _e: draw_benchmark_bars(self.canvas_chart, self.last_summary))

    def _on_gtype_changed(self, _e=None):
        defaults = {
            "sparse_road": "3.5",
            "medium_random": "20.0",
            "dense_random": "0.5",
            "dense_adversarial": "1.0",
        }
        self.param_var.set(defaults.get(self.gtype_var.get(), "0.5"))

    def clear_console(self):
        self.console.delete("1.0", tk.END)

    def _append_console(self, text):
        self.console.insert(tk.END, text)
        self.console.see(tk.END)

    def _parse_summary_line(self, output):
        for line in reversed(output.splitlines()):
            if line.startswith("SUMMARY_METRICS|"):
                parts = line.split("|")[1:]
                data = {}
                for p in parts:
                    k, v = p.split("=")
                    data[k] = float(v)
                return data
        return None

    def _set_bench_buttons(self, enabled):
        state = tk.NORMAL if enabled else tk.DISABLED
        self.btn_run_one.config(state=state)
        self.btn_run_all4.config(state=state)
        self.btn_run_suite.config(state=state)

    def _run_commands_async(self, cmds):
        if self.bench_running:
            return
        if not os.path.exists(ENGINE_EXE):
            messagebox.showerror("Thiếu file biên dịch C", f"Không tìm thấy {ENGINE_EXE}.\nHãy chạy build.bat trước!")
            return

        self.bench_running = True
        self._set_bench_buttons(False)

        def worker():
            for cmd in cmds:
                self.root.after(0, self._append_console, f"\n> {' '.join(cmd)}\n")
                res = subprocess.run(cmd, capture_output=True, text=True, encoding="utf-8", errors="replace")
                out = res.stdout or ""
                if res.stderr:
                    out += "\n[STDERR]\n" + res.stderr
                summary = self._parse_summary_line(out)
                # Ẩn dòng máy đọc SUMMARY_METRICS khi in lên Console cho sạch đẹp
                clean_lines = [ln for ln in out.splitlines() if not ln.startswith("SUMMARY_METRICS|")]
                clean_text = "\n".join(clean_lines) + "\n"

                def finish_one(txt=clean_text, sm=summary):
                    self._append_console(txt)
                    if sm:
                        self.last_summary = sm
                        draw_benchmark_bars(self.canvas_chart, self.last_summary)

                self.root.after(0, finish_one)

            def finish_all():
                self.bench_running = False
                self._set_bench_buttons(True)

            self.root.after(0, finish_all)

        threading.Thread(target=worker, daemon=True).start()

    def run_single_bench(self):
        cmd = [
            ENGINE_EXE, "bench",
            self.gtype_var.get(), self.v_var.get(), self.param_var.get(),
            self.src_var.get(), self.seed_var.get()
        ]
        self._run_commands_async([cmd])

    def run_all4_bench(self):
        V = self.v_var.get()
        src = self.src_var.get()
        seed = self.seed_var.get()
        cmds = [
            [ENGINE_EXE, "bench", "sparse_road", V, "3.5", src, seed],
            [ENGINE_EXE, "bench", "medium_random", V, "20.0", src, seed],
            [ENGINE_EXE, "bench", "dense_random", V, "0.5", "1", seed],
            [ENGINE_EXE, "bench", "dense_adversarial", V, "1.0", "1", seed],
        ]
        self._run_commands_async(cmds)

    def run_suite_bench(self):
        os.makedirs(RESULTS_DIR, exist_ok=True)
        csv_path = os.path.join(RESULTS_DIR, "benchmark_suite.csv")
        self._run_commands_async([[ENGINE_EXE, "suite", csv_path]])


if __name__ == "__main__":
    root = tk.Tk()
    app = DijkstraDemoApp(root)
    root.mainloop()
