/* ======================================================================================
 * main.c — Giao diện dòng lệnh của chương trình dsp (Dijkstra + Shortest-Path heaps).
 *
 * Cách dùng: dsp <lệnh> [tham số]. Mỗi lệnh sẽ được cài ở một bước của kế hoạch:
 *   selftest   chạy toàn bộ kiểm thử                                (bước 05)
 *   stats      thống kê một file đồ thị                             (bước 02)
 *   gen        sinh đồ thị nhỏ/vừa ra file                          (bước 06)
 *   trace      xuất sự kiện từng bước cho đồ thị nhỏ                (bước 07)
 *   bench      đo hiệu năng 3 heap trên nhiều lần chạy              (bước 07)
 * ====================================================================================== */
#include <stdio.h>
#include <string.h>

#include "common.h"
#include "graph.h"
#include "graph_io.h"
#include "graph_gen.h"
#include "selftest.h"
#include "trace.h"
#include "bench.h"

/* Lệnh stats: đọc một file đồ thị và in các đặc tính (dòng GRAPH {...}). */
static int cmd_stats(int argc, char **argv) {
    const char *path = arg_str(argc, argv, "--input", NULL);
    if (!path) {
        emit("ERROR", "thieu tham so --input");
        return 1;
    }
    emit("LOG", "Dang doc do thi %s ...", path);
    double t0 = now_ms();
    Graph *g = graph_load(path, 0);              /* không cần tọa độ để thống kê */
    if (!g) return 1;
    double load_ms = now_ms() - t0;
    emit("LOG", "Da doc xong: n=%d, m=%lld (%.1f ms)", g->n, (long long)g->m, load_ms);
    graph_print_stats_json(g, load_ms, 0);
    emit("DONE", "stats");
    graph_free(g);
    return 0;
}

/* Lệnh gen: sinh đồ thị ra file định dạng chuẩn (dùng cho đồ thị nhỏ/vừa: demo, báo cáo). */
static int cmd_gen(int argc, char **argv) {
    const char *type = arg_str(argc, argv, "--type", NULL);
    const char *out = arg_str(argc, argv, "--out", NULL);
    long long n = arg_int(argc, argv, "--n", 0);
    long long m = arg_int(argc, argv, "--m", -1);
    long long k = arg_int(argc, argv, "--k", 10);
    long long seed = arg_int(argc, argv, "--seed", 1);
    long long wmax = arg_int(argc, argv, "--wmax", 20);
    if (!type || !out || n < 2 || n > INT32_MAX) {
        emit("ERROR", "can --type geo|adv|band|small, --n N (>=2) va --out FILE");
        return 1;
    }
    Graph *g = NULL;
    if (strcmp(type, "geo") == 0)        g = gen_geo((int32_t)n, m < 0 ? 2 * n : m, (uint64_t)seed, 0.01, 1);
    else if (strcmp(type, "adv") == 0)   g = gen_adv((int32_t)n);
    else if (strcmp(type, "band") == 0)  g = gen_band((int32_t)n, (int32_t)k);
    else if (strcmp(type, "small") == 0) g = gen_small((int32_t)n, m < 0 ? 2 * n : m, (uint64_t)seed, (int)wmax);
    else {
        emit("ERROR", "--type khong hop le: %s", type);
        return 1;
    }
    if (!g) return 1;
    emit("LOG", "Dang ghi file %s ...", out);
    if (graph_save(g, out, NULL) != 0) return 1;
    graph_print_stats_json(g, 0.0, 0);
    emit("DONE", "gen: n=%d m=%lld -> %s", g->n, (long long)g->m, out);
    graph_free(g);
    return 0;
}

/* In hướng dẫn sử dụng. */
static void print_help(void) {
    printf(
        "dsp - so sanh Binary Heap va Fibonacci Heap trong thuat toan Dijkstra\n"
        "\n"
        "Cach dung: dsp <lenh> [tham so]\n"
        "\n"
        "  selftest                         chay toan bo kiem thu\n"
        "  stats --input F                  thong ke do thi trong file F\n"
        "  gen --type geo|adv|band|small --n N [--m M] [--k K] [--seed S] [--wmax W] --out F\n"
        "                                   sinh do thi ra file F\n"
        "  trace --input F --heap bh|fh|fhp --source S [--target T]\n"
        "                                   xuat tung buoc (do thi <= 50 dinh)\n"
        "  bench --type geo|adv|band|file [--input F] --n N --m M --k K --runs R --seed S\n"
        "        --heaps bh,fh,fhp [--regen 1] --out results/raw/TAG.csv --tag TAG\n"
        "                                   do hieu nang\n"
        "  --help                           in huong dan nay\n"
        "\n"
        "Dinh duoc danh so tu 0 trong file va tham so dong lenh.\n");
}

/* Kiểm tra nhanh bộ sinh số ngẫu nhiên (lệnh tạm thời, dùng ở bước 01):
 * in 5 số với seed cho trước; chạy 2 lần phải ra cùng kết quả. */
static int cmd_rngtest(int argc, char **argv) {
    uint64_t state = (uint64_t)arg_int(argc, argv, "--seed", 42);
    for (int i = 0; i < 5; i++)
        printf("%llu\n", (unsigned long long)rng_next(&state));
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 2 || strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0) {
        print_help();
        return 0;
    }
    const char *cmd = argv[1];
    if (strcmp(cmd, "rngtest") == 0)
        return cmd_rngtest(argc, argv);
    if (strcmp(cmd, "stats") == 0)
        return cmd_stats(argc, argv);
    if (strcmp(cmd, "selftest") == 0)
        return run_selftest();
    if (strcmp(cmd, "gen") == 0)
        return cmd_gen(argc, argv);
    if (strcmp(cmd, "trace") == 0)
        return run_trace(argc, argv);
    if (strcmp(cmd, "bench") == 0)
        return run_bench(argc, argv);
    emit("ERROR", "lenh khong hop le: '%s' (dung --help de xem huong dan)", cmd);
    return 1;
}
