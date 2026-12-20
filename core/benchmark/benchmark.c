// ======================================================================================
// core/benchmark/benchmark.c — Chương trình ĐO HIỆU NĂNG ba hàng đợi ưu tiên trong Dijkstra
// (biên dịch thành bin/benchmark.exe).
//
// VIỆC CHƯƠNG TRÌNH LÀM
//   Chạy Dijkstra NHIỀU lần trên cùng một loại đồ thị, mỗi lần chạy lần lượt với từng heap
//   (Binary Heap, Fibonacci Heap con trỏ, Fibonacci Heap chỉ số 32 bit), đo thời gian và đọc bộ
//   đếm thao tác, rồi:
//     - ghi kết quả THÔ ra file CSV: mỗi dòng = một lần chạy của MỘT heap;
//     - in từng kết quả ra màn hình (stdout) theo dạng dòng có tiền tố, để giao diện (gui) và các
//       script Python (benchmark/run_experiments.py) đọc được ngay trong lúc chạy.
//   Chương trình KHÔNG tính trung bình hay vẽ biểu đồ: việc thống kê do benchmark/aggregate.py làm
//   từ file CSV thô.
//
// CÁCH GỌI (mọi tham số đều có dạng "--tên giá trị")
//   benchmark --type geo|adv|band|file [--input F] [--n N] [--m M] [--k K]
//             --runs R [--seed S] [--heaps bh,fh,fhp] [--regen 1]
//             --out results/raw/TAG.csv --tag TAG
//     --type  : loại đồ thị
//                 geo  = đồ thị ngẫu nhiên "mô phỏng thực tế" (N đỉnh, khoảng M cạnh);
//                 adv  = đồ thị "đối kháng" đầy đủ n đỉnh (mọi lần nới lỏng đều là decrease-key);
//                 band = đồ thị đối kháng dạng dải, mỗi đỉnh nối với k đỉnh kế tiếp;
//                 file = đọc từ file định dạng chuẩn (--input), ví dụ dữ liệu đường bộ thật;
//     --runs  : số lần chạy (mỗi lần chạy đủ các heap được chọn);
//     --seed  : hạt giống ngẫu nhiên (để mọi lần chạy lại cho đúng cùng đồ thị, cùng đỉnh nguồn);
//     --heaps : danh sách heap cần đo, cách nhau bởi dấu phẩy;
//     --regen : 1 = với geo, sinh đồ thị MỚI ở mỗi lần chạy (seed + số thứ tự lần chạy);
//     --out   : file CSV (ghi tiếp vào cuối nếu đã có);   --tag : tên cấu hình, ghi vào mỗi dòng CSV.
//
// CÁC DÒNG IN RA MÀN HÌNH (mỗi dòng bắt đầu bằng một tiền tố; xem emit() trong tools/graphlib/util.c)
//   LOG      : thông báo cho người đọc;          PROGRESS : "đã chạy  tổng số" (cho thanh tiến độ);
//   GRAPH    : đặc tính đồ thị (JSON);            RUN      : kết quả một lần chạy của một heap (JSON);
//   DONE     : đã xong;                           ERROR    : lỗi, chương trình dừng.
//
// QUY TRÌNH (hàm main)
//   Bước 1. Đọc và kiểm tra tham số.
//   Bước 2. Mở file CSV (ghi tiếp; thêm dòng tiêu đề nếu file còn mới).
//   Bước 3. Chuẩn bị đồ thị: đọc file / sinh một lần (adv, band) / để Bước 4 sinh (geo).
//   Bước 4. Mỗi lần chạy: chọn đỉnh nguồn; chạy lần lượt các heap (thứ tự xoay vòng); BẤM GIỜ
//           quanh lời gọi Dijkstra; kiểm tra các heap cho cùng một kết quả; ghi CSV; in tiến độ.
//   Bước 5. Giải phóng bộ nhớ, báo xong.
//
// PHÂN CÔNG VỚI PHẦN CÒN LẠI CỦA core/
//   Cấu trúc dữ liệu (data_structures/) và thuật toán (algorithms/) không đo thời gian, không đọc
//   file, không in gì. Chương trình này là nơi DUY NHẤT trong core/ làm các việc đó: bấm giờ, chọn
//   nguồn, kiểm tra chéo kết quả, ghi file. Đọc file đồ thị và sinh đồ thị dùng thư viện công cụ
//   tools/graphlib/.
// ======================================================================================
#include <stdio.h>    // FILE, fopen, fprintf, fflush, fclose, snprintf, printf
#include <stdlib.h>   // free
#include <string.h>   // strcmp, strncpy, strtok

