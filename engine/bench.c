/* ======================================================================================
 * bench.c — Cài đặt lệnh `dsp bench` (xem mô tả trong bench.h).
 *
 * Quy trình (hàm run_bench):
 *   1. Đọc tham số.
 *   2. Chuẩn bị đồ thị: nạp từ file / sinh một lần (adv, band) / sinh theo từng lần chạy (geo).
 *   3. Với mỗi lần chạy: chọn đỉnh nguồn; chạy lần lượt các heap (xoay vòng thứ tự); ghi CSV;
 *      kiểm tra checksum của các heap khớp nhau; in tiến độ.
 * ====================================================================================== */
#include "bench.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "dijkstra.h"
#include "graph.h"
#include "graph_gen.h"
#include "graph_io.h"

typedef enum { H_BH = 0, H_FH = 1, H_FHP = 2 } HeapId;
static const char *HEAP_NAME[3] = {"bh", "fh", "fhp"};
static const char *HEAP_LABEL[3] = {"BH", "FH", "FHP"};

/* Chạy một lần Dijkstra với heap h, trả về thời gian (ms). */
static double run_heap(HeapId h, const Graph *g, int32_t src, SSSPResult *r, OpStats *st) {
    if (h == H_BH) return dijkstra_bh(g, src, r, st);
    if (h == H_FH) return dijkstra_fh(g, src, r, st);
    return dijkstra_fhp(g, src, r, st);
}

