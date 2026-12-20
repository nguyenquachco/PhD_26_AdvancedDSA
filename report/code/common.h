// ======================================================================================
// core/common.h — Kiểu dữ liệu và tiện ích DÙNG CHUNG cho toàn bộ phần lõi (core).
//
// Phần lõi gồm:
//   core/graph.h                     đồ thị (dạng CSR)
//   core/data_structures/            ba hàng đợi ưu tiên: Binary Heap, Fibonacci Heap,
//                                    Fibonacci Heap dùng chỉ số 32 bit
//   core/algorithms/dijkstra.h       thuật toán Dijkstra
//   core/benchmark/benchmark.c       chương trình đo hiệu năng ba heap trong Dijkstra
//   core/tests/core_tests.c          chương trình kiểm thử tự động
//
// File này chứa:
//   1. dist_t, DIST_INF : kiểu số dùng cho khoảng cách / khóa / trọng số, và giá trị "vô cùng";
//   2. op_stats_t       : bộ đếm số lần thực hiện từng loại thao tác (phần benchmark đọc bộ đếm này);
//   3. fib_node_view_t  : "ảnh chụp" thông tin một nút Fibonacci Heap, để phần khác đọc trạng thái;
//   4. g_heap_event     : "chuông báo" sự kiện bên trong heap, để phần hiển thị (gui) minh họa;
//   5. core_alloc, core_calloc, core_fail : cấp phát bộ nhớ có kiểm tra lỗi, báo lỗi rồi dừng.
//
// NGUYÊN TẮC CỦA PHẦN LÕI: cấu trúc dữ liệu (data_structures/) và thuật toán (algorithms/) chỉ
// xử lý dữ liệu trong bộ nhớ: KHÔNG đọc file, KHÔNG đo thời gian, KHÔNG in kết quả. Đo thời gian
// và ghi kết quả là việc của chương trình core/benchmark/benchmark.c; đọc/sinh đồ thị do tools/
// đảm nhận; hiển thị do gui/ đảm nhận.
// ======================================================================================
#ifndef CORE_COMMON_H
#define CORE_COMMON_H

#include <stdint.h>   // int32_t, int64_t, uint64_t, INT64_MAX: số nguyên có độ rộng cố định
#include <stddef.h>   // size_t: kiểu dùng cho kích thước bộ nhớ

// --------------------------------------------------------------------------------------
// 1. Kiểu khoảng cách
// --------------------------------------------------------------------------------------
// Mọi khóa của heap, khoảng cách của Dijkstra và trọng số cạnh đều dùng một kiểu dist_t.
// TẠI SAO dùng số nguyên 64 bit: trọng số của đồ thị "đối kháng" (do đề bài cho) lên tới
// khoảng 2n^3; với n = 14 000 là 5,5 * 10^12, vượt xa giới hạn của int 32 bit (khoảng 2,1 * 10^9).
// TẠI SAO không dùng số thực (double): so sánh số nguyên là chính xác tuyệt đối, nên ba heap
// chắc chắn cho cùng một đáp số và ta so sánh được kết quả của chúng với nhau.
typedef int64_t dist_t;

// "Vô cùng": khoảng cách của đỉnh chưa tìm được đường đi tới. Lấy số lớn nhất của int64.
#define DIST_INF INT64_MAX

// --------------------------------------------------------------------------------------
// 2. Bộ đếm thao tác
// --------------------------------------------------------------------------------------
// Mỗi lần Dijkstra chạy, nó và heap đang dùng cùng ghi vào MỘT biến op_stats_t (heap giữ con
// trỏ tới biến này). Sau khi chạy xong, phần benchmark đọc các con số để so sánh ba heap.
// TẠI SAO luôn bật bộ đếm: mỗi lần đếm chỉ là tăng một biến (rất rẻ) và áp dụng như nhau cho
// cả ba heap, nên không làm lệch phép so sánh thời gian.
typedef struct {
    uint64_t n_insert;        // số lần gọi insert
    uint64_t n_extract;       // số lần gọi extract-min
    uint64_t n_decrease;      // số lần gọi decrease-key
    uint64_t n_relax_scan;    // Dijkstra: số cung (cạnh có hướng) đã xét
    uint64_t n_compare;       // số lần so sánh hai khóa bên trong heap
    uint64_t n_move;          // Binary Heap: số lần đổi chỗ hai phần tử
    uint64_t n_link;          // Fibonacci Heap: số lần ghép hai cây cùng bậc
    uint64_t n_cut;           // Fibonacci Heap: số lần cắt do chính decrease-key gây ra
    uint64_t n_cascade;       // Fibonacci Heap: số lần cắt DÂY CHUYỀN (cascading cut)
    uint64_t n_root_scan;     // Fibonacci Heap: số gốc phải duyệt khi gom cây (consolidate)
    size_t   heap_bytes_peak; // bộ nhớ lớn nhất heap đã dùng trong lần chạy (byte)
} op_stats_t;

// stats_reset — đặt mọi bộ đếm của *s về 0.
//   s : bộ đếm cần xóa (không được NULL).
// Dijkstra gọi hàm này ở đầu mỗi lần chạy để số đếm chỉ tính riêng lần chạy đó.
void stats_reset(op_stats_t *s);

