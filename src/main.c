#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "graph.h"
#include "metrics.h"
#include "dijkstra.h"
#include "tracer.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

static void append_csv_row(const char *csv_path, const char *graph_type, const GraphStats *st,
                           int num_sources, const HeapMetrics *mb, const HeapMetrics *mf,
                           const HeapMetrics *mp) {
    if (!csv_path || csv_path[0] == '\0') return;
    int need_header = 0;
    FILE *check = fopen(csv_path, "r");
    if (!check) {
        need_header = 1;
    } else {
        fclose(check);
    }

    FILE *f = fopen(csv_path, "a");
    if (!f) return;
    if (need_header) {
        fprintf(f, "graph_type,V,E,density,num_sources,"
                   "bin_ms,fib_ptr_ms,fib_pool_ms,"
                   "bin_mem_kb,fib_ptr_mem_kb,fib_pool_mem_kb,"
                   "bin_dec,fib_dec,bin_ops,fib_ptr_ops,fib_pool_ops,"
                   "fib_cuts,fib_cascading_cuts,c_bin,c_fib\n");
    }
    fprintf(f, "%s,%d,%d,%.6f,%d,%.4f,%.4f,%.4f,%.2f,%.2f,%.2f,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%.4f,%.4f\n",
            graph_type, st->num_vertices, st->num_edges, st->density, num_sources,
            mb->elapsed_ms, mf->elapsed_ms, mp->elapsed_ms,
            (double)mb->peak_memory_bytes / 1024.0,
            (double)mf->peak_memory_bytes / 1024.0,
            (double)mp->peak_memory_bytes / 1024.0,
            (unsigned long long)mb->decrease_keys,
            (unsigned long long)mf->decrease_keys,
            (unsigned long long)metrics_total_ops(mb),
            (unsigned long long)metrics_total_ops(mf),
            (unsigned long long)metrics_total_ops(mp),
            (unsigned long long)mf->cuts,
            (unsigned long long)mf->cascading_cuts,
            metrics_const_binary(mb, st->num_vertices, st->num_edges),
            metrics_const_fib(mf, st->num_vertices, st->num_edges));
    fclose(f);
}