#include "../algorithms/dijkstra.h"            // dijkstra_bh/_fh/_fhp, sssp_result_t, op_stats_t
#include "../../tools/graphlib/graph_clean.h"  // graph_components: tìm thành phần liên thông
#include "../../tools/graphlib/graph_gen.h"    // gen_geo, gen_adv, gen_band: sinh đồ thị
#include "../../tools/graphlib/graph_io.h"     // graph_load: đọc đồ thị từ file
#include "../../tools/graphlib/graph_stats.h"  // graph_bytes, graph_print_stats_json
#include "../../tools/graphlib/util.h"         // emit, arg_str, arg_int, now_ms, peak_rss_mb, rng_below

// --------------------------------------------------------------------------------------
// Tên các heap
// --------------------------------------------------------------------------------------

// Số hiệu ba loại heap. Giá trị 0, 1, 2 được dùng làm CHỈ SỐ của hai mảng tên bên dưới và của
// mảng times[] trong main, nên phải bắt đầu từ 0 và liên tiếp.
typedef enum { H_BH = 0, H_FH = 1, H_FHP = 2 } heap_id_t;

// Tên ngắn: dùng trong tham số --heaps, trong cột "heap" của CSV và trong dòng RUN.
static const char *HEAP_NAME[3] = {"bh", "fh", "fhp"};
// Nhãn in hoa: chỉ dùng trong dòng LOG tiến độ cho dễ đọc.
static const char *HEAP_LABEL[3] = {"BH", "FH", "FHP"};

// --------------------------------------------------------------------------------------
// Các hàm phụ
// --------------------------------------------------------------------------------------

// run_heap — chạy MỘT lần Dijkstra với heap h và đo thời gian chạy.
//   h   : loại heap cần dùng;
//   g   : đồ thị;   src : đỉnh nguồn;
//   r   : nơi nhận kết quả (đã cấp bằng sssp_alloc; mỗi lần chạy ghi đè toàn bộ);
//   st  : nơi nhận bộ đếm thao tác (hàm Dijkstra tự xóa về 0 ở đầu mỗi lần chạy).
// Trả về thời gian chạy, đơn vị mili-giây.
// Ý tưởng: đọc đồng hồ ngay trước và ngay sau lời gọi rồi lấy hiệu. Phần đo CHỈ gồm lời gọi
// Dijkstra; trong đó đã có cả việc khởi tạo/giải phóng heap và khởi tạo mảng kết quả.
// TẠI SAO tính cả khởi tạo heap: mỗi heap có chi phí chuẩn bị khác nhau (ví dụ Fibonacci Heap
// chỉ số 32 bit cấp sẵn mảng nút cho mọi đỉnh); bỏ qua phần này thì so sánh sẽ không công bằng.
static double run_heap(heap_id_t h, const graph_t *g, int32_t src, sssp_result_t *r, op_stats_t *st) {
    double t0 = now_ms();                      // thời điểm bắt đầu (đồng hồ tăng đơn điệu)
    if (h == H_BH) dijkstra_bh(g, src, r, st);         // gọi TRỰC TIẾP phiên bản của từng heap
    else if (h == H_FH) dijkstra_fh(g, src, r, st);
    else dijkstra_fhp(g, src, r, st);
    return now_ms() - t0;                      // thời gian đã trôi qua
}