// --------------------------------------------------------------------------------------
// 3. Ảnh chụp một nút Fibonacci Heap (để phần khác ĐỌC trạng thái heap)
// --------------------------------------------------------------------------------------
// Hai bản Fibonacci Heap lưu nút khác nhau (bản con trỏ dùng con trỏ C, bản chỉ số dùng số
// nguyên), nhưng khi cho phần khác đọc thì cả hai đều trả về cùng một dạng fib_node_view_t,
// trong đó mọi liên kết được ghi bằng SỐ HIỆU ĐỈNH (-1 nghĩa là không có).
// Nhờ vậy phần vẽ (gui) và phần kiểm thử chỉ cần viết một lần cho cả hai bản.
typedef struct {
    dist_t  key;      // khóa của nút
    int32_t parent;   // đỉnh cha; -1 nếu nút là gốc
    int32_t child;    // MỘT đỉnh con bất kỳ; -1 nếu không có con
    int32_t left;     // đỉnh anh em bên trái trong danh sách vòng
    int32_t right;    // đỉnh anh em bên phải trong danh sách vòng
    int     degree;   // số con
    int     mark;     // 1 nếu nút đã mất một con (xem cascading-cut), ngược lại 0
} fib_node_view_t;

// --------------------------------------------------------------------------------------
// 4. "Chuông báo" sự kiện bên trong heap (chỉ dùng khi minh họa từng bước)
// --------------------------------------------------------------------------------------
// g_heap_event là một biến kiểu CON TRỎ HÀM: nó lưu địa chỉ của một hàm có dạng
//         void ten_ham(const char *event, int32_t a, int32_t b);
// Mặc định g_heap_event = NULL (không gắn hàm nào): heap không báo gì, chỉ tốn một phép
// kiểm tra "có khác NULL không". Khi minh họa từng bước, chương trình hiển thị gán vào đây
// một hàm của nó; mỗi khi heap làm một việc bên trong, heap gọi hàm đó để báo:
//   Binary Heap:
//     event = "place"   : insert vừa đặt đỉnh a vào ô cuối mảng, ô số b (trước khi sift-up)
//     event = "key"     : decrease-key vừa gán khóa mới cho đỉnh a ở ô b (trước khi sift-up)
//     event = "root"    : extract-min vừa đưa đỉnh a (phần tử cuối mảng) lên gốc thay cho đỉnh
//                         b vừa lấy ra (trước khi sift-down)
//     event = "swap"    : đổi chỗ hai đỉnh a và b (trong sift-up / sift-down)
//   Fibonacci Heap (cả hai bản):
//     event = "promote" : extract-min vừa đưa con a của nút min b lên danh sách gốc
//     event = "remove"  : extract-min vừa gỡ nút min a khỏi danh sách gốc (trước khi gom cây;
//                         b không dùng, bằng -1)
//     event = "link"    : ghép cây gốc b làm con của gốc a (khi gom cây)
//     event = "key"     : decrease-key vừa gán khóa mới cho đỉnh a (b = -1)
//     event = "cut"     : cắt đỉnh a khỏi cha b (do decrease-key)
//     event = "cascade" : cắt dây chuyền đỉnh a khỏi cha b
//     event = "mark"    : đánh dấu đỉnh a (b không dùng, bằng -1)
// Mỗi sự kiện được báo NGAY SAU khi việc tương ứng làm xong, nên lúc đó chương trình minh họa
// đọc trạng thái heap (qua giao diện đọc) sẽ thấy đúng kết quả của việc vừa làm.
// TẠI SAO dùng cách này: lõi không phải biết gì về cách hiển thị (in JSON, vẽ hình...), còn
// phần hiển thị vẫn thấy được đúng những gì heap thật sự làm.
typedef void (*heap_event_fn_t)(const char *event, int32_t a, int32_t b);
extern heap_event_fn_t g_heap_event;

// --------------------------------------------------------------------------------------
// 5. Cấp phát bộ nhớ có kiểm tra và báo lỗi
// --------------------------------------------------------------------------------------

// core_alloc — cấp phát `bytes` byte (giống malloc). Nếu hết bộ nhớ thì in lỗi rồi dừng
// chương trình với mã thoát 2, nên nơi gọi KHÔNG cần kiểm tra kết quả NULL.
//   bytes : số byte cần cấp; nếu bằng 0 thì vẫn cấp 1 byte (để không bao giờ nhận NULL);
//   what  : mô tả ngắn vùng nhớ (ví dụ "binary heap: mang a[]"), chỉ dùng trong thông báo lỗi.
void *core_alloc(size_t bytes, const char *what);

// core_calloc — giống core_alloc nhưng vùng nhớ được xóa về 0 (giống calloc).
//   count, size : cấp count phần tử, mỗi phần tử size byte.
void *core_calloc(size_t count, size_t size, const char *what);

// core_fail — in "ERROR <thông báo>" ra luồng lỗi (stderr) rồi dừng chương trình, mã thoát 3.
// Dùng khi phát hiện lỗi LẬP TRÌNH (ví dụ lấy phần tử khỏi heap rỗng): tiếp tục chạy chỉ cho
// ra kết quả sai, nên dừng ngay là an toàn nhất.
//   fmt, ... : thông báo theo cú pháp của printf.
void core_fail(const char *fmt, ...);

#endif // CORE_COMMON_H
