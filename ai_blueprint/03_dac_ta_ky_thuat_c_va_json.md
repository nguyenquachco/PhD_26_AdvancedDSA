# 03. Đặc tả Kỹ thuật Khóa cứng (C Structs, Thuật toán Sinh Đồ thị, CLI & JSON Schema)

> **TÀI LIỆU BẮT BUỘC CHO MÔ HÌNH AI LẬP TRÌNH (NEON, v.v.):**
> Không tự ý đổi tên trường trong `struct`, định dạng tham số dòng lệnh CLI hoặc khóa JSON dưới đây. Việc giữ đúng hợp đồng dữ liệu (Data Contract) này đảm bảo phần C (`src/`) và phần Python (`ui/`) khớp nhau 100% ngay từ lần chạy đầu tiên.

---

## 1. Kiểu Dữ liệu, Hằng số và Bộ Đếm Hiệu năng (`include/common.h` & `include/metrics.h`)

### 1.1. Quy ước chung (`common.h`)
- Dùng kiểu `double` cho trọng số cạnh và khóa khoảng cách (`INF = 1e18`), so sánh nới lỏng cạnh dùng sai số nhỏ `EPS = 1e-9`:
  ```c
  if (dist[u] < INF && dist[u] + w + 1e-9 < dist[v]) { ... }
  ```
  *(Lý do dùng `1e-9`: tránh lỗi dấu chấm động khiến `Decrease-Key` bị gọi lặp vô nghĩa khi hai đường đi bằng nhau).*
- Đo thời gian độ phân giải cao đa nền tảng:
  ```c
  double now_ms(void); // Dùng QueryPerformanceCounter trên _WIN32, clock_gettime(CLOCK_MONOTONIC) trên Linux
  ```

### 1.2. Cấu trúc Đo lường (`metrics.h`)
```c
typedef struct {
    uint64_t inserts;          // Số lần gọi Insert
    uint64_t extract_mins;     // Số lần gọi Extract-Min
    uint64_t decrease_keys;    // Số lần thực sự gọi Decrease-Key (khi d[u] + w < d[v])
    uint64_t edge_checks;      // Tổng số cạnh đã duyệt qua trong vòng lặp kề

    // Đếm số bước cơ bản bên trong cấu trúc dữ liệu (để ước lượng hằng số ẩn C!)
    uint64_t key_comparisons;  // Số phép so sánh khóa giữa các nút trong Heap
    uint64_t swaps_or_links;   // Binary: số lần swap 2 phần tử; Fib: số lần nối danh sách / FIB-HEAP-LINK
    uint64_t consolidates;     // Fib: số lần chạy vòng lặp quét mảng bậc A[] trong CONSOLIDATE
    uint64_t cuts;             // Fib: tổng số lần gọi CUT (gồm cả cắt trực tiếp và cắt dây chuyền)
    uint64_t cascading_cuts;   // Fib: riêng số lần cắt dây chuyền (do mark[y] == TRUE)

    size_t bytes_per_node;     // sizeof(Node) thực tế (kèm pos[] nếu là Binary Heap)
    size_t peak_memory_bytes;  // Tổng bộ nhớ đỉnh cấp phát cho cấu trúc Heap (tính bằng byte)
    double elapsed_ms;         // Thời gian thực thi thuật toán Dijkstra (mili-giây)
} HeapMetrics;
```
**Tổng số thao tác cơ bản (`total_primitive_ops`):**
$$\text{TotalOps} = \text{key\_comparisons} + \text{swaps\_or\_links} + \text{consolidates} + \text{cuts}$$
Từ đó in ra hệ số hằng thực nghiệm:
- $C_{\text{bin}} = \dfrac{\text{TotalOps}}{(V + E)\log_2(\max(2, V))}$
- $C_{\text{fib}} = \dfrac{\text{TotalOps}}{E + V\log_2(\max(2, V))}$

---

## 2. Đặc tả Cấu trúc Dữ liệu trong C

