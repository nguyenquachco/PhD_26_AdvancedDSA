# 01. Phân tích Yêu cầu, Cơ sở Lý thuyết và Trọng tâm Chấm điểm

> Tài liệu này tổng hợp kết quả khảo sát từ `Problems.md`, bộ slide bài giảng môn *Cấu trúc dữ liệu và thuật toán nâng cao* (`resources/Slides` – TS. Nguyễn Mạnh Hùng, Học viện Kỹ thuật Quân sự), và báo cáo mẫu (`samples/report`). Mọi mô hình AI tham gia lập trình và viết báo cáo cần đọc kỹ tài liệu này để bám sát thuật ngữ và yêu cầu học thuật của môn học.

---

## 1. Thông tin chung về Đề tài

- **Môn học:** Cấu trúc dữ liệu và thuật toán nâng cao
- **Đề tài:** *So sánh hiệu quả của Binary Heap và Fibonacci Heap trong giải quyết bài toán tìm đường đi ngắn nhất ở các đồ thị với mật độ cạnh khác nhau*
- **Nhóm thực hiện:** Nhóm 12 – Lớp Cao học K38A (Nguyễn Ngọc Tân, Lê Đình Quang, Huỳnh Đăng Linh, Nguyễn Quách Cơ)
- **Định hướng chấm điểm của giảng viên:**
  1. **Trọng tâm số 1 (Chấm điểm chính):** Phần thực thi cấu trúc dữ liệu (`Binary Heap`, `Fibonacci Heap` – gồm bản con trỏ chuẩn và bản tối ưu mảng chỉ số liên tục) và thuật toán `Dijkstra` viết bằng **ngôn ngữ C ở các file mã nguồn riêng biệt**.
  2. **Trọng tâm số 2 (Chấm điểm chính):** Phân tích, lý giải sâu sắc hiệu quả thực tế so với lý thuyết tiệm cận (Big-O) trên từng dạng đồ thị (thưa, dày ngẫu nhiên, dày bất lợi nhiều phép giảm khóa), chỉ ra nguyên nhân gốc rễ (hằng số ẩn $C$, số thao tác cơ bản thực tế, chi phí quản lý con trỏ, hiệu năng bộ nhớ đệm CPU cache), từ đó rút ra khuyến nghị vận dụng thực tiễn.
  3. **Phần Giao diện (Không chấm điểm đồ họa, nhưng BẮT BUỘC hiểu và giải thích được từng dòng code):** Giao diện phải trực quan, thân thiện, có:
     - **Chế độ 1 – So sánh hiệu năng (Benchmark Console):** Chạy thực nghiệm trên đồ thị cỡ lớn với mật độ cạnh khác nhau và in bảng thống kê chi tiết (thời gian, bộ nhớ, số phép toán từng loại, ước lượng hằng số ẩn) ra ô văn bản kiểu cửa sổ Console.
     - **Chế độ 2 – Mô phỏng từng bước (Step-by-Step Visualizer):** Chạy từng bước trên đồ thị cỡ nhỏ ($N \le 15$), hiển thị đồng thời:
       - Trạng thái đồ thị: nhãn khoảng cách $d[v]$, mũi tên đỉnh cha $\pi[v]$ (cây đường đi ngắn nhất), đánh dấu các đỉnh đã tối ưu $S$, đỉnh đang xét $u$, cạnh đang nới lỏng $(u, v)$.
       - Trạng thái của **cả 2 cấu trúc dữ liệu** (`Binary Heap` và `Fibonacci Heap`), thay đổi của từng heap theo từng bước và tên phép toán đang thực hiện (`Insert`, `Extract-Min`, `Sift-Up`, `Sift-Down`, `Consolidate`, `Fib-Heap-Link`, `Decrease-Key`, `Cut`, `Cascading-Cut`).

---

## 2. Đối chiếu Nội dung từ Slide Bài giảng của Giảng viên

Qua khảo sát các slide trong `resources/Slides/`, chương trình và báo cáo cần thống nhất các ký hiệu, thuật ngữ và giải thuật chuẩn CLRS mà giảng viên sử dụng:

