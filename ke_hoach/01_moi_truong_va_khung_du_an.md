# Bước 01 — Môi trường và khung dự án

**Mục tiêu:** có trình biên dịch C, khung thư mục, script build, `.gitignore`, file `common.h/.c` và lệnh `bin/dsp.exe --help` chạy được.

**Đọc trước:** `00_phan_tich_va_thiet_ke.md` mục 3, 4, 5, 6.

## 1. Việc của NGƯỜI DÙNG (AI không tự làm được)

Máy hiện **chưa có gcc**. Chọn một trong hai cách:

- **Cách A (khuyên dùng, không cần cài đặt):** tải `w64devkit` (bản x64, file zip "portable") từ trang GitHub của dự án w64devkit, giải nén vào `C:\w64devkit`, thêm `C:\w64devkit\bin` vào biến PATH.
- **Cách B:** đã có `scoop` → chạy `scoop install gcc`.

Kiểm tra: mở terminal mới, `gcc --version` in ra phiên bản ≥ 12.

## 2. Việc của AI

### 2.1 Tạo thư mục
`engine/`, `bin/`, `data/small/`, `tools/` (đã có `prepare_real_data.py`), `gui/`, `results/raw/`, `report/`.

### 2.2 `.gitignore`
```
.venv/
__pycache__/
resources/**/*.mtx          # dữ liệu lớn — GitHub giới hạn 100 MB/file
resources/raw/              # file DIMACS 9 tải về (~1,2 GB)
resources/road-*.txt        # đồ thị đường bộ đã chuẩn hóa (tới ~1,5 GB); GIỮ LẠI các file .info.json (nhỏ) để commit
resources/sample_report/
report/*.aux
report/*.log
report/*.toc
report/*.out
report/*.lof
report/*.lot
report/*.fls
report/*.fdb_latexmk
report/*.xdv
build/
dist/
*.spec
```
(Không bỏ qua `bin/dsp.exe` — ta **cố ý commit** file này để máy khác chạy ngay.)

### 2.3 `build.bat` (Windows) và `build.sh` (Linux/macOS)

```bat
@echo off
REM Biên dịch lõi C thành bin\dsp.exe. Cần gcc (w64devkit hoặc MinGW-w64).
REM -O2: tối ưu tiêu chuẩn; KHÔNG dùng -march=native để exe chạy được trên máy khác.
REM -static: nhúng thư viện vào exe, máy khác không cần DLL.
if not exist bin mkdir bin
gcc -O2 -std=c11 -Wall -Wextra -static -o bin\dsp.exe engine\*.c -lpsapi
if errorlevel 1 (echo BIEN DICH THAT BAI & exit /b 1)
echo Da tao bin\dsp.exe
bin\dsp.exe selftest
```
`build.sh` tương tự: `gcc -O2 -std=c11 -Wall -Wextra -o bin/dsp engine/*.c -lm` rồi `./bin/dsp selftest`.
(Bước này chưa có `selftest` thì tạm bỏ dòng cuối, bổ sung ở bước 05.)

### 2.4 `engine/common.h` + `engine/common.c`

Nội dung bắt buộc:

```c
#include <stdint.h>
#include <stddef.h>

typedef int64_t dist_t;            /* khóa/khoảng cách/trọng số: 64-bit (xem D6) */
#define DIST_INF INT64_MAX         /* "vô cùng" */

/* Bộ đếm phép toán — mọi heap và Dijkstra cùng ghi vào 1 struct này. */
typedef struct {
    uint64_t n_insert, n_extract, n_decrease;   /* số lần gọi thao tác heap */
    uint64_t n_relax_scan;     /* số cạnh được xét trong Dijkstra */
    uint64_t n_compare;        /* số phép so sánh hai khóa bên trong heap */
    uint64_t n_move;           /* BH: số lần đổi chỗ 2 phần tử */
    uint64_t n_link;           /* FH: số lần ghép 2 cây cùng bậc (consolidate) */
    uint64_t n_cut;            /* FH: số lần cắt 1 nút lên danh sách gốc */
    uint64_t n_cascade;        /* FH: số lần cắt dây chuyền (cascading cut) */
    uint64_t n_root_scan;      /* FH: số gốc phải duyệt trong consolidate */
    size_t   heap_bytes_cur, heap_bytes_peak;   /* bộ nhớ heap đang dùng / đỉnh */
} OpStats;
```

Hàm tiện ích (trong `common.c`):
- `void stats_reset(OpStats *s);`
- `void stats_alloc(OpStats *s, size_t bytes);` / `void stats_free(OpStats *s, size_t bytes);` — cập nhật `heap_bytes_cur`, `heap_bytes_peak`.
- `uint64_t rng_next(uint64_t *state);` — **SplitMix64** (chú thích nguồn gốc: Steele, Lea, Flood 2014).
- `uint64_t rng_below(uint64_t *state, uint64_t n);` — trả về [0, n) bằng `% n` (chú thích: sai lệch không đáng kể khi n ≪ 2^64).
- `double rng_unit(uint64_t *state);` — số thực [0,1): `(rng_next >> 11) * 0x1.0p-53`.
- `double now_ms(void);` — Windows: `QueryPerformanceCounter/Frequency`; khác: `clock_gettime(CLOCK_MONOTONIC)`. Dùng `#ifdef _WIN32`.
- `double peak_rss_mb(void);` — Windows: `GetProcessMemoryInfo(... PeakWorkingSetSize)` (`#include <windows.h>` + `<psapi.h>`); Linux: `getrusage` (`ru_maxrss` KB).
- `void *xmalloc(size_t bytes, const char *what);` — `malloc`, nếu `NULL` in `ERROR Khong du bo nho khi cap phat <what> (<bytes> byte)` rồi `exit(2)`. Tương tự `xcalloc`.
- `void emit(const char *prefix, const char *fmt, ...);` — in `prefix + " " + nội dung + "\n"` rồi `fflush(stdout)` (dùng cho giao thức với GUI).

### 2.5 `engine/main.c` (khung)
Phân tích `argv[1]` là tên lệnh: `selftest | stats | gen | trace | bench | --help`. Bước này chỉ cài `--help` (in cách dùng tất cả lệnh, theo bảng ở bước 07) và các lệnh khác in `ERROR chua cai dat`.
Hàm tiện ích đọc tham số dạng `--ten gia_tri`: `const char *arg_str(int argc, char **argv, const char *name, const char *def)`, `long long arg_int(...)`.

## 3. Kết quả cần đạt
- [ ] `gcc --version` chạy được.
- [ ] `build.bat` tạo `bin\dsp.exe` **không có cảnh báo** (`-Wall -Wextra`).
- [ ] `bin\dsp.exe --help` in danh sách lệnh.
- [ ] Kiểm tra nhanh trong `main` (tạm thời): in 5 số `rng_next` với seed 42 — chạy 2 lần ra cùng kết quả.

## 4. Lưu ý / bẫy
- Không đặt tên kiểu là `key_t` (đã tồn tại trong header POSIX) → dùng **`dist_t`** nhất quán ở mọi file.
- `-lpsapi` chỉ cần trên Windows; `build.sh` không có.
- Đường dẫn có dấu cách (`Lecture 11-...`) — luôn đặt trong ngoặc kép trong script.
- Không commit thư mục `.venv`.
