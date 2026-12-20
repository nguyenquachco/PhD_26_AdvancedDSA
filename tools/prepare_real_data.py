"""
prepare_real_data.py — Tải và chuẩn hóa các bộ đồ thị THỰC về một định dạng chung.

Nguồn dữ liệu:
  1) Mạng đường bộ Mỹ của cuộc thi 9th DIMACS Implementation Challenge (Shortest Paths).
     Trang gốc (www.dis.uniroma1.it/challenge9) đã ngừng hoạt động; các file vẫn còn trên
     Internet Archive. Mỗi vùng có 2 file:
       USA-road-d.<VUNG>.gr.gz : danh sách CUNG có hướng "a u v w", w = độ dài (đơn vị 0,1 m)
       USA-road-d.<VUNG>.co.gz : tọa độ đỉnh "v id lon lat" (kinh độ, vĩ độ nhân 10^6)
  2) openflights (resources/openflights.CSV): mỗi dòng là 1 tuyến bay giữa 2 sân bay.

ĐỊNH DẠNG CHUẨN đầu ra (file văn bản, KHÔNG có dòng chú thích):
  dòng 1          : n m
  m dòng tiếp     : u v d        (cạnh VÔ HƯỚNG, u < v, đỉnh đánh số từ 0, d = trọng số nguyên >= 1)
  n dòng tiếp     : i name lon lat
                    i    = chỉ số đỉnh (từ 0, theo thứ tự tăng dần)
                    name = tên/mã gốc của đỉnh trong bộ nguồn (DIMACS: số hiệu gốc; openflights: mã sân bay)
                    lon, lat = kinh độ, vĩ độ (độ thập phân)
  Kèm theo file <ten>.info.json mô tả nguồn, đơn vị trọng số và thống kê lọc lỗi.

Tên file: resources/<ten_bo>_<so_dinh>.txt, ví dụ resources/road-NY_264346.txt

Các bước làm sạch (hàm clean_graph) — mỗi bước đếm số phần tử bị ảnh hưởng:
  B1. Bỏ đỉnh có tọa độ không hợp lệ (thiếu, |lon|>180, |lat|>90) và các cung dính tới chúng.
  B2. Bỏ khuyên (cung u -> u).
  B3. Gộp cung thành cạnh vô hướng {u, v}: cung song song / hai chiều -> giữ trọng số NHỎ NHẤT
      (TẠI SAO: đường ngắn nhất chỉ bao giờ đi qua cạnh nhẹ nhất trong các cạnh song song).
      Đếm thêm: cạnh chỉ có 1 chiều, cạnh có trọng số 2 chiều khác nhau.
  B4. Kiểm tra trọng số với hình học: độ dài một đoạn đường không thể NGẮN HƠN khoảng cách
      đường chim bay (haversine) giữa 2 đầu mút. Trọng số <= 0 hoặc ngắn hơn 99% khoảng cách
      chim bay (trừ sai số làm tròn) được coi là lỗi và thay bằng khoảng cách chim bay (>= 1).
  B5. Chỉ giữ thành phần liên thông LỚN NHẤT (TẠI SAO: mọi đỉnh nguồn đều đến được mọi đỉnh,
      kết quả Dijkstra giữa các lần chạy so sánh được với nhau), đánh số lại đỉnh từ 0.

Cách chạy (từ thư mục gốc dự án):
  python tools/prepare_real_data.py --list
  python tools/prepare_real_data.py NY COL CAL LKS E W CTR USA openflights
  python tools/prepare_real_data.py --all
  python tools/prepare_real_data.py --summary      (bảng Markdown tổng hợp các bộ đã xử lý)
Chỉ dùng thư viện chuẩn của Python (>= 3.8).
"""

import argparse
import csv
import gzip
import json
import math
import os
import sys
import time
import urllib.request
from array import array
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
RES = ROOT / "resources"
RAW = RES / "raw" / "dimacs9"

ARCHIVE = "https://web.archive.org/web/2019id_/http://www.dis.uniroma1.it/challenge9/data/USA-road-d/"