### 2.1. Binary Heap (`Lecture 1- Introduction.pptx`, `Lecture 11-Binary, BinomHeaps-Prim-Dijkstra.ppt`)
- Cây nhị phân gần đầy đủ (*almost complete binary tree*), thỏa tính chất đống cực tiểu (*min-heap ordered*): $\text{key}[\text{parent}(i)] \le \text{key}[i]$.
- Biểu diễn bằng mảng 0-indexed (`Arr[0..size-1]`):
  - `parent(i) = (i - 1) / 2`
  - `left(i) = 2 * i + 1`
  - `right(i) = 2 * i + 2`
- **Điểm kỹ thuật bắt buộc trong Dijkstra:** Để thao tác `DECREASE-KEY(v, new_key)` đạt chuẩn $O(\log V)$ theo đúng `Lecture 11` Slide 5 (`1 make-heap`, $|V|$ `insert`, $|V|$ `delete-min`, $|E|$ `decrease-key`), cấu trúc `BinaryHeap` **bắt buộc phải duy trì mảng ánh xạ vị trí `pos[v]`** (lưu chỉ số hiện tại của đỉnh `v` trong mảng `heap[]`, cập nhật mỗi khi hoán đổi 2 phần tử). **Tuyệt đối không dùng kiểu "lazy push" (đẩy bản sao trùng lặp vào heap)** vì làm kích thước heap phình lên $O(E)$ và sai lệch phép đo so sánh với Fibonacci Heap.

### 2.2. Fibonacci Heap (`Lecture 9-FiboHeaps.ppt`)
Slide `Lecture 9` trình bày theo đúng sách *Introduction to Algorithms (CLRS)*:
- **Cấu trúc nút `x`:**
  - `key`: trọng số/nhãn khoảng cách hiện tại $d[v]$.
  - `vertex`: chỉ số đỉnh đồ thị $v$.
  - `p`: con trỏ tới nút cha (`NIL` nếu là gốc).
  - `child`: con trỏ tới một nút con bất kỳ.
  - `left`, `right`: con trỏ anh em trái/phải tạo thành **danh sách liên kết kép vòng tròn** (*circular doubly linked list*). Nếu `y` là phần tử duy nhất: `left[y] = right[y] = y`.
  - `degree`: bậc của nút (số con trực tiếp trong danh sách con). Bậc tối đa thỏa $D(n) \le \lfloor \log_\phi n \rfloor$ với tỷ lệ vàng $\phi = \frac{1 + \sqrt{5}}{2} \approx 1.61803$. (Với $n \le 10^7$, $D(n) \le 34$; mảng `A[64]` trong `CONSOLIDATE` dư sức chứa mọi đồ thị thực tế).
  - `mark`: cờ boolean (`TRUE`/`FALSE`), ghi nhận nút `x` đã mất 1 con kể từ lần cuối `x` trở thành con của một nút khác hay chưa (`mark[x] == TRUE` được tô đen trên hình minh họa).
- **Cấu trúc đống `H`:**
  - `min`: con trỏ trỏ tới nút gốc có khóa nhỏ nhất.
  - `n`: tổng số nút hiện có trong `H`.
  - `t`: số cây trong danh sách gốc $t(H)$.
  - `m`: số nút đang bị đánh dấu $m(H)$.
- **Hàm thế năng (Potential Function – Slide 6, 14, 27, 34):**
  $$\Phi(H) = t(H) + 2m(H)$$
  *Gợi ý ăn điểm tuyệt đối khi bảo vệ:* Hiển thị trực tiếp $t(H)$, $m(H)$ và $\Phi(H) = t(H) + 2m(H)$ ngay trên khung vẽ Fibonacci Heap ở giao diện mô phỏng!