### 2.1. Đồ thị Danh sách kề nén CSR / Adjacency Array (`include/graph.h`)
Để tiết kiệm bộ nhớ khi đồ thị dày ($V = 3000 \Rightarrow E \approx 9 \times 10^6$ cạnh) và không tốn hàng triệu lệnh `malloc` cho danh sách liên kết đơn của đồ thị:
```c
typedef struct {
    int to;
    double weight;
} Edge;

typedef struct {
    int num_vertices;     // V (đánh số 0 .. V-1 trong C)
    int num_edges;        // E (với đồ thị vô hướng lưu 2 cung đối xứng, nhưng thống kê hiển thị đúng số cạnh)
    int is_directed;      // 1 = có hướng, 0 = vô hướng
    int *head;            // Mảng kích thước V, khởi tạo -1
    int *next;            // Mảng kích thước capacity_edges
    Edge *edges;          // Mảng kích thước capacity_edges
    int edge_count;       // Số cung thực tế đang lưu
    int edge_capacity;
} Graph;
```
*(Cách dùng mảng `head[]` + `next[]` + `edges[]` hay còn gọi là Forward Star cực kỳ ngắn gọn chỉ ~35 dòng C, dễ giải thích như danh sách liên kết tĩnh, và nạp được 10 triệu cạnh chỉ với 3 lệnh `malloc`!).*

### 2.2. Binary Min-Heap chuẩn có `pos[]` (`include/binary_heap.h`)
```c
typedef struct {
    int vertex;
    double key;
} BinHeapNode; // 16 bytes (do alignment 8-byte của double)

typedef struct {
    BinHeapNode *data;    // Mảng 0..capacity-1
    int *pos;             // pos[v] = vị trí hiện tại của đỉnh v trong data[], hoặc -1 nếu không nằm trong heap
    int size;
    int capacity;
} BinaryHeap;
```
- **Quy tắc bắt buộc:** Mọi thao tác hoán đổi `swap(i, j)` trong `sift_up` và `sift_down` **phải cập nhật đồng thời**:
  ```c
  h->pos[h->data[i].vertex] = i;
  h->pos[h->data[j].vertex] = j;
  ```

### 2.3. Fibonacci Heap Bản Chuẩn dùng Con trỏ (`include/fib_heap.h`)
Sát 100% Slide `Lecture 9-FiboHeaps.ppt` và phân tích 48 byte ở `Problems.md`:
```c
typedef struct FibNode {
    double key;              // 8 bytes
    struct FibNode *parent;  // 8 bytes (p[x])
    struct FibNode *child;   // 8 bytes (child[x])
    struct FibNode *left;    // 8 bytes (left[x])
    struct FibNode *right;   // 8 bytes (right[x])
    int32_t vertex;          // 4 bytes
    uint8_t degree;          // 1 byte (degree[x] <= 64)
    uint8_t mark;            // 1 byte (mark[x]: 0 hoặc 1)
    // 2 bytes compiler padding -> Tổng sizeof(FibNode) == 48 bytes trên 64-bit!
} FibNode;

typedef struct {
    FibNode *min;            // min[H]
    FibNode **nodes_by_v;    // Mảng tra cứu nhanh con trỏ nút theo chỉ số đỉnh v (để gọi Decrease-Key)
    int n;                   // n[H]: tổng số nút đang ở trong heap
    int num_trees;           // t(H): số cây trong danh sách gốc
    int num_marked;          // m(H): số nút có mark == 1
    int capacity;
} FibHeap;
```
- Hàm thế năng tính trực tiếp $O(1)$ bất kỳ lúc nào: `potential = h->num_trees + 2 * h->num_marked`.

### 2.4. Fibonacci Heap Cải tiến dùng Mảng chỉ số liên tục (`include/fib_heap_pool.h`)
Hiện thực hóa chính xác dòng 22 `Problems.md` (**đúng 32 bytes/node**, không con trỏ, cấp phát 1 khối liên tục):
```c
typedef struct {
    double key;        // 8 bytes
    int32_t parent;    // 4 bytes (-1 = NIL)
    int32_t child;     // 4 bytes (-1 = NIL)
    int32_t left;      // 4 bytes
    int32_t right;     // 4 bytes
    int32_t vertex;    // 4 bytes (v = chỉ số nút luôn nên tra cứu trực tiếp pool[v] không cần mảng phụ!)
    uint8_t degree;    // 1 byte
    uint8_t mark;      // 1 byte
    uint8_t in_heap;   // 1 byte
    uint8_t _pad;      // 1 byte -> Tổng sizeof(FibNodePool) == ĐÚNG 32 BYTES!
} FibNodePool;

typedef struct {
    FibNodePool *pool; // Cấp phát 1 lần duy nhất: calloc(V, sizeof(FibNodePool))
    int32_t min_idx;   // -1 nếu rỗng
    int n;
    int num_trees;
    int num_marked;
    int capacity;
} FibHeapPool;
```
*(Chú ý: Thêm `STATIC_ASSERT` hoặc in ra `sizeof(FibNode)` = 48 và `sizeof(FibNodePool)` = 32 ngay trong Console Benchmark để chứng minh trực tiếp nhận định lý thuyết trong `Problems.md`!).*