static int run_single_benchmark(const char *graph_type, int V, double param,
                                int num_sources, uint64_t seed, const char *csv_path,
                                int verbose) {
    if (V < 2) V = 2;
    if (num_sources < 1) num_sources = 1;
    if (num_sources > V) num_sources = V;
    // Với đồ thị dense_adversarial, nguồn tối ưu nhất để ép Theta(E) Decrease-Key là đỉnh 0
    int effective_sources = (strcmp(graph_type, "dense_adversarial") == 0) ? 1 : num_sources;

    Graph *g = graph_generate_by_name(graph_type, V, param, seed);
    if (!g) {
        fprintf(stderr, "[ERROR] Loai do thi khong hop le: %s\n", graph_type);
        return 1;
    }

    GraphStats st = graph_compute_stats(g);
    double *d_bin = (double *)malloc((size_t)V * sizeof(double));
    double *d_fib = (double *)malloc((size_t)V * sizeof(double));
    double *d_pool = (double *)malloc((size_t)V * sizeof(double));
    int *p_bin = (int *)malloc((size_t)V * sizeof(int));
    int *p_fib = (int *)malloc((size_t)V * sizeof(int));
    int *p_pool = (int *)malloc((size_t)V * sizeof(int));

    HeapMetrics acc_b, acc_f, acc_p;
    metrics_init(&acc_b);
    metrics_init(&acc_f);
    metrics_init(&acc_p);

    int all_ok = 1;
    for (int s = 0; s < effective_sources; s++) {
        int src = (effective_sources == 1) ? 0 : (int)(((int64_t)s * V) / effective_sources);
        HeapMetrics mb, mf, mp;
        dijkstra_binary_heap(g, src, d_bin, p_bin, &mb);
        dijkstra_fib_heap_ptr(g, src, d_fib, p_fib, &mf);
        dijkstra_fib_heap_pool(g, src, d_pool, p_pool, &mp);

        if (!verify_distances(V, d_bin, d_fib) || !verify_distances(V, d_bin, d_pool)) {
            all_ok = 0;
        }
        metrics_accumulate(&acc_b, &mb);
        metrics_accumulate(&acc_f, &mf);
        metrics_accumulate(&acc_p, &mp);
    }

    metrics_average(&acc_b, effective_sources);
    metrics_average(&acc_f, effective_sources);
    metrics_average(&acc_p, effective_sources);

    if (verbose) {
        printf("=====================================================================================\n");
        printf(" KET QUA SO SANH DIJKSTRA: BINARY HEAP vs FIBONACCI HEAP (CON TRO 48B & POOL 32B)\n");
        printf("=====================================================================================\n");
        printf(" Thong ke dau vao:\n");
        printf("   - Loai do thi   : %s (seed = %llu, so dinh nguon lay TB = %d)\n",
               graph_type, (unsigned long long)seed, effective_sources);
        printf("   - Quy mo        : V = %d dinh, E = %d canh (mat do = %.4f)\n",
               st.num_vertices, st.num_edges, st.density);
        printf("   - Bac ra (deg)  : min = %d, max = %d, trung binh = %.2f\n",
               st.min_degree, st.max_degree, st.avg_degree);
        printf("   - Trong so (w)  : min = %.1f, max = %.1f, trung binh = %.1f\n",
               st.min_weight, st.max_weight, st.avg_weight);
        printf("   - Kiem chung    : %s\n",
               all_ok ? "[OK] Ket qua duong di ngan nhat khop 100% giua ca 3 cau truc Heap"
                      : "[ERROR] PHAT HIEN SAI LECH KHOANG CACH!");
        printf("-------------------------------------------------------------------------------------\n");
        printf(" %-28s | %15s | %15s | %15s\n",
               "Chi tieu danh gia", "Binary Heap", "FibHeap (Ptr)", "FibHeap (Pool)");
        printf("-------------------------------------------------------------------------------------\n");
        printf(" %-28s | %12.3f ms | %12.3f ms | %12.3f ms\n",
               "Thoi gian chay TB", acc_b.elapsed_ms, acc_f.elapsed_ms, acc_p.elapsed_ms);
        printf(" %-28s | %11zu B   | %11zu B   | %11zu B\n",
               "Kich thuoc struct / nut", acc_b.bytes_per_node, acc_f.bytes_per_node, acc_p.bytes_per_node);
        printf(" %-28s | %12.2f KB | %12.2f KB | %12.2f KB\n",
               "Bo nho dinh cua Heap",
               (double)acc_b.peak_memory_bytes / 1024.0,
               (double)acc_f.peak_memory_bytes / 1024.0,
               (double)acc_p.peak_memory_bytes / 1024.0);
        printf(" %-28s | %15llu | %15llu | %15llu\n",
               "So phep Insert",
               (unsigned long long)acc_b.inserts,
               (unsigned long long)acc_f.inserts,
               (unsigned long long)acc_p.inserts);
        printf(" %-28s | %15llu | %15llu | %15llu\n",
               "So phep Extract-Min",
               (unsigned long long)acc_b.extract_mins,
               (unsigned long long)acc_f.extract_mins,
               (unsigned long long)acc_p.extract_mins);
        printf(" %-28s | %15llu | %15llu | %15llu\n",
               "So phep Decrease-Key",
               (unsigned long long)acc_b.decrease_keys,
               (unsigned long long)acc_f.decrease_keys,
               (unsigned long long)acc_p.decrease_keys);
        printf(" %-28s | %15llu | %15llu | %15llu\n",
               "So phep so sanh khoa",
               (unsigned long long)acc_b.key_comparisons,
               (unsigned long long)acc_f.key_comparisons,
               (unsigned long long)acc_p.key_comparisons);
        printf(" %-28s | %15llu | %15llu | %15llu\n",
               "Swap (Bin) / Link (Fib)",
               (unsigned long long)acc_b.swaps_or_links,
               (unsigned long long)acc_f.swaps_or_links,
               (unsigned long long)acc_p.swaps_or_links);
        printf(" %-28s | %15llu | %15llu | %15llu\n",
               "Buoc Consolidate (Fib)",
               (unsigned long long)acc_b.consolidates,
               (unsigned long long)acc_f.consolidates,
               (unsigned long long)acc_p.consolidates);
        printf(" %-28s | %15llu | %15llu | %15llu\n",
               "Cut / Cascading-Cut",
               (unsigned long long)acc_b.cuts,
               (unsigned long long)acc_f.cuts,
               (unsigned long long)acc_p.cuts);
        printf(" %-28s | %15llu | %15llu | %15llu\n",
               "  (rieng Cascading-Cut)",
               (unsigned long long)acc_b.cascading_cuts,
               (unsigned long long)acc_f.cascading_cuts,
               (unsigned long long)acc_p.cascading_cuts);
        printf(" %-28s | %15llu | %15llu | %15llu\n",
               "Tong thao tac co ban",
               (unsigned long long)metrics_total_ops(&acc_b),
               (unsigned long long)metrics_total_ops(&acc_f),
               (unsigned long long)metrics_total_ops(&acc_p));
        printf(" %-28s | %15.4f | %15.4f | %15.4f\n",
               "He so hang thuc nghiem C",
               metrics_const_binary(&acc_b, st.num_vertices, st.num_edges),
               metrics_const_fib(&acc_f, st.num_vertices, st.num_edges),
               metrics_const_fib(&acc_p, st.num_vertices, st.num_edges));
        printf("=====================================================================================\n");
        // Dòng tóm tắt máy đọc được cho biểu đồ Canvas bên Python
        printf("SUMMARY_METRICS|bin_ms=%.4f|fib_ptr_ms=%.4f|fib_pool_ms=%.4f|"
               "bin_ops=%llu|fib_ptr_ops=%llu|fib_pool_ops=%llu|"
               "bin_kb=%.2f|fib_ptr_kb=%.2f|fib_pool_kb=%.2f|dec=%llu\n",
               acc_b.elapsed_ms, acc_f.elapsed_ms, acc_p.elapsed_ms,
               (unsigned long long)metrics_total_ops(&acc_b),
               (unsigned long long)metrics_total_ops(&acc_f),
               (unsigned long long)metrics_total_ops(&acc_p),
               (double)acc_b.peak_memory_bytes / 1024.0,
               (double)acc_f.peak_memory_bytes / 1024.0,
               (double)acc_p.peak_memory_bytes / 1024.0,
               (unsigned long long)acc_b.decrease_keys);
    }

    append_csv_row(csv_path, graph_type, &st, effective_sources, &acc_b, &acc_f, &acc_p);

    free(d_bin); free(d_fib); free(d_pool);
    free(p_bin); free(p_fib); free(p_pool);
    graph_free(g);
    return all_ok ? 0 : 1;
}