- **Các thủ tục chuẩn cần cài đặt đúng tên/logic:**
  1. `MAKE-FIB-HEAP`: $O(1)$
  2. `FIB-HEAP-INSERT(H, x)`: Chèn thẳng vào danh sách gốc, cập nhật `min[H]` – chi phí thực và khấu hao đều $O(1)$.
  3. `FIB-HEAP-EXTRACT-MIN(H)`: Đưa các con của `z = min[H]` lên danh sách gốc, xóa `z`, gọi `CONSOLIDATE(H)` dùng mảng bậc `A[0..D(n)]` và `FIB-HEAP-LINK(H, y, x)` để ghép các cây cùng bậc – chi phí thực $O(D(n) + t(H))$, chi phí khấu hao $O(\log V)$.
  4. `FIB-HEAP-DECREASE-KEY(H, x, k)`: Giảm khóa; nếu vi phạm thứ tự heap với cha `y` thì gọi `CUT(H, x, y)` đưa `x` lên danh sách gốc rồi gọi đệ quy/vòng lặp `CASCADING-CUT(H, y)` – chi phí thực $O(c)$, chi phí khấu hao $O(1)$.

### 2.3. Ví dụ Đồ thị Chuẩn từ Bài giảng 12 (`Lecture 12-UngdungdongFibonaci.pptx`)
Slide 5–9 của `Lecture 12` minh họa từng bước Dijkstra với Fibonacci Heap trên đồ thị vô hướng liên thông **6 đỉnh (1..6), 9 cạnh**, xuất phát từ đỉnh `1` đến đỉnh `6`:
- Các cạnh vô hướng `(u, v, w)`:
  - `(1, 2, 5)`, `(1, 3, 2)`
  - `(2, 3, 1)`, `(2, 4, 5)`
  - `(3, 4, 9)`, `(3, 5, 11)`
  - `(4, 5, 2)`, `(4, 6, 8)`
  - `(5, 6, 3)`
- Thứ tự rút đỉnh chuẩn: `1 (d=0)` $\rightarrow$ `3 (d=2)` $\rightarrow$ `2 (d=3)` $\rightarrow$ `4 (d=8)` $\rightarrow$ `5 (d=10)` $\rightarrow$ `6 (d=13)`. Đường đi ngắn nhất `1 -> 3 -> 2 -> 4 -> 5 -> 6` có tổng trọng số `13`.
- **Lưu ý quan trọng:** Đưa nguyên bản đồ thị 6 đỉnh 9 cạnh này làm **Preset mặc định số 1** của chương trình demo sẽ giúp đối chiếu khớp 100% với slide của thầy khi bảo vệ!

---

## 3. Ba Phát hiện Học thuật Cốt lõi Cần Nhấn mạnh trong Thực nghiệm & Báo cáo

Để đạt điểm tối đa ở phần *"giải thích hiệu quả, nguyên nhân, suy ra trường hợp vận dụng"* và phần *"Ý tưởng nghiên cứu thêm"* trong `Problems.md` (dòng 12 & 22):

### Phát hiện 1: Độ phức tạp lý thuyết vs. Hằng số ẩn thực tế ($C$) và Bộ nhớ đệm (CPU Cache)
| Tiêu chí | Binary Heap (Mảng + `pos[]`) | Fibonacci Heap (Con trỏ chuẩn 64-bit) | Fibonacci Heap Cải tiến (Mảng chỉ số 32-bit – `Problems.md`) |
|---|---|---|---|
| `Insert` | $O(\log V)$ | $O(1)$ | $O(1)$ |
| `Extract-Min` | $O(\log V)$ | $O(\log V)$ khấu hao | $O(\log V)$ khấu hao |
| `Decrease-Key` | $O(\log V)$ | $O(1)$ khấu hao | $O(1)$ khấu hao |
| Tổng Dijkstra | $O((V + E)\log V)$ | $O(V\log V + E)$ | $O(V\log V + E)$ |
| Bộ nhớ / nút | **16 byte** (`8B key + 4B vertex + 4B pos`) | **48 byte struct** + ~16B `malloc` header $\approx$ **64 byte** | **32 byte** (`8B key + 4x4B index + 4B vertex + 1B degree + 1B mark + 2B pad`), **0 byte header** |
| Tính cục bộ Cache | Rất cao (mảng liên tục) | Rất kém (con trỏ phân tán, cache miss cao) | Khá tốt (nằm gọn trong 1 vùng nhớ liên tục `calloc`) |