---

## 3. Bốn Họ Đồ thị Sinh Tự động trong C (`src/graph.c`)

Để thấy rõ sự khác biệt hiệu năng giữa các mật độ cạnh và giải thích thấu đáo nguyên nhân:

1. **`sparse_road` (Đồ thị thưa dạng lưới/giao thông nông thôn – $E \approx 3V \dots 4V$):**
   - Nối thành vòng/cây khung đảm bảo liên thông từ nguồn `s = 0`, sau đó thêm các cạnh lân cận cục bộ $|u - v| \le 5$ hoặc lưới 2D $\sqrt{V} \times \sqrt{V}$ với trọng số nguyên ngẫu nhiên $[1, 100]$.
2. **`medium_random` (Đồ thị trung bình – $E \approx V \cdot \lfloor 2\log_2 V \rfloor$):**
   - Đảm bảo liên thông từ `0` + sinh thêm cạnh ngẫu nhiên có hướng không trùng lặp với trọng số $\text{Uniform}(1, 1000)$.
3. **`dense_random` (Đồ thị dày ngẫu nhiên – $E = \lfloor d \cdot V(V-1) \rfloor$ với $d \in [0.2, 0.8]$):**
   - Sinh các cung $(u, v)$ với trọng số ngẫu nhiên phân bố đều $\text{Uniform}(1, 100000)$.
   - *Ý nghĩa thực nghiệm:* Cho thấy dù $E$ rất lớn, số lần `Decrease-Key` thực tế trên trọng số ngẫu nhiên đều chỉ cỡ $O(V \ln V)$, khiến Binary Heap vẫn nhanh hơn nhờ cache locality!
4. **`dense_adversarial` (Đồ thị dày bất lợi ép tối đa `Decrease-Key` – $E \approx \frac{V(V-1)}{2}$):**
   - Thiết kế chuyên biệt theo yêu cầu `Problems.md` dòng 12 (*"Thiết kế đồ thị đầu vào để tăng cường số lượng của một số thao tác"*):
   - Sắp thứ tự các đỉnh $0, 1, 2, \dots, V-1$ sao cho đường đi ngắn nhất lần lượt chốt đỉnh $0, 1, 2, \dots, V-1$ theo đúng thứ tự:
     - Cạnh trục chính $(i, i+1)$ có trọng số nhỏ cố định $w(i, i+1) = 2$ (nên khoảng cách tối ưu cuối cùng $d^*[i] = 2i$).
     - Với mỗi cặp $(i, j)$ mà $j > i + 1$: thêm cạnh có hướng $(i, j)$ với trọng số giảm dần khi $i$ tăng:
       $$w(i, j) = 2j + (V - i) \cdot 3$$
     - **Kiểm chứng toán học:** Khi xét đỉnh $i$ (lúc này $d[i] = 2i$), mọi đỉnh $j > i + 1$ nhận nhãn mới:
       $$d_{\text{new}}[j] = d[i] + w(i, j) = 2i + 2j + 3(V - i) = 2j + 3V - i$$
       Vì $2j + 3V - i$ **giảm nghiêm ngặt mỗi khi $i$ tăng từ $0, 1, 2, \dots, j-2$**, nên **100% các cạnh $(i, j)$ đều kích hoạt `Decrease-Key` thật sự** (tổng cộng $\approx \frac{(V-1)(V-2)}{2} = \Theta(V^2)$ lần `Decrease-Key`!).
   - *Ý nghĩa thực nghiệm:* Đây là kịch bản sát thủ chứng minh rõ nhất ưu thế tiệm cận $O(1)$ của `FIB-HEAP-DECREASE-KEY` so với $O(\log V)$ của `Binary Heap`!

---

## 4. Hợp đồng Giao diện Dòng lệnh (CLI Contract) của `dijkstra_engine.exe`

Chương trình `bin/dijkstra_engine.exe` hỗ trợ 3 lệnh đơn giản:

1. **Chạy Benchmark 1 cấu hình (in văn bản đẹp ra Console / `ScrolledText`):**
   ```text
   dijkstra_engine.exe bench <graph_type> <V> <density_or_deg> <num_sources> <seed> [csv_append_path]
   ```
   - `<graph_type>`: `sparse_road` | `medium_random` | `dense_random` | `dense_adversarial`
   - `<V>`: số đỉnh (ví dụ `500`, `1000`, `2000`, `4000`)
   - `<density_or_deg>`: mật độ $0.01 \dots 1.0$ (cho `dense_*`) hoặc bậc trung bình (cho `sparse_road` / `medium_random`)
   - `<num_sources>`: số đỉnh nguồn chạy lặp để lấy trung bình (ví dụ `1`, `3`, `5` – theo đúng `Problems.md` dòng 12: *"từ nhiều đỉnh đầu vào khác nhau"*)
   - `<seed>`: hạt giống ngẫu nhiên (ví dụ `42`) để tái lập 100% kết quả.
   - Kết quả in ra `stdout` gồm:
     1. Thông tin cấu trúc bộ nhớ (`sizeof` từng loại nút).
     2. Thống kê đồ thị đầu vào ($V$, $E$, mật độ, bậc min/max/TB, min/max/TB trọng số).
     3. Kiểm chứng tính đúng đắn (`[OK] Ket qua duong di ngan nhat khop 100% giua 3 cau truc Heap`).
     4. Bảng so sánh chi tiết 3 cột (`Binary Heap`, `FibHeap (Pointer)`, `FibHeap (Pool 32B)`): Thời gian TB (ms), Bộ nhớ đỉnh (KB), Số lệnh `Insert`, `Extract-Min`, `Decrease-Key`, Tổng thao tác cơ bản, Hệ số hằng thực nghiệm $C$.

2. **Chạy Bộ Kịch bản Thực nghiệm Tự động (phục vụ vẽ biểu đồ & xuất bảng LaTeX):**
   ```text
   dijkstra_engine.exe suite <output_csv_path>
   ```
   - Chạy loạt kích thước $V \in \{200, 500, 1000, 2000, 3000\}$ trên cả 4 họ đồ thị, xuất file CSV chuẩn để vẽ biểu đồ và đưa vào báo cáo LaTeX.

3. **Chạy Xuất Lịch sử Từng bước (Trace Mode cho Giao diện Mô phỏng cỡ nhỏ $V \le 15$):**
   ```text
   dijkstra_engine.exe trace <input_graph_txt> <source_v> <target_v_or_-1> <output_json>
   ```
   - Định dạng `<input_graph_txt>`:
     ```text
     <V> <E> <is_directed: 0|1>
     <u> <v> <weight>
     ...
     ```
     *(Đỉnh đánh số `0 .. V-1`; trên giao diện có thể hiển thị nhãn `1 .. V` để khớp với Slide Lecture 12).*

---

## 5. Đặc tả JSON Schema cho Chế độ Mô phỏng Từng bước (`trace.json`)

Mỗi bước trong mảng `steps` ghi lại đồng thời trạng thái Đồ thị và cấu trúc Heap sau từng thao tác để Python `ui/visualizer.py` chỉ việc đọc và vẽ (hỗ trợ chạy song song hoặc chuyển đổi tức thì giữa Binary Heap và Fibonacci Heap):

```json
{
  "num_vertices": 6,
  "is_directed": 0,
  "source": 0,
  "target": 5,
  "binary_trace": [
    {
      "step_index": 0,
      "op_type": "EXTRACT_MIN",
      "op_detail": "Rút đỉnh nhỏ nhất u = 1 (d = 0) khỏi Binary Heap, đưa nút cuối lên gốc và Sift-Down",
      "current_u": 0,
      "active_edge": [-1, -1],
      "dist": [0, 1e18, 1e18, 1e18, 1e18, 1e18],
      "parent": [-1, -1, -1, -1, -1, -1],
      "settled": [1, 0, 0, 0, 0, 0],
      "bin_heap": {
        "nodes": [{"v": 1, "key": 1e18}, {"v": 2, "key": 1e18}],
        "pos": [-1, 0, 1, 2, 3, 4],
        "highlight_indices": [0]
      }
    }
  ],
  "fib_trace": [
    {
      "step_index": 0,
      "op_type": "CONSOLIDATE",
      "op_detail": "Hợp nhất (Consolidate) các cây cùng bậc trong danh sách gốc sau khi rút u = 1",
      "current_u": 0,
      "active_edge": [-1, -1],
      "dist": [0, 1e18, 1e18, 1e18, 1e18, 1e18],
      "parent": [-1, -1, -1, -1, -1, -1],
      "settled": [1, 0, 0, 0, 0, 0],
      "fib_heap": {
        "n": 5,
        "min_v": 1,
        "t_trees": 2,
        "m_marked": 0,
        "potential_phi": 2,
        "highlight_v": [1, 3],
        "roots": [
          {
            "v": 1, "key": 1e18, "degree": 2, "mark": 0,
            "children": [
              {"v": 2, "key": 1e18, "degree": 0, "mark": 0, "children": []},
              {"v": 3, "key": 1e18, "degree": 1, "mark": 0, "children": [
                {"v": 4, "key": 1e18, "degree": 0, "mark": 0, "children": []}
              ]}
            ]
          },
          {
            "v": 5, "key": 1e18, "degree": 0, "mark": 0, "children": []
          }
        ]
      }
    }
  ]
}
```
> **Lưu ý cực kỳ quan trọng trong JSON C:** Trong chuẩn JSON không có từ khóa `Infinity`! Khi `key >= 1e17`, hàm ghi JSON trong C ghi giá trị số `1e18` (hoặc `"INF"` thống nhất), và hàm vẽ Python kiểm tra `if val >= 1e17: hiển thị "∞"`.