static int run_suite(const char *csv_path) {
    // Xóa file cũ nếu có để ghi mới sạch sẽ
    remove(csv_path);
    const char *types[4] = {"sparse_road", "medium_random", "dense_random", "dense_adversarial"};
    double params[4] = {3.5, 0.0, 0.5, 1.0};
    int sizes[5] = {200, 500, 1000, 2000, 3000};

    printf("Dang chay bo thuc nghiem tong hop (4 loai do thi x 5 quy mo V = 200..3000)...\n");
    printf("%-18s %5s %9s | %8s %8s %8s | %10s %10s | %9s\n",
           "Loai do thi", "V", "E", "Bin(ms)", "FibP(ms)", "Pool(ms)", "BinOps", "FibOps", "DecKeys");
    printf("-----------------------------------------------------------------------------------------------\n");

    for (int t = 0; t < 4; t++) {
        for (int s = 0; s < 5; s++) {
            int V = sizes[s];
            int num_src = (V <= 1000) ? 3 : 1;
            Graph *g = graph_generate_by_name(types[t], V, params[t], 42);
            GraphStats st = graph_compute_stats(g);
            int eff_src = (strcmp(types[t], "dense_adversarial") == 0) ? 1 : num_src;

            double *d_bin = (double *)malloc((size_t)V * sizeof(double));
            double *d_fib = (double *)malloc((size_t)V * sizeof(double));
            double *d_pool = (double *)malloc((size_t)V * sizeof(double));
            int *p_bin = (int *)malloc((size_t)V * sizeof(int));
            int *p_fib = (int *)malloc((size_t)V * sizeof(int));
            int *p_pool = (int *)malloc((size_t)V * sizeof(int));

            HeapMetrics acc_b, acc_f, acc_p;
            metrics_init(&acc_b); metrics_init(&acc_f); metrics_init(&acc_p);

            for (int k = 0; k < eff_src; k++) {
                int src = (eff_src == 1) ? 0 : (int)(((int64_t)k * V) / eff_src);
                HeapMetrics mb, mf, mp;
                dijkstra_binary_heap(g, src, d_bin, p_bin, &mb);
                dijkstra_fib_heap_ptr(g, src, d_fib, p_fib, &mf);
                dijkstra_fib_heap_pool(g, src, d_pool, p_pool, &mp);
                if (!verify_distances(V, d_bin, d_fib) || !verify_distances(V, d_bin, d_pool)) {
                    fprintf(stderr, "[ERROR] Sai lech khoang cach tai %s V=%d!\n", types[t], V);
                    return 1;
                }
                metrics_accumulate(&acc_b, &mb);
                metrics_accumulate(&acc_f, &mf);
                metrics_accumulate(&acc_p, &mp);
            }
            metrics_average(&acc_b, eff_src);
            metrics_average(&acc_f, eff_src);
            metrics_average(&acc_p, eff_src);

            printf("%-18s %5d %9d | %8.3f %8.3f %8.3f | %10llu %10llu | %9llu\n",
                   types[t], st.num_vertices, st.num_edges,
                   acc_b.elapsed_ms, acc_f.elapsed_ms, acc_p.elapsed_ms,
                   (unsigned long long)metrics_total_ops(&acc_b),
                   (unsigned long long)metrics_total_ops(&acc_f),
                   (unsigned long long)acc_b.decrease_keys);
            fflush(stdout);

            append_csv_row(csv_path, types[t], &st, eff_src, &acc_b, &acc_f, &acc_p);

            free(d_bin); free(d_fib); free(d_pool);
            free(p_bin); free(p_fib); free(p_pool);
            graph_free(g);
        }
    }
    printf("Hoan tat! Da luu bang so lieu CSV tai: %s\n", csv_path);
    return 0;
}

