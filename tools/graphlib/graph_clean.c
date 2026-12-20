/* ======================================================================================
 * tools/graphlib/graph_clean.c — Khử cạnh trùng và đếm thành phần liên thông (xem graph_clean.h).
 * ====================================================================================== */
#include "graph_clean.h"

#include <stdlib.h>

/* --------------------------------------------------------------------------------------
 * graph_dedup — loại khuyên và cạnh trùng, giữ trọng số nhỏ nhất. Độ phức tạp O(n + m).
 *
 * Cách làm: duyệt đoạn kề của từng đỉnh u; dùng mảng stamp[v] ghi "v đã xuất hiện trong danh
 * sách kề của đỉnh u rồi" (stamp[v] == u) và slot[v] ghi ô đầu ra đang chứa cung u -> v.
 * Gặp v lần đầu: ghi cung ra. Gặp lại: chỉ cập nhật trọng số nếu nhỏ hơn.
 * TẠI SAO không sắp xếp (qsort): sắp xếp tốn O(m log d) và với đồ thị 10^8 cạnh phải sinh lại
 * 100 lần thì quá chậm; đánh dấu chỉ cần một lượt duyệt. Hệ quả: thứ tự đỉnh kề giữ nguyên
 * thứ tự xuất hiện lần đầu (không sắp xếp theo số hiệu đỉnh) — Dijkstra không cần thứ tự này.
 * TẠI SAO giữ trọng số nhỏ nhất: đường ngắn nhất chỉ bao giờ dùng cạnh nhẹ nhất trong các
 * cạnh song song.
 * TẠI SAO không mất đối xứng: cạnh trùng sinh ra 2 cung ở mỗi đầu mút với cùng trọng số nên
 * "giữ nhỏ nhất" ở đầu này cũng chính là giữ nhỏ nhất ở đầu kia.
 * TẠI SAO ghi đè tại chỗ an toàn: vị trí ghi `out` không bao giờ vượt quá vị trí đang đọc.
 * -------------------------------------------------------------------------------------- */
int64_t graph_dedup(graph_t *g) {
    int32_t n = g->n;
    int32_t *stamp = core_alloc((size_t)(n > 0 ? n : 1) * sizeof(int32_t), "dedup.stamp");
    int64_t *slot = core_alloc((size_t)(n > 0 ? n : 1) * sizeof(int64_t), "dedup.slot");
    for (int32_t v = 0; v < n; v++) stamp[v] = -1;

    int64_t out = 0;                                      /* vị trí ghi kế tiếp trong adj[]/w[] */
    for (int32_t u = 0; u < n; u++) {
        int64_t s = g->offset[u], e = g->offset[u + 1];   /* còn là giá trị CŨ của đỉnh u */
        g->offset[u] = out;                               /* đoạn mới của u bắt đầu ở đây */
        for (int64_t a = s; a < e; a++) {
            int32_t v = g->adj[a];
            if (v == u) continue;                         /* bỏ khuyên u–u */
            if (stamp[v] == u) {                          /* cung u -> v đã có: giữ trọng số nhỏ hơn */
                if (g->w[a] < g->w[slot[v]]) g->w[slot[v]] = g->w[a];
            } else {                                      /* gặp v lần đầu trong danh sách của u */
                stamp[v] = u;
                slot[v] = out;
                g->adj[out] = v;
                g->w[out] = g->w[a];
                out++;
            }
        }
    }
    g->offset[n] = out;
    free(stamp);
    free(slot);

    /* Mỗi cạnh = 2 cung nên số cạnh = số cung / 2. */
    int64_t removed = g->m - out / 2;
    g->m = out / 2;
    return removed;
}

/* --------------------------------------------------------------------------------------
 * graph_components — BFS từ từng đỉnh chưa thăm; mỗi lần BFS tìm ra một thành phần.
 * Hàng đợi BFS là một mảng n phần tử (mỗi đỉnh vào hàng đợi đúng 1 lần).
 * -------------------------------------------------------------------------------------- */
int32_t graph_components(const graph_t *g, int32_t *comp_id, int32_t *largest_id, int32_t *largest_size) {
    int32_t n = g->n;
    int32_t *queue = core_alloc((size_t)(n > 0 ? n : 1) * sizeof(int32_t), "components.queue");
    for (int32_t v = 0; v < n; v++) comp_id[v] = -1;

    int32_t count = 0, best_id = -1, best_size = 0;
    for (int32_t s = 0; s < n; s++) {
        if (comp_id[s] != -1) continue;             /* đã thuộc một thành phần trước đó */
        int32_t head = 0, tail = 0;
        queue[tail++] = s;
        comp_id[s] = count;
        while (head < tail) {                       /* BFS */
            int32_t u = queue[head++];
            for (int64_t a = g->offset[u]; a < g->offset[u + 1]; a++) {
                int32_t v = g->adj[a];
                if (comp_id[v] == -1) {
                    comp_id[v] = count;
                    queue[tail++] = v;
                }
            }
        }
        if (tail > best_size) { best_size = tail; best_id = count; }  /* tail = kích thước thành phần */
        count++;
    }
    free(queue);
    if (largest_id) *largest_id = best_id;
    if (largest_size) *largest_size = best_size;
    return count;
}