# Các vùng của DIMACS 9 (theo bảng trên trang tải của cuộc thi). n, số cung: số liệu công bố.
DIMACS9 = {
    "NY":  ("New York City",            264346,    733846),
    "BAY": ("San Francisco Bay Area",   321270,    800172),
    "COL": ("Colorado",                 435666,   1057066),
    "FLA": ("Florida",                 1070376,   2712798),
    "NW":  ("Northwest USA",           1207945,   2840208),
    "NE":  ("Northeast USA",           1524453,   3897636),
    "CAL": ("California and Nevada",   1890815,   4657742),
    "LKS": ("Great Lakes",             2758119,   6885658),
    "E":   ("Eastern USA",             3598623,   8778114),
    "W":   ("Western USA",             6262104,  15248146),
    "CTR": ("Central USA",            14081816,  34292496),
    "USA": ("Full USA",               23947347,  58333344),
}
DEFAULT_SET = ["NY", "COL", "CAL", "LKS", "E", "W", "CTR", "USA", "openflights"]

EARTH_R = 6371008.8  # bán kính Trái Đất trung bình (m)


def log(msg):
    print(time.strftime("[%H:%M:%S] ") + msg, flush=True)


# ----------------------------------------------------------------------------------------
# Tải dữ liệu
# ----------------------------------------------------------------------------------------
def gzip_ok(path):
    """Kiểm tra nhanh file gzip còn nguyên vẹn (đọc hết một lượt)."""
    try:
        with gzip.open(path, "rb") as f:
            while f.read(1 << 24):
                pass
        return True
    except Exception:
        return False


def download(url, dest, retries=5):
    """Tải url về dest (qua file .part rồi đổi tên). Bỏ qua nếu dest đã có và hợp lệ."""
    dest.parent.mkdir(parents=True, exist_ok=True)
    if dest.exists() and gzip_ok(dest):
        log(f"  đã có {dest.name} ({dest.stat().st_size / 1e6:.1f} MB)")
        return
    part = dest.with_suffix(dest.suffix + ".part")
    for attempt in range(1, retries + 1):
        try:
            log(f"  tải {dest.name} (lần {attempt}) ...")
            req = urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0 (data-prep script)"})
            with urllib.request.urlopen(req, timeout=120) as r, open(part, "wb") as f:
                total = int(r.headers.get("Content-Length") or 0)
                done, last = 0, time.time()
                while True:
                    chunk = r.read(1 << 20)
                    if not chunk:
                        break
                    f.write(chunk)
                    done += len(chunk)
                    if time.time() - last > 10:
                        pct = f"{100 * done / total:.0f}%" if total else ""
                        log(f"    {done / 1e6:.0f} MB {pct}")
                        last = time.time()
            if not gzip_ok(part):
                raise IOError("file gzip hỏng")
            os.replace(part, dest)
            log(f"  xong {dest.name} ({dest.stat().st_size / 1e6:.1f} MB)")
            return
        except Exception as e:  # mạng chập chờn: thử lại
            log(f"  lỗi: {e}")
            time.sleep(5 * attempt)
    raise SystemExit(f"Không tải được {url}")


# ----------------------------------------------------------------------------------------
# Đọc dữ liệu nguồn -> (n, U, V, W, lon, lat, names)
#   U, V : array('i') đầu/cuối của CUNG (chỉ số từ 0); W : array('q') trọng số
#   lon, lat : array('d'), NaN nếu thiếu; names : list[str] hoặc None (dùng số hiệu gốc)
# ----------------------------------------------------------------------------------------
def read_dimacs9(gr_path, co_path):
    n = None
    U, V, W = array("i"), array("i"), array("q")
    with gzip.open(gr_path, "rt") as f:
        for line in f:
            c = line[0]
            if c == "a":
                _, u, v, w = line.split()
                U.append(int(u) - 1)
                V.append(int(v) - 1)
                W.append(int(w))
                if len(U) % 10_000_000 == 0:
                    log(f"    đọc {len(U):,} cung")
            elif c == "p":
                n = int(line.split()[2])
                lon = array("d", [math.nan]) * n
                lat = array("d", [math.nan]) * n
    with gzip.open(co_path, "rt") as f:
        for line in f:
            if line[0] == "v":
                _, i, x, y = line.split()
                i = int(i) - 1
                lon[i] = int(x) / 1e6
                lat[i] = int(y) / 1e6
    return n, U, V, W, lon, lat, None


