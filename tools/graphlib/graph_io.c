/* ======================================================================================
 * tools/graphlib/graph_io.c — Đọc/ghi file đồ thị định dạng chuẩn (xem graph_io.h).
 * ====================================================================================== */
#include "graph_io.h"
#include "util.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LINE_MAX_LEN 512
#define PROGRESS_EVERY 5000000   /* cứ 5 triệu dòng báo tiến độ một lần */

/* Bỏ qua khoảng trắng đầu chuỗi. */
static const char *skip_space(const char *p) {
    while (*p == ' ' || *p == '\t') p++;
    return p;
}

graph_t *graph_load(const char *path, int want_coords) {
    /* Bước 1: mở file. Dùng bộ đệm 1 MB và chế độ nhị phân ("rb") cho nhanh với file hàng GB. */
    FILE *f = fopen(path, "rb");
    if (!f) {
        emit("ERROR", "Khong mo duoc file %s", path);
        return NULL;
    }
    setvbuf(f, NULL, _IOFBF, 1 << 20);
    char line[LINE_MAX_LEN];

    /* Bước 2: dòng đầu "n m". */
    long long n = 0, m = 0;
    if (!fgets(line, sizeof(line), f) || sscanf(line, "%lld %lld", &n, &m) != 2 ||
        n < 1 || n > INT32_MAX || m < 0) {
        emit("ERROR", "dong 1: can 'n m' hop le (n>=1)");
        fclose(f);
        return NULL;
    }
    long long total_lines = m + (want_coords ? n : 0);

    /* Bước 3: đọc m dòng cạnh "u v d" vào mảng edge_t. */
    edge_t *edges = core_alloc((size_t)(m > 0 ? m : 1) * sizeof(edge_t), "mang canh");
    for (long long i = 0; i < m; i++) {
        if (!fgets(line, sizeof(line), f)) {
            emit("ERROR", "dong %lld: file ket thuc som (can %lld dong canh)", i + 2, m);
            free(edges);
            fclose(f);
            return NULL;
        }
        char *p = line, *q;
        long long u = strtoll(p, &q, 10); if (q == p) goto bad_edge; p = q;
        long long v = strtoll(p, &q, 10); if (q == p) goto bad_edge; p = q;
        long long d = strtoll(p, &q, 10); if (q == p) goto bad_edge;
        if (u < 0 || u >= n || v < 0 || v >= n || d < 0) goto bad_edge;
        /* TẠI SAO d >= 0: Dijkstra chỉ đúng với trọng số không âm. */
        edges[i].u = (int32_t)u;
        edges[i].v = (int32_t)v;
        edges[i].w = (dist_t)d;
        if ((i + 1) % PROGRESS_EVERY == 0) {
            emit("PROGRESS", "%lld %lld", i + 1, total_lines);
            emit("LOG", "Dang doc canh: %lld / %lld (%.0f%%)", i + 1, m, 100.0 * (double)(i + 1) / (double)m);
        }
        continue;
    bad_edge:
        emit("ERROR", "dong %lld: canh khong hop le: %.60s", i + 2, line);
        free(edges);
        fclose(f);
        return NULL;
    }

    /* Bước 4: xây CSR rồi giải phóng mảng cạnh ngay (mảng này tốn 16 byte/cạnh). */
    graph_t *g = graph_from_edges((int32_t)n, edges, m);
    free(edges);
    if (!g) {
        fclose(f);
        return NULL;
    }

    /* Bước 5 (tùy chọn): đọc n dòng đỉnh "i name x y"; chỉ giữ tọa độ. */
    if (want_coords) {
        g->x = core_alloc((size_t)n * sizeof(double), "toa do x");
        g->y = core_alloc((size_t)n * sizeof(double), "toa do y");
        for (long long i = 0; i < n; i++) {
            if (!fgets(line, sizeof(line), f)) {
                emit("ERROR", "dong %lld: file ket thuc som (can %lld dong dinh)", m + i + 2, n);
                graph_free(g);
                fclose(f);
                return NULL;
            }
            char *p = line, *q;
            long long id = strtoll(p, &q, 10);
            if (q == p || id != i) goto bad_vertex;
            p = (char *)skip_space(q);
            while (*p && *p != ' ' && *p != '\t') p++;      /* bỏ qua cột tên (không chứa dấu cách) */
            g->x[i] = strtod(p, &q); if (q == p) goto bad_vertex; p = q;
            g->y[i] = strtod(p, &q); if (q == p) goto bad_vertex;
            if ((m + i + 1) % PROGRESS_EVERY == 0)
                emit("PROGRESS", "%lld %lld", m + i + 1, total_lines);
            continue;
        bad_vertex:
            emit("ERROR", "dong %lld: dong dinh khong hop le: %.60s", m + i + 2, line);
            graph_free(g);
            fclose(f);
            return NULL;
        }
    }
    if (total_lines >= PROGRESS_EVERY)                  /* file nhỏ: không in gì để đầu ra gọn */
        emit("PROGRESS", "%lld %lld", total_lines, total_lines);
    fclose(f);
    return g;
}

int graph_save(const graph_t *g, const char *path, char **names) {
    FILE *f = fopen(path, "wb");
    if (!f) {
        emit("ERROR", "Khong ghi duoc file %s", path);
        return 1;
    }
    setvbuf(f, NULL, _IOFBF, 1 << 20);

    /* Bước 1: đếm số cạnh sẽ ghi (mỗi cạnh ghi một lần, từ đầu nhỏ sang đầu lớn).
     * TẠI SAO đếm lại thay vì dùng g->m: khuyên u–u (nếu còn) không được ghi, header phải khớp. */
    long long written = 0;
    for (int32_t u = 0; u < g->n; u++)
        for (int64_t a = g->offset[u]; a < g->offset[u + 1]; a++)
            if (g->adj[a] > u) written++;
    fprintf(f, "%d %lld\n", g->n, written);

    /* Bước 2: ghi các cạnh "u v d". */
    for (int32_t u = 0; u < g->n; u++)
        for (int64_t a = g->offset[u]; a < g->offset[u + 1]; a++)
            if (g->adj[a] > u)
                fprintf(f, "%d %d %lld\n", u, g->adj[a], (long long)g->w[a]);

    /* Bước 3: ghi các đỉnh "i name x y". */
    for (int32_t i = 0; i < g->n; i++) {
        double x = g->x ? g->x[i] : 0.0, y = g->y ? g->y[i] : 0.0;
        if (names) fprintf(f, "%d %s %.6f %.6f\n", i, names[i], x, y);
        else       fprintf(f, "%d %d %.6f %.6f\n", i, i + 1, x, y);
    }
    int err = ferror(f);
    fclose(f);
    return err ? 1 : 0;
}
