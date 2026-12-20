"""
snapshot.py — Tự chụp ảnh cửa sổ phần mềm thành file PNG (để đưa vào báo cáo và để kiểm tra giao diện).

Chạy:  python gui/app.py --screenshots report/images
Chương trình tự thao tác lần lượt từng tab (đồ thị giáo trình, đồ thị có cascading-cut, thực nghiệm
ngẫu nhiên, thực nghiệm đối kháng, kết quả tổng hợp), chụp ảnh rồi thoát.

Chỉ chụp CỬA SỔ của chính phần mềm (hàm PrintWindow của Windows), không chụp toàn màn hình nên không
lộ nội dung khác trên máy. PNG được ghi bằng zlib của thư viện chuẩn (không cần Pillow). Chỉ chạy trên Windows.
"""

import ctypes
import struct
import sys
import zlib
from ctypes import wintypes
from pathlib import Path


def _write_png(path, w, h, rgb):
    """Ghi ảnh RGB 8 bit (bytes dài w*h*3) thành PNG."""
    def chunk(tag, data):
        c = struct.pack(">I", len(data)) + tag + data
        return c + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)
    rows = b"".join(b"\x00" + rgb[y * w * 3:(y + 1) * w * 3] for y in range(h))   # mỗi hàng bắt đầu bằng byte bộ lọc 0
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)) + \
          chunk(b"IDAT", zlib.compress(rows, 6)) + chunk(b"IEND", b"")
    Path(path).write_bytes(png)


def capture_window(root, path):
    """Chụp vùng nội dung của cửa sổ Tk `root` vào file PNG `path`."""
    if sys.platform != "win32":
        raise RuntimeError("Chup anh cua so chi ho tro Windows")
    root.update_idletasks()
    root.update()
    user32, gdi32 = ctypes.windll.user32, ctypes.windll.gdi32
    hwnd = root.winfo_id()
    rect = wintypes.RECT()
    user32.GetClientRect(hwnd, ctypes.byref(rect))
    w, h = rect.right - rect.left, rect.bottom - rect.top

    hdc_screen = user32.GetDC(None)
    hdc_mem = gdi32.CreateCompatibleDC(hdc_screen)
    bmp = gdi32.CreateCompatibleBitmap(hdc_screen, w, h)
    old = gdi32.SelectObject(hdc_mem, bmp)
    user32.PrintWindow(hwnd, hdc_mem, 2)             # 2 = PW_RENDERFULLCONTENT: lấy cả nội dung vẽ bằng GPU

    class BITMAPINFOHEADER(ctypes.Structure):
        _fields_ = [("biSize", wintypes.DWORD), ("biWidth", wintypes.LONG), ("biHeight", wintypes.LONG),
                    ("biPlanes", wintypes.WORD), ("biBitCount", wintypes.WORD), ("biCompression", wintypes.DWORD),
                    ("biSizeImage", wintypes.DWORD), ("biXPelsPerMeter", wintypes.LONG), ("biYPelsPerMeter", wintypes.LONG),
                    ("biClrUsed", wintypes.DWORD), ("biClrImportant", wintypes.DWORD)]
    bi = BITMAPINFOHEADER(ctypes.sizeof(BITMAPINFOHEADER), w, -h, 1, 32, 0, 0, 0, 0, 0, 0)   # -h: ảnh xếp từ trên xuống
    buf = ctypes.create_string_buffer(w * h * 4)
    gdi32.GetDIBits(hdc_mem, bmp, 0, h, buf, ctypes.byref(bi), 0)
    gdi32.SelectObject(hdc_mem, old)
    gdi32.DeleteObject(bmp)
    gdi32.DeleteDC(hdc_mem)
    user32.ReleaseDC(None, hdc_screen)

    raw = buf.raw                                    # BGRA -> RGB
    rgb = bytearray(w * h * 3)
    rgb[0::3], rgb[1::3], rgb[2::3] = raw[2::4], raw[1::4], raw[0::4]
    _write_png(path, w, h, bytes(rgb))


def run_screenshot_session(root, nb, tabs, out):
    """Thao tác tự động từng tab, chụp ảnh vào thư mục `out`, rồi đóng chương trình."""
    out = Path(out)
    out.mkdir(parents=True, exist_ok=True)
    demo, bench, results = tabs["demo"], tabs["bench"], tabs["results"]

    def shot(name):
        capture_window(root, out / name)
        print("Da chup", out / name, flush=True)

    def file_key(stem):
        return next(k for k, p in demo.files.items() if Path(p).stem == stem)

    def wait_job(then):                              # đợi loạt cấu hình của Tab 2 chạy xong rồi gọi `then`
        if bench.busy:
            root.after(300, lambda: wait_job(then))
        else:
            root.after(500, then)

    def s1():                                        # Tab 1: ví dụ giáo trình với Fibonacci Heap
        nb.select(demo)
        key = file_key("giao_trinh")
        demo.graph_cb.set(key)
        demo.load(demo.files[key])
        demo.heap_var.set("fh")
        demo.dst_cb.set("6")
        demo.run()
        idx = next((i for i, f in enumerate(demo.frames) if f["ev"] == "link"), len(demo.frames) - 1)
        for i in range(1, idx + 1):                  # đi qua từng bước để ô lịch sử có nội dung như khi dùng thật
            demo.goto(i, animate=False)
        root.after(900, lambda: (shot("ui_tab1_giaotrinh_fh.png"), s2()))

    def s2():                                        # Tab 1: đồ thị có cascading-cut, dừng đúng bước có cascade
        key = file_key("cascade_demo")
        demo.graph_cb.set(key)
        demo.load(demo.files[key])
        demo.heap_var.set("fh")
        demo.run()
        idx = next((i for i, f in enumerate(demo.frames) if f["ev"] == "cascade"), len(demo.frames) - 1)
        for i in range(1, idx + 1):                  # đi tới đúng bước nhỏ "cắt dây chuyền"
            demo.goto(i, animate=False)
        root.after(900, lambda: (shot("ui_tab1_cascade.png"), s3()))

    def s3():                                        # Tab 2: đồ thị ngẫu nhiên, dãy ba giá trị N (ba cấu hình)
        nb.select(bench)
        bench.type_var.set("geo")
        bench._on_type()
        bench.n_var.set("20000; 50000; 100000")
        bench.dens_cb.set("Trung bình (d=64)")
        bench._on_density()
        bench.runs_var.set("8")
        bench.start()
        wait_job(lambda: (shot("ui_tab2_geo.png"), s4()))

    def s4():                                        # Tab 2: đồ thị đối kháng
        bench.type_var.set("adv")
        bench._on_type()
        bench.n_var.set("3000")
        bench.runs_var.set("8")
        bench.start()
        wait_job(lambda: (shot("ui_tab2_adv.png"), s5()))

    def s5():                                        # Tab 3
        nb.select(results)
        results.reload()
        root.after(600, lambda: (shot("ui_tab3_ketqua.png"), root.destroy()))

    s1()