// sssp_checksum — tính "dấu vân tay" 64 bit của kết quả một lần chạy.
//   r : kết quả cần tính;   n : số đỉnh của đồ thị.
// Trả về một số 64 bit; hai kết quả cho cùng số này thì (gần như chắc chắn) giống nhau.
// Dùng để KIỂM TRA CHÉO: cùng đồ thị, cùng nguồn thì ba heap phải cho cùng khoảng cách tới mọi
// đỉnh; nếu checksum khác nhau thì có heap cài đặt sai.
// Ý tưởng: băm FNV-1a — đi qua từng đỉnh theo thứ tự 0..n-1, trộn giá trị của đỉnh vào biến băm
// h bằng phép XOR rồi nhân với một số nguyên tố lớn (phép nhân tự "tràn" theo modulo 2^64).
//   - Đỉnh đã chốt góp khoảng cách dist[v]; đỉnh không tới được góp một giá trị đặc biệt (~0 =
//     mọi bit bằng 1) để phân biệt với đỉnh có khoảng cách thật.
//   - Không dùng prev[]: khi có nhiều đường ngắn nhất dài bằng nhau, các heap có thể chọn đỉnh
//     trước khác nhau mà vẫn đúng.
// TẠI SAO băm theo thứ tự thay vì cộng dồn các khoảng cách: nếu hai đỉnh bị tráo khoảng cách cho
// nhau thì tổng không đổi, nhưng giá trị băm sẽ đổi.
static uint64_t sssp_checksum(const sssp_result_t *r, int32_t n) {
    uint64_t h = 1469598103934665603ULL;       // giá trị khởi đầu chuẩn của FNV-1a 64 bit
    for (int32_t v = 0; v < n; v++) {
        uint64_t x = (r->state[v] == ST_DONE) ? (uint64_t)r->dist[v] : ~0ULL;
        h = (h ^ x) * 1099511628211ULL;        // 1099511628211 = số nguyên tố chuẩn của FNV-1a 64 bit
    }
    return h ^ (uint64_t)r->reached;           // trộn thêm số đỉnh tới được
}

// parse_heaps — đổi chuỗi tham số --heaps (ví dụ "bh,fh,fhp" hoặc "fh") thành danh sách heap.
//   s   : chuỗi tham số;
//   out : mảng (tối thiểu 3 phần tử) nhận các heap theo đúng thứ tự trong chuỗi.
// Trả về số heap đọc được (1..3), hoặc -1 nếu có tên không hợp lệ hoặc quá 3 tên.
// Ý tưởng: chép chuỗi sang bộ đệm riêng, cắt theo dấu phẩy bằng strtok, so từng mẩu với HEAP_NAME.
// TẠI SAO phải chép sang buf: strtok GHI ĐÈ dấu phẩy bằng ký tự kết thúc chuỗi, không được làm
// hỏng chuỗi gốc (thuộc argv).
static int parse_heaps(const char *s, heap_id_t *out) {
    int cnt = 0;                               // số heap đã đọc được
    char buf[64];
    strncpy(buf, s, sizeof(buf) - 1);          // chép tối đa 63 ký tự
    buf[sizeof(buf) - 1] = 0;                  // strncpy không tự thêm ký tự kết thúc khi chuỗi quá dài
    for (char *tok = strtok(buf, ","); tok; tok = strtok(NULL, ",")) {   // lần lượt từng mẩu giữa các dấu phẩy
        int found = -1;                        // số hiệu heap trùng tên với mẩu này (-1 = không có)
        for (int i = 0; i < 3; i++)
            if (strcmp(tok, HEAP_NAME[i]) == 0) found = i;
        if (found < 0 || cnt >= 3) return -1;  // tên lạ, hoặc nhiều hơn 3 tên
        out[cnt++] = (heap_id_t)found;
    }
    return cnt;
}

// fmt_eta — viết khoảng thời gian sec (giây) thành chuỗi ngắn dễ đọc: "1h05m", "2m10s" hoặc "45s".
//   buf, size : bộ đệm nhận chuỗi và kích thước của nó;   sec : số giây (số âm được coi là 0).
// Dùng để in thời gian còn lại ước tính trong dòng LOG tiến độ.
static void fmt_eta(char *buf, size_t size, double sec) {
    if (sec < 0) sec = 0;
    int s = (int)(sec + 0.5);                  // làm tròn tới giây gần nhất
    if (s >= 3600) snprintf(buf, size, "%dh%02dm", s / 3600, (s % 3600) / 60);   // từ 1 giờ: giờ + phút
    else if (s >= 60) snprintf(buf, size, "%dm%02ds", s / 60, s % 60);           // từ 1 phút: phút + giây
    else snprintf(buf, size, "%ds", s);
}

