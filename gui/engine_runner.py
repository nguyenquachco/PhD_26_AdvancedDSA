"""
engine_runner.py — Gọi các chương trình C trong bin/ và đọc đầu ra của chúng theo từng dòng.

Giao diện KHÔNG tự cài lại thuật toán: mọi tính toán do các chương trình C làm:
  bin/benchmark  (phần benchmark)  đo hiệu năng, gửi từng kết quả thô (Tab 2)
  bin/trace      (gui/trace)       chạy Dijkstra từng bước bằng các heap của lõi, in trạng thái thô (Tab 1)
  bin/graphtool  (phần tools)      sinh đồ thị nhỏ ngẫu nhiên (Tab 1)
Mô hình giao tiếp:
  - chạy chương trình như một tiến trình con, stdout là các dòng văn bản có tiền tố
      LOG <văn bản>          PROGRESS <đã xong> <tổng>      GRAPH {json}      RUN {json}
      DONE <văn bản>         ERROR <văn bản>
    (riêng bin/trace in thẳng các dòng JSON, bắt đầu bằng '{');
  - MỘT luồng (thread) riêng đọc từng dòng rồi đẩy vào hàng đợi queue.Queue;
  - luồng giao diện lấy hàng đợi mỗi ~100 ms bằng root.after().
TẠI SAO thread + queue: Tkinter chỉ được cập nhật từ luồng chính; luồng đọc tuyệt đối không
được chạm vào widget, nên nó chỉ bỏ dữ liệu vào hàng đợi.
"""

import json
import queue
import subprocess
import sys
import threading
from pathlib import Path


def app_root():
    """Thư mục gốc của chương trình (khi đóng gói bằng PyInstaller thì là thư mục giải nén)."""
    if getattr(sys, "frozen", False):
        return Path(getattr(sys, "_MEIPASS", Path(sys.executable).parent))
    return Path(__file__).resolve().parent.parent


PROGRAMS = ("benchmark", "trace", "graphtool")      # các chương trình C mà giao diện cần


def find_engine(name="benchmark"):
    """Đường dẫn tới bin/<name>(.exe); None nếu chưa biên dịch."""
    exe = app_root() / "bin" / (name + (".exe" if sys.platform == "win32" else ""))
    return exe if exe.exists() else None


def missing_programs():
    """Danh sách tên các chương trình C còn thiếu trong bin/."""
    return [p for p in PROGRAMS if find_engine(p) is None]


def _exe_or_raise(name):
    exe = find_engine(name)
    if exe is None:
        raise FileNotFoundError(f"Chua co bin/{name}. Hay chay build.bat de bien dich.")
    return exe


def parse_line(line):
    """Phân loại một dòng đầu ra thành (loại, nội dung)."""
    line = line.rstrip("\r\n")
    if line.startswith("{"):
        try:
            return "TRACE", json.loads(line)
        except ValueError:
            return "LOG", line
    head, _, rest = line.partition(" ")
    if head in ("GRAPH", "RUN"):
        try:
            return head, json.loads(rest)
        except ValueError:
            return "LOG", line
    if head == "PROGRESS":
        try:
            a, b = rest.split()
            return "PROGRESS", (int(a), int(b))
        except ValueError:
            return "LOG", line
    if head in ("LOG", "DONE", "ERROR"):
        return head, rest
    return "LOG", line


class EngineJob:
    """Một lần chạy chương trình C ở chế độ nền. Dùng: job.start(); định kỳ job.poll() lấy thông điệp mới.
    program: tên chương trình trong bin/ (ví dụ "benchmark"); args: danh sách tham số dòng lệnh."""

    def __init__(self, program, args):
        self.program = program
        self.args = [str(a) for a in args]
        self.q = queue.Queue()
        self.proc = None
        self.running = False

    def start(self):
        exe = _exe_or_raise(self.program)
        flags = subprocess.CREATE_NO_WINDOW if sys.platform == "win32" else 0   # không bật cửa sổ console
        self.proc = subprocess.Popen([str(exe)] + self.args, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                     text=True, encoding="utf-8", errors="replace", bufsize=1,
                                     creationflags=flags, cwd=str(app_root()))
        self.running = True
        threading.Thread(target=self._read_loop, daemon=True).start()

    def _read_loop(self):
        for line in self.proc.stdout:
            self.q.put(parse_line(line))
        self.proc.wait()
        self.q.put(("EXIT", self.proc.returncode))

    def poll(self):
        """Lấy mọi thông điệp đang chờ (không chặn). Trả về danh sách (loại, nội dung)."""
        out = []
        while True:
            try:
                msg = self.q.get_nowait()
            except queue.Empty:
                return out
            if msg[0] == "EXIT":
                self.running = False
            out.append(msg)

    def stop(self):
        """Dừng tiến trình (nút Dừng)."""
        if self.proc and self.proc.poll() is None:
            self.proc.terminate()


def run_blocking(program, args, timeout=60):
    """Chạy bin/<program> và đợi kết thúc (chỉ dùng cho việc ngắn: sinh / chạy từng bước đồ thị nhỏ).
    Trả về (mã thoát, danh sách (loại, nội dung))."""
    exe = _exe_or_raise(program)
    flags = subprocess.CREATE_NO_WINDOW if sys.platform == "win32" else 0
    p = subprocess.run([str(exe)] + [str(a) for a in args], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, encoding="utf-8",
                       errors="replace", timeout=timeout, creationflags=flags, cwd=str(app_root()))
    return p.returncode, [parse_line(l) for l in p.stdout.splitlines()]