/* Đổi chuỗi "bh,fh,fhp" thành danh sách HeapId. Trả về số heap, hoặc -1 nếu sai. */
static int parse_heaps(const char *s, HeapId *out) {
    int cnt = 0;
    char buf[64];
    strncpy(buf, s, sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = 0;
    for (char *tok = strtok(buf, ","); tok; tok = strtok(NULL, ",")) {
        int found = -1;
        for (int i = 0; i < 3; i++)
            if (strcmp(tok, HEAP_NAME[i]) == 0) found = i;
        if (found < 0 || cnt >= 3) return -1;
        out[cnt++] = (HeapId)found;
    }
    return cnt;
}

/* Định dạng thời gian còn lại dạng "2m10s" / "45s" vào buf. */
static void fmt_eta(char *buf, size_t size, double sec) {
    if (sec < 0) sec = 0;
    int s = (int)(sec + 0.5);
    if (s >= 3600) snprintf(buf, size, "%dh%02dm", s / 3600, (s % 3600) / 60);
    else if (s >= 60) snprintf(buf, size, "%dm%02ds", s / 60, s % 60);
    else snprintf(buf, size, "%ds", s);
}

/* Chọn đỉnh nguồn ngẫu nhiên đều. Nếu comp != NULL (đồ thị có thể không liên thông) thì chỉ
 * chọn trong thành phần lớn nhất (rút lại cho tới khi trúng; thành phần lớn chiếm gần hết đồ thị). */
static int32_t pick_source(const Graph *g, const int32_t *comp, int32_t lcc, uint64_t *rng) {
    for (;;) {
        int32_t v = (int32_t)rng_below(rng, (uint64_t)g->n);
        if (comp == NULL || comp[v] == lcc) return v;
    }
}

int run_bench(int argc, char **argv) {
    /* Bước 1: đọc tham số. */
    const char *type = arg_str(argc, argv, "--type", NULL);
    const char *input = arg_str(argc, argv, "--input", NULL);
    const char *out_path = arg_str(argc, argv, "--out", NULL);
    const char *tag = arg_str(argc, argv, "--tag", "bench");
    const char *heaps_str = arg_str(argc, argv, "--heaps", "bh,fh,fhp");
    long long n_arg = arg_int(argc, argv, "--n", 0);
    long long m_arg = arg_int(argc, argv, "--m", -1);
    long long k_arg = arg_int(argc, argv, "--k", 10);
    long long runs = arg_int(argc, argv, "--runs", 1);
    long long seed = arg_int(argc, argv, "--seed", 2026);
    int regen = (int)arg_int(argc, argv, "--regen", 0);
    HeapId heaps[3];
    int nh = parse_heaps(heaps_str, heaps);
    if (!type || !out_path || nh <= 0 || runs < 1) {
        emit("ERROR", "can --type, --out, --runs >= 1 va --heaps hop le (vi du bh,fh,fhp)");
        return 1;
    }
    int is_geo = strcmp(type, "geo") == 0, is_adv = strcmp(type, "adv") == 0;
    int is_band = strcmp(type, "band") == 0, is_file = strcmp(type, "file") == 0;
    if (!(is_geo || is_adv || is_band || is_file)) {
        emit("ERROR", "--type phai la geo, adv, band hoac file");
        return 1;
    }
    if (is_file && !input) {
        emit("ERROR", "--type file can --input");
        return 1;
    }
    if (!is_file && (n_arg < 2 || n_arg > INT32_MAX)) {
        emit("ERROR", "can --n >= 2");
        return 1;
    }
    if (is_geo && m_arg < 0) m_arg = 2 * n_arg;
    emit("LOG", "Bat dau: tag=%s type=%s runs=%lld heaps=%s seed=%lld regen=%d", tag, type, runs, heaps_str, seed, regen);

    /* Bước 2: mở file CSV (ghi tiếp); thêm dòng tiêu đề nếu file còn mới. */
    long long existing = 0;
    FILE *probe = fopen(out_path, "rb");
    if (probe) {
        fseek(probe, 0, SEEK_END);
        existing = ftell(probe);
        fclose(probe);
    }
    FILE *csv = fopen(out_path, "ab");
    if (!csv) {
        emit("ERROR", "Khong mo duoc file ket qua %s (thu muc co ton tai khong?)", out_path);
        return 1;
    }
    if (existing == 0)
        fprintf(csv, "tag,graph_type,run,seed,n,m,avg_deg,source,reached,heap,time_ms,"
                     "n_insert,n_extract,n_decrease,n_relax_scan,n_compare,n_move,n_link,n_cut,n_cascade,n_root_scan,"
                     "heap_bytes_peak,graph_bytes,proc_peak_mb,dist_checksum\n");

    /* Bước 3: chuẩn bị đồ thị. adv/band/file: làm một lần; geo: sinh ngay ở đầu mỗi lần chạy nếu regen. */
    Graph *g = NULL;
    int32_t *comp = NULL;                 /* chỉ dùng cho đồ thị từ file (có thể không liên thông) */
    int32_t lcc = -1;
    double t_prepare = 0;
    if (is_file) {
        double t0 = now_ms();
        emit("LOG", "Dang doc do thi %s ...", input);
        g = graph_load(input, 0);
        if (!g) return 1;
        t_prepare = now_ms() - t0;
        emit("LOG", "Da doc xong: n=%d m=%lld (%.1f s)", g->n, (long long)g->m, t_prepare / 1000);
        comp = xmalloc((size_t)g->n * sizeof(int32_t), "bench: comp");
        int32_t lcc_size;
        int32_t ncomp = graph_components(g, comp, &lcc, &lcc_size);
        emit("LOG", "So thanh phan lien thong: %d, thanh phan lon nhat co %d dinh", ncomp, lcc_size);
        if (ncomp == 1) { free(comp); comp = NULL; }
        graph_print_stats_json(g, t_prepare, 0);
    } else if (is_adv || is_band) {
        double t0 = now_ms();
        emit("LOG", "Dang sinh do thi %s ...", type);
        g = is_adv ? gen_adv((int32_t)n_arg) : gen_band((int32_t)n_arg, (int32_t)k_arg);
        if (!g) return 1;
        t_prepare = now_ms() - t0;
        emit("LOG", "Da sinh xong: n=%d m=%lld (%.1f s)", g->n, (long long)g->m, t_prepare / 1000);
        graph_print_stats_json(g, t_prepare, 0);
    }
    int32_t n = is_file || is_adv || is_band ? g->n : (int32_t)n_arg;
    SSSPResult r;
    sssp_alloc(&r, n);                    /* một bộ chứa kết quả, dùng lại cho mọi lần chạy */

    /* Bước 4: các lần chạy. */
    double t_start = now_ms();
    double gen_s = 0;
    for (long long run = 0; run < runs; run++) {
        double t_run = now_ms();
        uint64_t seed_run = (uint64_t)seed;
        if (is_geo && (regen || g == NULL)) {
            if (g) { graph_free(g); g = NULL; }               /* giải phóng đồ thị cũ TRƯỚC khi sinh mới (tiết kiệm RAM) */
            seed_run = (uint64_t)seed + (uint64_t)run;
            double t0 = now_ms();
            g = gen_geo(n, m_arg, seed_run, 0.01, 0);
            if (!g) return 1;
            gen_s = (now_ms() - t0) / 1000;
            if (run % 10 == 0) graph_print_stats_json(g, gen_s * 1000, 0);   /* cập nhật bảng đặc tính trên GUI */
        } else if (is_geo) {
            seed_run = (uint64_t)seed;
        }

        /* Đỉnh nguồn: adv/band luôn là 0 (đỉnh 1 của công thức); còn lại ngẫu nhiên, tất định theo (seed, run). */
        uint64_t src_rng = (uint64_t)seed * 1000003ULL + (uint64_t)run * 7919ULL + 12345ULL;
        int32_t src = (is_adv || is_band) ? 0 : pick_source(g, comp, lcc, &src_rng);

        /* Thứ tự chạy các heap xoay vòng theo run, để heap nào cũng có lúc chạy trước/sau
         * (tránh thiên lệch do bộ nhớ đệm "ấm" ảnh hưởng heap chạy sau). */
        uint64_t checksum0 = 0;
        int32_t reached0 = 0;
        double times[3] = {0, 0, 0};
        for (int i = 0; i < nh; i++) {
            HeapId hid = heaps[(i + (int)(run % nh)) % nh];
            OpStats st;
            double ms = run_heap(hid, g, src, &r, &st);
            uint64_t cs = sssp_checksum(&r, n);
            times[hid] = ms;

            if (i == 0) { checksum0 = cs; reached0 = r.reached; }
            else if (cs != checksum0 || r.reached != reached0) {
                emit("ERROR", "lan chay %lld: ket qua cua cac heap KHAC NHAU (heap %s, checksum %llu vs %llu)",
                     run, HEAP_NAME[hid], (unsigned long long)cs, (unsigned long long)checksum0);
                fclose(csv);
                return 3;
            }
            double avg_deg = 2.0 * (double)g->m / (double)g->n;
            fprintf(csv, "%s,%s,%lld,%llu,%d,%lld,%.4f,%d,%d,%s,%.4f,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%zu,%zu,%.1f,%llu\n",
                    tag, type, run, (unsigned long long)seed_run, g->n, (long long)g->m, avg_deg, src, r.reached,
                    HEAP_NAME[hid], ms,
                    (unsigned long long)st.n_insert, (unsigned long long)st.n_extract, (unsigned long long)st.n_decrease,
                    (unsigned long long)st.n_relax_scan, (unsigned long long)st.n_compare, (unsigned long long)st.n_move,
                    (unsigned long long)st.n_link, (unsigned long long)st.n_cut, (unsigned long long)st.n_cascade,
                    (unsigned long long)st.n_root_scan, st.heap_bytes_peak, graph_bytes(g), peak_rss_mb(),
                    (unsigned long long)cs);
            fflush(csv);
            emit("RUN", "{\"run\":%lld,\"heap\":\"%s\",\"time_ms\":%.3f,\"n_insert\":%llu,\"n_extract\":%llu,"
                        "\"n_decrease\":%llu,\"n_relax_scan\":%llu,\"n_compare\":%llu,\"n_move\":%llu,\"n_link\":%llu,"
                        "\"n_cut\":%llu,\"n_cascade\":%llu,\"heap_bytes_peak\":%zu,\"reached\":%d}",
                 run, HEAP_NAME[hid], ms, (unsigned long long)st.n_insert, (unsigned long long)st.n_extract,
                 (unsigned long long)st.n_decrease, (unsigned long long)st.n_relax_scan, (unsigned long long)st.n_compare,
                 (unsigned long long)st.n_move, (unsigned long long)st.n_link, (unsigned long long)st.n_cut,
                 (unsigned long long)st.n_cascade, st.heap_bytes_peak, r.reached);
        }

        /* Tiến độ + thời gian còn lại ước tính (trung bình các lần đã chạy x số lần còn lại). */
        double elapsed = (now_ms() - t_start) / 1000;
        double eta = elapsed / (double)(run + 1) * (double)(runs - run - 1);
        char eta_s[32], line[256];
        fmt_eta(eta_s, sizeof(eta_s), eta);
        int len = snprintf(line, sizeof(line), "[run %lld/%lld] ", run + 1, runs);
        if (is_geo && regen) len += snprintf(line + len, sizeof(line) - (size_t)len, "sinh %.1fs | ", gen_s);
        for (int i = 0; i < nh; i++)
            len += snprintf(line + len, sizeof(line) - (size_t)len, "%s %.1fms | ", HEAP_LABEL[heaps[i]], times[heaps[i]]);
        snprintf(line + len, sizeof(line) - (size_t)len, "con ~%s", eta_s);
        emit("PROGRESS", "%lld %lld", run + 1, runs);
        emit("LOG", "%s", line);
        (void)t_run;
    }

    fclose(csv);
    sssp_free(&r);
    free(comp);
    graph_free(g);
    emit("DONE", "bench %s xong %lld lan chay trong %.1f s -> %s", tag, runs, (now_ms() - t_start) / 1000, out_path);
    return 0;
}