// pick_source — chọn ngẫu nhiên một đỉnh nguồn, mọi đỉnh có khả năng như nhau.
//   g    : đồ thị;
//   comp : comp[v] = số hiệu thành phần liên thông của đỉnh v; NULL nếu đồ thị liên thông;
//   lcc  : số hiệu thành phần liên thông LỚN NHẤT (chỉ dùng khi comp != NULL);
//   rng  : trạng thái bộ sinh số ngẫu nhiên (được cập nhật sau mỗi lần rút).
// Trả về đỉnh được chọn.
// Ý tưởng: rút một đỉnh ngẫu nhiên; nếu đồ thị không liên thông mà đỉnh đó nằm ngoài thành phần
// lớn nhất thì rút lại, cho tới khi trúng.
// TẠI SAO chỉ chọn trong thành phần lớn nhất: nguồn nằm trong một mảnh nhỏ thì Dijkstra chỉ
// chạy trên vài đỉnh và phép đo vô nghĩa. Với dữ liệu thật, thành phần lớn nhất chiếm gần hết
// đồ thị nên thường chỉ cần rút một, hai lần.
static int32_t pick_source(const graph_t *g, const int32_t *comp, int32_t lcc, uint64_t *rng) {
    for (;;) {
        int32_t v = (int32_t)rng_below(rng, (uint64_t)g->n);   // số ngẫu nhiên trong [0, n)
        if (comp == NULL || comp[v] == lcc) return v;
    }
}

// print_help — in hướng dẫn sử dụng ngắn.
static void print_help(void) {
    printf(
        "benchmark - do hieu nang Binary Heap / Fibonacci Heap trong Dijkstra\n"
        "\n"
        "  benchmark --type geo|adv|band|file [--input F] --n N --m M --k K --runs R --seed S\n"
        "            --heaps bh,fh,fhp [--regen 1] --out results/raw/TAG.csv --tag TAG\n");
}

// --------------------------------------------------------------------------------------
// Chương trình chính
// --------------------------------------------------------------------------------------

