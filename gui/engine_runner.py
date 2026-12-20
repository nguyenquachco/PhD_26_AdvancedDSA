"""
engine_runner.py — Gọi chương trình C (bin/dsp) và đọc đầu ra của nó theo từng dòng.

Giao diện KHÔNG tự cài lại thuật toán: mọi tính toán do bin/dsp làm. Mô hình giao tiếp:
  - chạy dsp như một tiến trình con, stdout là các dòng văn bản có tiền tố
      LOG <văn bản>          PROGRESS <đã xong> <tổng>      GRAPH {json}      RUN {json}
      DONE <văn bản>         ERROR <văn bản>
    (riêng lệnh `trace` in thẳng các dòng JSON, bắt đầu bằng '{');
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


def find_engine():
    """Đường dẫn tới bin/dsp(.exe); None nếu chưa biên dịch."""
    exe = app_root() / "bin" / ("dsp.exe" if sys.platform == "win32" else "dsp")
    return exe if exe.exists() else None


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
    """Một lần chạy dsp ở chế độ nền. Dùng: job.start(); định kỳ job.poll() lấy các thông điệp mới."""

    def __init__(self, args):
        self.args = [str(a) for a in args]
        self.q = queue.Queue()
        self.proc = None
        self.running = False

    def start(self):
        exe = find_engine()
        if exe is None:
            raise FileNotFoundError("Chua co bin/dsp. Hay chay build.bat de bien dich.")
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


def run_blocking(args, timeout=60):
    """Chạy dsp và đợi kết thúc (chỉ dùng cho lệnh ngắn như gen/trace trên đồ thị nhỏ).
    Trả về (mã thoát, danh sách (loại, nội dung))."""
    exe = find_engine()
    if exe is None:
        raise FileNotFoundError("Chua co bin/dsp. Hay chay build.bat de bien dich.")
    flags = subprocess.CREATE_NO_WINDOW if sys.platform == "win32" else 0
    p = subprocess.run([str(exe)] + [str(a) for a in args], capture_output=True, text=True, encoding="utf-8",
                       errors="replace", timeout=timeout, creationflags=flags, cwd=str(app_root()))
    return p.returncode, [parse_line(l) for l in p.stdout.splitlines()]