static void print_usage(void) {
    printf("Su dung:\n");
    printf("  dijkstra_engine.exe bench <graph_type> <V> <param> <num_sources> <seed> [csv_path]\n");
    printf("    graph_type: sparse_road | medium_random | dense_random | dense_adversarial\n");
    printf("  dijkstra_engine.exe suite <output_csv_path>\n");
    printf("  dijkstra_engine.exe trace <input_graph_txt> <src> <target_or_-1> <output_json>\n");
}

int main(int argc, char **argv) {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
#endif
    if (argc < 2) {
        print_usage();
        return 1;
    }

    if (strcmp(argv[1], "bench") == 0 && argc >= 7) {
        const char *gtype = argv[2];
        int V = atoi(argv[3]);
        double param = atof(argv[4]);
        int num_src = atoi(argv[5]);
        uint64_t seed = (uint64_t)strtoull(argv[6], NULL, 10);
        const char *csv_path = (argc >= 8) ? argv[7] : NULL;
        return run_single_benchmark(gtype, V, param, num_src, seed, csv_path, 1);
    } else if (strcmp(argv[1], "suite") == 0 && argc >= 3) {
        return run_suite(argv[2]);
    } else if (strcmp(argv[1], "trace") == 0 && argc >= 6) {
        const char *in_path = argv[2];
        int src = atoi(argv[3]);
        int target = atoi(argv[4]);
        const char *out_json = argv[5];
        Graph *g = graph_load_from_file(in_path);
        if (!g) {
            fprintf(stderr, "[ERROR] Khong doc duoc file do thi: %s\n", in_path);
            return 1;
        }
        int rc = run_dijkstra_trace_json(g, src, target, out_json);
        graph_free(g);
        return rc;
    }

    print_usage();
    return 1;
}