def read_openflights(csv_path):
    """Đỉnh = sân bay (mã), cung = tuyến bay, trọng số = distance_km làm tròn."""
    idx, names, lon, lat = {}, [], array("d"), array("d")
    U, V, W = array("i"), array("i"), array("q")
    coord_conflicts = 0

    def vid(code, lo, la):
        nonlocal coord_conflicts
        if code not in idx:
            idx[code] = len(names)
            names.append(code)
            lon.append(lo)
            lat.append(la)
        elif abs(lon[idx[code]] - lo) > 1e-6 or abs(lat[idx[code]] - la) > 1e-6:
            coord_conflicts += 1
        return idx[code]

    def num(s):
        try:
            return float(s)
        except (TypeError, ValueError):
            return math.nan

    rows = 0
    with open(csv_path, encoding="utf-8", errors="replace", newline="") as f:
        for r in csv.DictReader(f):
            rows += 1
            a = vid(r["source_airport_code"].strip().replace(" ", "_"),
                    num(r["source_longitude"]), num(r["source_latitude"]))
            b = vid(r["dest_airport_code"].strip().replace(" ", "_"),
                    num(r["dest_longitude"]), num(r["dest_latitude"]))
            d = num(r["distance_km"])
            U.append(a)
            V.append(b)
            W.append(round(d) if not math.isnan(d) else -1)  # -1: thiếu -> B4 sửa theo tọa độ
    extra = {"csv_rows": rows, "airport_coord_conflicts": coord_conflicts}
    return len(names), U, V, W, lon, lat, names, extra


# ----------------------------------------------------------------------------------------
# HÀM LÀM SẠCH CHÍNH
# ----------------------------------------------------------------------------------------
def haversine_m(lo1, la1, lo2, la2):
    p1, p2 = math.radians(la1), math.radians(la2)
    s = (math.sin((p2 - p1) / 2) ** 2
         + math.cos(p1) * math.cos(p2) * math.sin(math.radians(lo2 - lo1) / 2) ** 2)
    return 2 * EARTH_R * math.asin(math.sqrt(s))