int main(int argc, char **argv) {
    // Không có tham số, hoặc hỏi trợ giúp: in hướng dẫn rồi thoát.
    if (argc < 2 || strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0) {
        print_help();
        return 0;
    }

    // ---- Bước 1: đọc và kiểm tra tham số ----
    // arg_str/arg_int(argc, argv, tên, mặc định): tìm "tên giá trị" trong dòng lệnh; không có thì
    // trả về giá trị mặc định. Lý do chọn các giá trị mặc định:
    //   --tag "bench"        : chỉ để có tên khi người dùng chạy thử bằng tay;
    //   --heaps "bh,fh,fhp"  : mặc định đo cả ba heap;
    //   --m -1               : nghĩa là "không cho"; với geo sẽ lấy M = 2N ở dưới;
    //   --k 10               : độ rộng dải nhỏ nhất dùng trong thực nghiệm;
    //   --runs 1, --seed 2026, --regen 0 : chạy một lần, hạt giống cố định, không sinh lại.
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
    heap_id_t heaps[3];                        // các heap cần đo, theo thứ tự trong --heaps
    int nh = parse_heaps(heaps_str, heaps);    // nh = số heap cần đo
    if (!type || !out_path || nh <= 0 || runs < 1) {
        emit("ERROR", "can --type, --out, --runs >= 1 va --heaps hop le (vi du bh,fh,fhp)");
        return 1;
    }
    // Bốn biến cờ cho loại đồ thị, để các bước sau viết điều kiện cho gọn.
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
    // Đồ thị sinh ra cần ít nhất 2 đỉnh, và số đỉnh phải vừa kiểu int32_t của phần lõi.
    if (!is_file && (n_arg < 2 || n_arg > INT32_MAX)) {
        emit("ERROR", "can --n >= 2");
        return 1;
    }
    if (is_geo && m_arg < 0) m_arg = 2 * n_arg;   // geo không cho M: mặc định bậc trung bình 4 (M = 2N)
    emit("LOG", "Bat dau: tag=%s type=%s runs=%lld heaps=%s seed=%lld regen=%d", tag, type, runs, heaps_str, seed, regen);

    // ---- Bước 2: mở file CSV ----
    // Mở để GHI TIẾP vào cuối ("ab"), không xóa nội dung cũ.
    // TẠI SAO ghi tiếp: run_experiments.py có thể dừng giữa chừng rồi chạy tiếp; các dòng đã ghi
    // vẫn giữ nguyên. Dòng tiêu đề chỉ ghi khi file còn rỗng, nên trước hết xem kích thước file.
    long long existing = 0;                    // kích thước hiện có của file (byte); 0 nếu chưa có file
    FILE *probe = fopen(out_path, "rb");
    if (probe) {
        fseek(probe, 0, SEEK_END);             // nhảy tới cuối file ...
        existing = ftell(probe);               // ... vị trí hiện tại chính là kích thước file
        fclose(probe);
    }
    FILE *csv = fopen(out_path, "ab");         // "b" (nhị phân): Windows không tự đổi \n thành \r\n
    if (!csv) {
        emit("ERROR", "Khong mo duoc file ket qua %s (thu muc co ton tai khong?)", out_path);
        return 1;
    }
    // Ý nghĩa các cột (mỗi dòng = một lần chạy của một heap):
    //   tag, graph_type      : tên cấu hình, loại đồ thị;
    //   run, seed            : số thứ tự lần chạy (từ 0), hạt giống đã dùng để sinh đồ thị;
    //   n, m, avg_deg        : số đỉnh, số cạnh vô hướng, bậc trung bình 2m/n;
    //   source, reached      : đỉnh nguồn, số đỉnh tới được;
    //   heap, time_ms        : tên heap, thời gian chạy (mili-giây);
    //   n_insert ... n_root_scan : bộ đếm thao tác (xem op_stats_t trong core/common.h);
    //   heap_bytes_peak      : bộ nhớ lớn nhất của heap (byte);   graph_bytes : bộ nhớ đồ thị CSR (byte);
    //   proc_peak_mb         : bộ nhớ vật lý lớn nhất của cả tiến trình tới lúc đó (MB);
    //   dist_checksum        : dấu vân tay của kết quả (xem sssp_checksum).
    if (existing == 0)
        fprintf(csv, "tag,graph_type,run,seed,n,m,avg_deg,source,reached,heap,time_ms,"
                     "n_insert,n_extract,n_decrease,n_relax_scan,n_compare,n_move,n_link,n_cut,n_cascade,n_root_scan,"
                     "heap_bytes_peak,graph_bytes,proc_peak_mb,dist_checksum\n");

    // ---- Bước 3: chuẩn bị đồ thị ----
    // file, adv, band: chuẩn bị MỘT lần tại đây, mọi lần chạy dùng chung.
    // geo: để Bước 4 sinh (ở lần chạy đầu, và ở mọi lần chạy nếu --regen 1).
    graph_t *g = NULL;
    int32_t *comp = NULL;                      // thành phần liên thông của từng đỉnh; chỉ cần cho đồ thị từ file
    int32_t lcc = -1;                          // số hiệu thành phần liên thông lớn nhất (lcc = largest connected component)
    double t_prepare = 0;                      // thời gian đọc/sinh đồ thị (ms), chỉ để báo cho người dùng
    if (is_file) {
        double t0 = now_ms();
        emit("LOG", "Dang doc do thi %s ...", input);
        // Đọc đồ thị. want_coords = 0: không đọc tọa độ vì đo hiệu năng không cần (đỡ tốn bộ nhớ).
        g = graph_load(input, 0);
        if (!g) return 1;                      // graph_load đã in dòng ERROR
        t_prepare = now_ms() - t0;
        emit("LOG", "Da doc xong: n=%d m=%lld (%.1f s)", g->n, (long long)g->m, t_prepare / 1000);
        // Dữ liệu thật có thể KHÔNG liên thông: tìm các thành phần để pick_source chỉ chọn nguồn
        // trong thành phần lớn nhất.
        comp = core_alloc((size_t)g->n * sizeof(int32_t), "bench: comp");
        int32_t lcc_size;                      // số đỉnh của thành phần lớn nhất
        int32_t ncomp = graph_components(g, comp, &lcc, &lcc_size);
        emit("LOG", "So thanh phan lien thong: %d, thanh phan lon nhat co %d dinh", ncomp, lcc_size);
        // Đồ thị liên thông thì mọi đỉnh đều chọn được: bỏ mảng comp, pick_source hiểu NULL là
        // "không cần kiểm tra".
        if (ncomp == 1) { free(comp); comp = NULL; }
        // In dòng GRAPH cho giao diện. dup_removed = 0: ở đây không khử cạnh trùng (dữ liệu
        // trong resources/ đã được làm sạch trước bởi tools/prepare_real_data.py).
        graph_print_stats_json(g, t_prepare, 0);
    } else if (is_adv || is_band) {
        double t0 = now_ms();
        emit("LOG", "Dang sinh do thi %s ...", type);
        // Đồ thị đối kháng không có yếu tố ngẫu nhiên nên chỉ cần sinh một lần.
        // band dùng độ rộng dải k; adv là trường hợp đầy đủ (mọi cặp đỉnh đều nối nhau).
        g = is_adv ? gen_adv((int32_t)n_arg) : gen_band((int32_t)n_arg, (int32_t)k_arg);
        if (!g) return 1;
        t_prepare = now_ms() - t0;
        emit("LOG", "Da sinh xong: n=%d m=%lld (%.1f s)", g->n, (long long)g->m, t_prepare / 1000);
        graph_print_stats_json(g, t_prepare, 0);
    }
    // Số đỉnh: đã có đồ thị thì lấy từ đồ thị; geo (chưa sinh) thì lấy từ tham số --n.
    int32_t n = is_file || is_adv || is_band ? g->n : (int32_t)n_arg;
    sssp_result_t r;
    // Cấp MỘT bộ chứa kết quả cho n đỉnh, dùng lại cho mọi lần chạy và mọi heap.
    // TẠI SAO không giữ riêng kết quả của từng heap: đủ để so checksum ngay sau mỗi heap, và
    // tiết kiệm bộ nhớ khi đồ thị có hàng chục triệu đỉnh.
    sssp_alloc(&r, n);

    // ---- Bước 4: các lần chạy ----
    double t_start = now_ms();                 // để tính thời gian đã trôi qua và ước tính thời gian còn lại
    double gen_s = 0;                          // thời gian sinh đồ thị geo của lần chạy này (giây)
    for (long long run = 0; run < runs; run++) {
        // 4a. Đồ thị geo: sinh ở lần chạy đầu (g còn NULL), và ở mọi lần chạy nếu --regen 1.
        uint64_t seed_run = (uint64_t)seed;    // hạt giống ghi vào CSV (cột seed)
        if (is_geo && (regen || g == NULL)) {
            // Giải phóng đồ thị cũ TRƯỚC khi sinh đồ thị mới: hai đồ thị 10^8 cạnh cùng lúc
            // sẽ vượt quá bộ nhớ của máy.
            if (g) { graph_free(g); g = NULL; }
            // Mỗi lần chạy một hạt giống khác (seed + run) -> một đồ thị ngẫu nhiên khác; kết
            // quả trung bình vì thế không phụ thuộc vào một đồ thị "may mắn" duy nhất.
            seed_run = (uint64_t)seed + (uint64_t)run;
            double t0 = now_ms();
            // Sinh N = n đỉnh, khoảng M = m_arg cạnh. long_frac = 0.01: thêm 0,01 x N cạnh "xa"
            // nối hai điểm bất kỳ (giống đường cao tốc), ngoài các cạnh nối điểm gần nhau.
            // verbose = 0: không in tiến độ từng bước sinh (đã có dòng tiến độ của từng lần chạy).
            g = gen_geo(n, m_arg, seed_run, 0.01, 0);
            if (!g) return 1;                  // tham số không hợp lệ: gen_geo đã in ERROR
            gen_s = (now_ms() - t0) / 1000;
            // Cập nhật dòng GRAPH cho giao diện, nhưng chỉ ở lần chạy 0, 10, 20, ...
            // TẠI SAO không in mỗi lần: tính đặc tính đồ thị tốn O(m), với 10^8 cạnh là đáng kể.
            if (run % 10 == 0) graph_print_stats_json(g, gen_s * 1000, 0);
        }

        // 4b. Chọn đỉnh nguồn.
        // adv, band: luôn là đỉnh 0 (đỉnh "1" trong công thức của đề bài); tính chất đối kháng
        // (mọi lần nới lỏng đều là decrease-key) chỉ đúng khi xuất phát từ đỉnh này.
        // Các loại khác: chọn ngẫu nhiên. Trạng thái ngẫu nhiên được tính từ (seed, run) để chạy
        // lại cùng tham số thì được đúng cùng đỉnh nguồn. Các hằng số chỉ để trộn seed và run
        // thành những trạng thái khác nhau (1000003 và 7919 là số nguyên tố); giá trị cụ thể
        // không quan trọng, chỉ cần CỐ ĐỊNH để tái lập được kết quả.
        uint64_t src_rng = (uint64_t)seed * 1000003ULL + (uint64_t)run * 7919ULL + 12345ULL;
        int32_t src = (is_adv || is_band) ? 0 : pick_source(g, comp, lcc, &src_rng);

        // 4c. Chạy lần lượt từng heap trên CÙNG đồ thị, CÙNG nguồn.
        // Thứ tự xoay vòng theo run: lần 0 chạy bh, fh, fhp; lần 1 chạy fh, fhp, bh; lần 2 chạy
        // fhp, bh, fh; ...
        // TẠI SAO xoay vòng: heap chạy sau được hưởng bộ nhớ đệm đã "ấm" (đồ thị vừa được đọc);
        // xoay vòng để heap nào cũng có lúc chạy trước, lúc chạy sau, tránh thiên vị.
        uint64_t checksum0 = 0;                // checksum của heap chạy đầu tiên trong lần chạy này (làm mốc)
        int32_t reached0 = 0;                  // số đỉnh tới được của heap đó
        double times[3] = {0, 0, 0};           // times[heap] = thời gian (ms), để in dòng tiến độ
        for (int i = 0; i < nh; i++) {
            heap_id_t hid = heaps[(i + (int)(run % nh)) % nh];   // heap thứ i theo thứ tự đã xoay
            op_stats_t st;
            double ms = run_heap(hid, g, src, &r, &st);          // chạy và bấm giờ
            uint64_t cs = sssp_checksum(&r, n);                  // dấu vân tay của kết quả vừa có
            times[hid] = ms;

            // Kiểm tra chéo: heap đầu tiên làm mốc; mọi heap sau phải cho đúng cùng kết quả.
            // Khác nhau nghĩa là có heap cài đặt sai: dừng ngay, không ghi tiếp số liệu sai.
            if (i == 0) { checksum0 = cs; reached0 = r.reached; }
            else if (cs != checksum0 || r.reached != reached0) {
                emit("ERROR", "lan chay %lld: ket qua cua cac heap KHAC NHAU (heap %s, checksum %llu vs %llu)",
                     run, HEAP_NAME[hid], (unsigned long long)cs, (unsigned long long)checksum0);
                fclose(csv);
                return 3;
            }

            // Ghi MỘT dòng CSV, đúng thứ tự cột của dòng tiêu đề ở Bước 2.
            // (unsigned long long) và %llu: ép mọi bộ đếm 64 bit về cùng một kiểu để printf in
            // đúng trên mọi trình biên dịch.
            double avg_deg = 2.0 * (double)g->m / (double)g->n;   // mỗi cạnh góp 1 vào bậc của CẢ HAI đầu mút
            fprintf(csv, "%s,%s,%lld,%llu,%d,%lld,%.4f,%d,%d,%s,%.4f,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%zu,%zu,%.1f,%llu\n",
                    tag, type, run, (unsigned long long)seed_run, g->n, (long long)g->m, avg_deg, src, r.reached,
                    HEAP_NAME[hid], ms,
                    (unsigned long long)st.n_insert, (unsigned long long)st.n_extract, (unsigned long long)st.n_decrease,
                    (unsigned long long)st.n_relax_scan, (unsigned long long)st.n_compare, (unsigned long long)st.n_move,
                    (unsigned long long)st.n_link, (unsigned long long)st.n_cut, (unsigned long long)st.n_cascade,
                    (unsigned long long)st.n_root_scan, st.heap_bytes_peak, graph_bytes(g), peak_rss_mb(),
                    (unsigned long long)cs);
            // Đẩy ngay xuống đĩa: nếu chương trình bị dừng giữa chừng thì các dòng đã ghi vẫn còn.
            fflush(csv);
            // Gửi cùng kết quả cho giao diện dưới dạng JSON (dòng "RUN {...}") để cập nhật bảng
            // và biểu đồ ngay trong lúc chạy.
            emit("RUN", "{\"run\":%lld,\"heap\":\"%s\",\"time_ms\":%.3f,\"n_insert\":%llu,\"n_extract\":%llu,"
                        "\"n_decrease\":%llu,\"n_relax_scan\":%llu,\"n_compare\":%llu,\"n_move\":%llu,\"n_link\":%llu,"
                        "\"n_cut\":%llu,\"n_cascade\":%llu,\"heap_bytes_peak\":%zu,\"reached\":%d}",
                 run, HEAP_NAME[hid], ms, (unsigned long long)st.n_insert, (unsigned long long)st.n_extract,
                 (unsigned long long)st.n_decrease, (unsigned long long)st.n_relax_scan, (unsigned long long)st.n_compare,
                 (unsigned long long)st.n_move, (unsigned long long)st.n_link, (unsigned long long)st.n_cut,
                 (unsigned long long)st.n_cascade, st.heap_bytes_peak, r.reached);
        }

        // 4d. Báo tiến độ.
        // Thời gian còn lại ước tính = (thời gian trung bình một lần chạy đã qua) x (số lần còn lại).
        double elapsed = (now_ms() - t_start) / 1000;
        double eta = elapsed / (double)(run + 1) * (double)(runs - run - 1);
        char eta_s[32], line[256];
        fmt_eta(eta_s, sizeof(eta_s), eta);
        // Ghép dòng LOG từng mẩu, ví dụ "[run 3/100] sinh 1.2s | BH 15.3ms | FH 40.1ms | con ~2m10s".
        // len = số ký tự đã viết; mỗi lần snprintf viết tiếp vào line + len, phần chỗ còn lại là
        // sizeof(line) - len.
        int len = snprintf(line, sizeof(line), "[run %lld/%lld] ", run + 1, runs);
        if (is_geo && regen) len += snprintf(line + len, sizeof(line) - (size_t)len, "sinh %.1fs | ", gen_s);
        for (int i = 0; i < nh; i++)
            len += snprintf(line + len, sizeof(line) - (size_t)len, "%s %.1fms | ", HEAP_LABEL[heaps[i]], times[heaps[i]]);
        snprintf(line + len, sizeof(line) - (size_t)len, "con ~%s", eta_s);
        emit("PROGRESS", "%lld %lld", run + 1, runs);   // cho thanh tiến độ của giao diện: "đã chạy  tổng số"
        emit("LOG", "%s", line);
    }

    // ---- Bước 5: dọn dẹp và báo xong ----
    fclose(csv);
    sssp_free(&r);
    free(comp);                                // free(NULL) hợp lệ, không cần kiểm tra
    graph_free(g);                             // graph_free(NULL) cũng hợp lệ
    emit("DONE", "bench %s xong %lld lan chay trong %.1f s -> %s", tag, runs, (now_ms() - t_start) / 1000, out_path);
    return 0;
}