### Phát hiện 2: Nghịch lý "Đồ thị dày ngẫu nhiên" (Tại sao đồ thị dày sinh ngẫu nhiên đều vẫn chưa làm Fibonacci Heap thắng?)
- Nhiều người lầm tưởng cứ đồ thị dày ($E \approx V^2/2$) là thuật toán thực hiện $\Theta(V^2)$ lần `Decrease-Key`.
- **Sự thật toán học:** Vòng lặp kề duyệt qua $E$ cạnh (phép kiểm tra `if d[u] + w(u,v) < d[v]` luôn chạy $E$ lần ở **cả hai** thuật toán), nhưng lệnh `Decrease-Key` **chỉ được gọi khi điều kiện `d[u] + w < d[v]` đúng**!
- Trên đồ thị dày có trọng số ngẫu nhiên phân bố đều $\text{Uniform}(1, W)$, xác suất một cạnh sau cải thiện đường đi ngắn nhất giảm theo chuỗi điều hòa, nên số lần gọi `Decrease-Key` trung bình chỉ cỡ **$O(V \ln V)$** chứ không phải $\Theta(V^2)$! Khi số lần `Decrease-Key` thực tế nhỏ, lợi thế $O(1)$ của Fibonacci Heap không bù đắp nổi chi phí nặng nề của `CONSOLIDATE` trong $V$ lần `Extract-Min`!
- **Khi nào `Decrease-Key` đạt cực đại $\Theta(E)$?** Khi đồ thị dày có cấu trúc phân tầng hoặc trọng số giảm dần theo thứ tự khám phá (*Adversarial / Relay Dense Graph* – đúng như yêu cầu ở dòng 12 `Problems.md`: *"Thiết kế đồ thị đầu vào để tăng cường số lượng của một số thao tác để đánh giá hiệu quả"*). Lúc này số phép `Decrease-Key` vọt lên hàng triệu phép (tiệm cận $E$), Binary Heap tốn $O(\log V)$ lần đổi chỗ cho mỗi lần giảm khóa, trong khi Fibonacci Heap chỉ tốn $O(1)$ cắt nối, giúp Fibonacci Heap (nhất là bản tối ưu mảng chỉ số 32-byte) bứt phá rõ rệt về số phép toán cơ bản và thời gian thực thi khi $V$ đủ lớn!

### Phát hiện 3: Cải tiến Fibonacci Heap bằng Mảng chỉ số liên tục (Arena/Index Pool – 32 bytes/node)
- Hiện thực hóa trọn vẹn ý tưởng dòng 22 `Problems.md`:
  - Bản gốc dùng 4 con trỏ 64-bit (`p`, `child`, `left`, `right` = 32B) + `double key` (8B) + `int32_t vertex` (4B) + `uint8_t degree` (1B) + `uint8_t mark` (1B) + 2B padding = **48 byte/nút** (chưa tính overhead của `malloc` cho $V$ lần cấp phát rời rạc).
  - Bản cải tiến cấp phát **1 mảng duy nhất $V$ phần tử liên tiếp**, thay 4 con trỏ 8-byte bằng 4 chỉ số `int32_t` (`-1` biểu diễn `NIL`, tốn $4 \times 4 = 16\text{B}$) + `double key` (8B) + `int32_t vertex` (4B) + `uint8_t degree` (1B) + `uint8_t mark` (1B) + 2B padding = **đúng 32 byte/nút** (giảm đúng $1/3$ dung lượng struct, loại bỏ 100% chi phí gọi `malloc`/`free` từng nút và tăng tốc độ nạp dòng cache L1/L2).
  - Đo thực nghiệm cả 3 biến thể (`Binary Heap`, `FibHeap Pointer`, `FibHeap Pool`) trong chương trình C sẽ chứng minh bằng con số thực tế lý thuyết trong `Problems.md`!