def clean_graph(n, U, V, W, lon, lat, units_per_m, tol_units):
    """
    Làm sạch đồ thị theo các bước B1..B5 (xem đầu file).
      units_per_m : số đơn vị trọng số trên 1 mét (DIMACS: 10; openflights km: 0.001)
      tol_units   : sai số làm tròn cho phép khi so sánh với khoảng cách chim bay
    Trả về (n2, EU, EV, EW, keep_old_ids, report).
    """
    rep = {"input_vertices": n, "input_arcs": len(U)}

    # B1. Đỉnh có tọa độ hợp lệ
    valid = bytearray(n)
    for i in range(n):
        lo, la = lon[i], lat[i]
        valid[i] = 1 if (not math.isnan(lo) and not math.isnan(la)
                         and -180 <= lo <= 180 and -90 <= la <= 90) else 0
    rep["B1_vertices_bad_coord"] = n - sum(valid)

    # B2 + B3a. Đếm số cạnh theo đỉnh nhỏ hơn (sắp xếp đếm) để gom cung về cạnh vô hướng
    cnt = array("q", [0]) * (n + 1)
    loops = bad_end = 0
    for k in range(len(U)):
        u, v = U[k], V[k]
        if u == v:
            loops += 1
            continue
        if not (valid[u] and valid[v]):
            bad_end += 1
            continue
        cnt[(u if u < v else v) + 1] += 1
    rep["B1_arcs_touching_bad_vertex"] = bad_end
    rep["B2_self_loops_removed"] = loops
    for i in range(n):
        cnt[i + 1] += cnt[i]
    total = cnt[n]
    B = array("i", [0]) * total        # đầu lớn hơn của cạnh
    BW = array("q", [0]) * total       # trọng số
    BD = bytearray(total)              # 1 = cung đi từ đầu nhỏ -> lớn, 2 = ngược lại
    pos = array("q", cnt)              # con trỏ ghi của từng ô
    for k in range(len(U)):
        u, v = U[k], V[k]
        if u == v or not (valid[u] and valid[v]):
            continue
        a, b, d = (u, v, 1) if u < v else (v, u, 2)
        p = pos[a]
        B[p] = b
        BW[p] = W[k]
        BD[p] = d
        pos[a] = p + 1
    del pos
    log(f"    đã gom {total:,} cung theo đỉnh")

    # B3b + B4. Gộp cung trùng thành cạnh, kiểm tra trọng số với hình học
    EU, EV, EW = array("i"), array("i"), array("q")
    parallel = one_dir = asym = fixed_short = fixed_nonpos = 0
    for a in range(n):
        s, e = cnt[a], cnt[a + 1]
        if s == e:
            continue
        group = {}  # b -> [w_min, w_min_xuoi, w_min_nguoc]
        for p in range(s, e):
            b, w, d = B[p], BW[p], BD[p]
            g = group.get(b)
            if g is None:
                g = group[b] = [w, None, None]
            else:
                parallel += 1
                if w < g[0]:
                    g[0] = w
            if g[d] is None or w < g[d]:
                g[d] = w
        for b in sorted(group):
            w, wf, wb = group[b]
            if wf is None or wb is None:
                one_dir += 1
            elif wf != wb:
                asym += 1
            geo = haversine_m(lon[a], lat[a], lon[b], lat[b]) * units_per_m
            if w <= 0:
                fixed_nonpos += 1
                w = max(1, math.ceil(geo))
            elif w < geo * 0.99 - tol_units:
                fixed_short += 1
                w = max(1, math.ceil(geo))
            EU.append(a)
            EV.append(b)
            EW.append(w)
    del B, BW, BD, cnt
    rep["B3_parallel_or_reverse_arcs_merged"] = parallel
    rep["B3_edges_only_one_direction"] = one_dir
    rep["B3_edges_asymmetric_weight"] = asym
    rep["B4_weight_nonpositive_fixed"] = fixed_nonpos
    rep["B4_weight_shorter_than_straight_line_fixed"] = fixed_short
    rep["edges_after_merge"] = len(EU)

    # B5. Thành phần liên thông lớn nhất (Union-Find, nén đường đi kiểu "halving")
    parent = array("i", range(n))

    def find(x):
        while parent[x] != x:
            parent[x] = parent[parent[x]]
            x = parent[x]
        return x

    for k in range(len(EU)):
        ra, rb = find(EU[k]), find(EV[k])
        if ra != rb:
            parent[ra] = rb
    size = {}
    for i in range(n):
        if valid[i]:
            r = find(i)
            size[r] = size.get(r, 0) + 1
    best = max(size, key=size.get)
    rep["B5_components"] = len(size)
    sizes = sorted(size.values(), reverse=True)
    rep["B5_component_sizes_top5"] = sizes[:5]
    newid = array("i", [-1]) * n
    keep = array("i")
    for i in range(n):
        if valid[i] and find(i) == best:
            newid[i] = len(keep)
            keep.append(i)
    del parent
    FU, FV, FW = array("i"), array("i"), array("q")
    for k in range(len(EU)):
        a = newid[EU[k]]
        if a >= 0:
            FU.append(a)
            FV.append(newid[EV[k]])
            FW.append(EW[k])
    rep["B5_vertices_removed"] = sum(valid) - len(keep)
    rep["B5_edges_removed"] = len(EU) - len(FU)
    rep["output_vertices"] = len(keep)
    rep["output_edges"] = len(FU)
    return len(keep), FU, FV, FW, keep, rep


# ----------------------------------------------------------------------------------------
# Ghi file chuẩn + thống kê
# ----------------------------------------------------------------------------------------
def write_standard(path, n, EU, EV, EW, keep, lon, lat, names):
    tmp = path.with_suffix(".part")
    with open(tmp, "w", encoding="utf-8", newline="\n") as f:
        f.write(f"{n} {len(EU)}\n")
        buf = []
        for k in range(len(EU)):
            buf.append(f"{EU[k]} {EV[k]} {EW[k]}\n")
            if len(buf) >= 200_000:
                f.write("".join(buf))
                buf.clear()
        for i in range(n):
            old = keep[i]
            name = names[old] if names else str(old + 1)
            buf.append(f"{i} {name} {lon[old]:.6f} {lat[old]:.6f}\n")
            if len(buf) >= 200_000:
                f.write("".join(buf))
                buf.clear()
        f.write("".join(buf))
    os.replace(tmp, path)