---

## 6. Bốn Đồ thị Mẫu (Presets) Bắt buộc Có Sẵn trong `ui/presets.py`

1. **Preset 1 – `Ví dụ Slide Bài giảng 12 (6 đỉnh, 9 cạnh vô hướng)`:**
   - Đỉnh hiển thị `1..6` (lưu nội bộ `0..5`), nguồn `1` (`0`), đích `6` (`5`).
   - Cạnh (theo nhãn `1..6`): `(1,2,5), (1,3,2), (2,3,1), (2,4,5), (3,4,9), (3,5,11), (4,5,2), (4,6,8), (5,6,3)`.
   - Tọa độ gợi ý đẹp trên Canvas `520x360`: `1:(70,180), 2:(200,80), 3:(200,280), 4:(340,80), 5:(340,280), 6:(460,180)`.
2. **Preset 2 – `Đồ thị Thưa - Giao thông Ngoại ô (8 đỉnh, 10 cạnh)`:**
   - Dạng lưới thưa, rất ít cạnh gây giảm khóa để minh họa Binary Heap gọn nhẹ.
3. **Preset 3 – `Đồ thị Dày - Giao thông Đô thị (7 đỉnh, 18 cạnh có hướng)`:**
   - Nhiều đường đi chéo làm nhãn khoảng cách cập nhật liên tục.
4. **Preset 4 – ` Kịch bản Kích hoạt Mark & Cascading-Cut (10 đỉnh có hướng)`:**
   - Thiết kế đặc biệt để khi hội đồng hỏi *"Đâu là lúc Fibonacci Heap đánh dấu `mark = TRUE` và cắt dây chuyền `Cascading-Cut`?"*, bấm chọn Preset 4 sẽ thấy rõ từng bước:
     - Đỉnh `0` (nguồn) nối tới `1` với trọng số `10`, và nối tới `2..9` với trọng số `52, 53, 54, 55, 56, 57, 58, 59`.
     - Khi rút `0`, các đỉnh `1..9` được giảm khóa thành `10` và `52..59` (nằm trên danh sách gốc).
     - Khi rút `1` (`d=10`), `CONSOLIDATE` ghép 8 gốc `{2..9}` thành một cây nhị thức bậc 3 ($B_3$) có gốc `2`, trong đó có một nút trung gian `y` (khóa ~`54` hoặc `56`) mang ít nhất 2 con `c1`, `c2`!
     - Đỉnh `1` có thêm các cung đi tới chính các nút con sâu trong cây $B_3$ đó (cụ thể nối từ `1` tới tất cả các đỉnh `4, 5, 6, 7, 8, 9` theo thứ tự từ con sâu lên với trọng số `20..25` sao cho khóa mới `30..35 < 52`):
       - Lần giảm khóa con thứ nhất của nút trung gian `y`: `CUT` con thứ nhất lên gốc $\rightarrow$ `y` không phải gốc nên **`mark[y]` chuyển sang `1` (tô màu cam/đen nổi bật trên UI!)**.
       - Lần giảm khóa con thứ hai của `y`: `CUT` con thứ hai lên gốc $\rightarrow$ vì `mark[y] == 1`, thủ tục **`CASCADING-CUT` kích hoạt và cắt luôn cả `y` khỏi cha của nó đưa lên danh sách gốc!**