def graph_stats(n, EU, EV, EW, keep, lon, lat):
    deg = array("i", [0]) * n
    for k in range(len(EU)):
        deg[EU[k]] += 1
        deg[EV[k]] += 1
    # Phân bố bậc theo khoảng lũy thừa 2: [1], [2-3], [4-7], ... (gọn khi bậc lớn nhất cao)
    hist = {}
    for d in deg:
        lo = 1 << (d.bit_length() - 1) if d > 0 else 0
        key = str(lo) if lo <= 1 else f"{lo}-{2 * lo - 1}"
        hist[key] = hist.get(key, 0) + 1
    ws = sorted(EW)
    m = len(ws)
    los = [lon[i] for i in keep]
    las = [lat[i] for i in keep]
    return {
        "n": n, "m": m,
        "avg_degree": round(2 * m / n, 4),
        "density": 2 * m / (n * (n - 1)),
        "degree_min": min(deg), "degree_max": max(deg),
        "degree_histogram": {k: hist[k] for k in sorted(hist, key=lambda s: int(s.split("-")[0]))},
        "weight_min": ws[0], "weight_max": ws[-1],
        "weight_mean": round(sum(ws) / m, 3),
        "weight_median": ws[m // 2],
        "weight_p99": ws[min(m - 1, int(m * 0.99))],
        "bbox_lon": [round(min(los), 6), round(max(los), 6)],
        "bbox_lat": [round(min(las), 6), round(max(las), 6)],
    }


def process(key, args):
    t0 = time.time()
    if key == "openflights":
        src = RES / "openflights.CSV"
        log(f"== openflights: đọc {src.name}")
        n, U, V, W, lon, lat, names, extra = read_openflights(src)
        base = "openflights"
        info = {"dataset": "openflights", "description": "Mạng đường bay (sân bay, tuyến bay)",
                "source": "resources/openflights.CSV", "weight_unit": "km (distance_km làm tròn)",
                "vertex_name": "mã sân bay"}
        info.update(extra)
        units_per_m, tol = 0.001, 1
    else:
        desc, n_pub, arcs_pub = DIMACS9[key]
        log(f"== DIMACS9 {key} ({desc})")
        gr = RAW / f"USA-road-d.{key}.gr.gz"
        co = RAW / f"USA-road-d.{key}.co.gz"
        download(ARCHIVE + gr.name, gr)
        download(ARCHIVE + co.name, co)
        if args.download_only:
            return None
        log("  đọc dữ liệu ...")
        n, U, V, W, lon, lat, names = read_dimacs9(gr, co)
        base = f"road-{key}"
        info = {"dataset": f"USA-road-d.{key}", "description": f"Mạng đường bộ {desc} (TIGER/Line)",
                "source": "9th DIMACS Implementation Challenge - Shortest Paths",
                "urls": [ARCHIVE + gr.name, ARCHIVE + co.name],
                "published_nodes": n_pub, "published_arcs": arcs_pub,
                "weight_unit": "0,1 m (độ dài đoạn đường)",
                "vertex_name": "số hiệu đỉnh gốc trong bộ DIMACS (đánh số từ 1)"}
        units_per_m, tol = 10.0, 5
    log(f"  làm sạch: n = {n:,}, số cung = {len(U):,}")
    n2, EU, EV, EW, keep, rep = clean_graph(n, U, V, W, lon, lat, units_per_m, tol)
    del U, V, W
    out = RES / f"{base}_{n2}.txt"
    for old in RES.glob(f"{base}_*.txt"):  # xóa bản cũ khác kích thước (nếu chạy lại)
        if old != out:
            old.unlink()
    log(f"  ghi {out.name}: n = {n2:,}, m = {len(EU):,}")
    write_standard(out, n2, EU, EV, EW, keep, lon, lat, names)
    info["cleaning"] = rep
    info["stats"] = graph_stats(n2, EU, EV, EW, keep, lon, lat)
    info["output_file"] = out.name
    info["output_mb"] = round(out.stat().st_size / 1e6, 1)
    info["format"] = "dòng 1: n m; m dòng: u v d (từ 0, u<v); n dòng: i name lon lat"
    info["processing_seconds"] = round(time.time() - t0, 1)
    with open(out.with_suffix(".info.json"), "w", encoding="utf-8") as f:
        json.dump(info, f, ensure_ascii=False, indent=2)
    log(f"  xong trong {info['processing_seconds']} s")
    return info


def summary_markdown():
    """Tổng hợp mọi resources/*.info.json thành bảng Markdown (dùng cho kế hoạch / báo cáo)."""
    infos = []
    for p in RES.glob("*.info.json"):
        with open(p, encoding="utf-8") as f:
            infos.append(json.load(f))
    infos.sort(key=lambda s: s["stats"]["n"])
    out = ["| File | Mô tả | n | m | Bậc TB (min–max) | Trọng số min / trung vị / max | Đơn vị | MB |",
           "|---|---|---|---|---|---|---|---|"]
    for s in infos:
        st = s["stats"]
        out.append(f"| `{s['output_file']}` | {s['description']} | {st['n']:,} | {st['m']:,} | "
                   f"{st['avg_degree']:.2f} ({st['degree_min']}–{st['degree_max']}) | "
                   f"{st['weight_min']:,} / {st['weight_median']:,} / {st['weight_max']:,} | "
                   f"{s['weight_unit'].split(' (')[0]} | {s['output_mb']} |")
    out += ["", "Số lỗi phát hiện và xử lý ở từng bước (B1–B5, xem `tools/prepare_real_data.py`):", "",
            "| File | Cung gốc | Đỉnh gốc | B1 tọa độ hỏng | B2 khuyên | B3 cung trùng/2 chiều đã gộp "
            "| B3 cạnh 1 chiều | B3 trọng số 2 chiều khác nhau | B4 trọng số ≤ 0 | B4 ngắn hơn chim bay "
            "| B5 số thành phần | B5 đỉnh bị loại |",
            "|---|---|---|---|---|---|---|---|---|---|---|---|"]
    for s in infos:
        c = s["cleaning"]
        out.append(f"| `{s['output_file']}` | {c['input_arcs']:,} | {c['input_vertices']:,} | "
                   f"{c['B1_vertices_bad_coord']:,} | {c['B2_self_loops_removed']:,} | "
                   f"{c['B3_parallel_or_reverse_arcs_merged']:,} | {c['B3_edges_only_one_direction']:,} | "
                   f"{c['B3_edges_asymmetric_weight']:,} | {c['B4_weight_nonpositive_fixed']:,} | "
                   f"{c['B4_weight_shorter_than_straight_line_fixed']:,} | {c['B5_components']:,} | "
                   f"{c['B5_vertices_removed']:,} |")
    return "\n".join(out)


def main():
    # TẠI SAO: console Windows mặc định dùng bảng mã cp1252, không in được tiếng Việt có dấu.
    for stream in (sys.stdout, sys.stderr):
        try:
            stream.reconfigure(encoding="utf-8", errors="replace")
        except AttributeError:
            pass
    ap = argparse.ArgumentParser(description="Tải và chuẩn hóa đồ thị thực")
    ap.add_argument("datasets", nargs="*", help="NY, COL, CAL, ..., USA, openflights")
    ap.add_argument("--all", action="store_true", help=f"xử lý bộ mặc định {DEFAULT_SET}")
    ap.add_argument("--list", action="store_true", help="liệt kê các vùng có thể tải")
    ap.add_argument("--download-only", action="store_true")
    ap.add_argument("--summary", action="store_true", help="in bảng Markdown tổng hợp các bộ đã xử lý")
    args = ap.parse_args()
    if args.summary:
        print(summary_markdown())
        return
    if args.list:
        for k, (d, n, a) in DIMACS9.items():
            print(f"{k:4s} {d:28s} n = {n:>11,}  cung = {a:>11,}")
        print("openflights (resources/openflights.CSV)")
        return
    keys = DEFAULT_SET if args.all else args.datasets
    if not keys:
        ap.print_help()
        return
    for k in keys:
        if k != "openflights" and k not in DIMACS9:
            sys.exit(f"Không biết bộ dữ liệu {k}")
    summary = []
    for k in keys:
        info = process(k, args)
        if info:
            summary.append(info)
    for s in summary:
        st = s["stats"]
        print(f"{s['output_file']:32s} n = {st['n']:>11,}  m = {st['m']:>11,}  "
              f"bậc TB = {st['avg_degree']:.2f}  file = {s['output_mb']} MB")


if __name__ == "__main__":
    main()
