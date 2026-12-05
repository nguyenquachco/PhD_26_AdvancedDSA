# 05. Dàn ý Chi tiết Báo cáo LaTeX (Chuẩn Học viện KTQS) & Cẩm nang Bảo vệ Trước Hội đồng

> Tài liệu này ánh xạ 100% các mục nội dung yêu cầu trong `Problems.md` (dòng 26–48) vào khung trình bày LaTeX chuẩn của Học viện Kỹ thuật Quân sự (`samples/report/main.tex`), kèm danh sách câu hỏi phản biện thường gặp nhất và cách trả lời ngắn gọn, thuyết phục.

---

## 1. Cấu trúc Thư mục và Các Chương của Báo cáo LaTeX (`report/`)

Kế thừa hoàn toàn preamble `xelatex` + font `texgyretermes` / `texgyrecursor` + khung bìa đôi `tikz` từ `samples/report/main.tex` (đảm bảo vừa biên dịch trực tiếp bằng `C:\texlive\2026` trên máy bạn, vừa nén `.zip` tải lên **Overleaf** chạy ngay với Compiler = **XeLaTeX**!):

- **Trang bìa:** Học viện Kỹ thuật Quân sự – Viện CNTT&TT; Học phần: *Cấu trúc dữ liệu và thuật toán nâng cao*; Đề tài: *So sánh hiệu quả của Binary Heap và Fibonacci Heap trong giải quyết bài toán tìm đường đi ngắn nhất ở các đồ thị với mật độ cạnh khác nhau*; Học viên: Nhóm 12 – Lớp Cao học K38A.
- **Mở đầu (`chapters/mo_dau.tex`):**
  1. Sự cần thiết của việc lựa chọn cấu trúc dữ liệu phù hợp và quy luật đánh đổi (*trade-off*) giữa độ phức tạp tiệm cận, hằng số ẩn và bộ nhớ trong khoa học máy tính.
  2. Tình huống thực tế phát sinh bài toán: Hệ thống định tuyến giao thông liên tỉnh/nông thôn (đồ thị thưa $E \approx 3V$) so với mạng giao thông đa phương thức đô thị thông minh / mạng điều phối UAV dày đặc / ma trận khoảng cách hậu cần (đồ thị dày $E \approx \Theta(V^2)$).
  3. Mục tiêu, phạm vi và đóng góp của bài tập lớn (bao gồm cả phần mở rộng tối ưu Fibonacci Heap bằng mảng chỉ số 32-byte).
- **Chương 1 – Bài toán Tìm Đường đi Ngắn nhất và Cơ sở Lý thuyết (`chapters/chuong1.tex`):**
  1. Phát biểu toán học bài toán SSSP (*Single-Source Shortest Path*), đầu vào, đầu ra, hạn chế của cài đặt mảng tuyến tính thông thường $O(V^2)$ khi $V$ lớn và mạng thưa, lý do cần hàng đợi ưu tiên (Heap).
  2. Cấu trúc dữ liệu **Binary Min-Heap**: biểu diễn mảng, mảng ánh xạ vị trí `pos[v]`, các phép toán `Insert`, `Extract-Min`, `Decrease-Key`, ưu/nhược điểm.
  3. Cấu trúc dữ liệu **Fibonacci Heap**: danh sách liên kết kép vòng, bậc nút $D(n) \le \lfloor \log_\phi n \rfloor$, cờ đánh dấu `mark`, hàm thế năng $\Phi(H) = t(H) + 2m(H)$, giải thích ý nghĩa từng bước trong `CONSOLIDATE`, `CUT` và `CASCADING-CUT`.
  4. Thuật toán **Dijkstra** kết hợp hàng đợi ưu tiên và chứng minh tính đúng đắn (bất biến vòng lặp theo `Lecture 2-2`).
  5. Phân tích độ phức tạp 2 mức:
     - Mức 1 (Lý thuyết tiệm cận Big-O): $O((V+E)\log V)$ so với $O(V\log V + E)$.
     - Mức 2 (Thực tế phần cứng): hằng số nhân $C$, chi phí chuẩn bị (*overhead*), kích thước nút trong bộ nhớ 64-bit và hiệu ứng dòng bộ nhớ đệm (*CPU cache line 64 bytes*).
  6. Đề xuất cải tiến **Fibonacci Heap dùng mảng chỉ số liên tục 32-byte (`FibHeapPool`)** giảm $1/3$ bộ nhớ struct và triệt tiêu cấp phát rời rạc `malloc`.
- **Chương 2 – Thiết kế và Cài đặt Chương trình (`chapters/chuong2.tex`):**
  1. Kiến trúc phân tách 2 tầng: Lõi thuật toán C11 độc lập (`dijkstra_engine.exe`) và Giao diện trực quan Python `tkinter`.
  2. Tổ chức mã nguồn, bảng mô tả nhiệm vụ từng file `.h`/`.c`/`.py` và các hàm chính.
  3. Thiết kế 4 họ đồ thị đầu vào (`sparse_road`, `medium_random`, `dense_random`, `dense_adversarial`) và cơ chế đo đạc công bằng + tự kiểm chứng tính đúng đắn.
  4. Mô tả giao diện đồ họa (Tab 1 Mô phỏng từng bước & Tab 2 Benchmark Console) – giải thích sau mỗi thao tác thông tin gì được cập nhật trên màn hình.
  5. Trích dẫn và giải thích các đoạn mã C quan trọng nhất (`bin_heap_decrease_key`, `fib_heap_consolidate`, `fib_heap_cascading_cut`, `FibNodePool` 32-byte).
- **Chương 3 – Thực nghiệm, Kết quả và Bình luận (`chapters/chuong3.tex`):**
  1. Môi trường thực nghiệm (CPU, RAM, OS Windows, trình biên dịch C với cờ tối ưu `-O2`/`/O2`).
  2. Kiểm chứng hoạt động trên bộ dữ liệu nhỏ: Đối chiếu từng bước với ví dụ 6 đỉnh của Bài giảng 12 và kịch bản 10 đỉnh kích hoạt `Cascading-Cut` (kèm ảnh chụp giao diện).
  3. Kết quả so sánh đa chiều trên dữ liệu trung bình và lớn ($V = 200 \dots 4000$):
     - Bảng & biểu đồ `pgfplots` về **Bộ nhớ sử dụng**.
     - Bảng & biểu đồ về **Số phép toán từng loại & hệ số hằng ẩn thực nghiệm $C$**.
     - Bảng & biểu đồ về **Thời gian thực thi thực tế (ms)**.
     - Đối chiếu riêng giữa **FibHeap Con trỏ (48B)** và **FibHeap Mảng chỉ số (32B)**.
  4. Bình luận sâu nguyên nhân của từng hiện tượng (đặc biệt giải thích sự khác biệt giữa `dense_random` và `dense_adversarial`!).
  5. Bảng khuyến nghị vận dụng thực tế rõ ràng: Khi nào dùng Binary Heap? Khi nào dùng Fibonacci Heap mảng chỉ số? Khi nào dùng mảng đơn thuần $O(V^2)$?
- **Kết luận (`chapters/ket_luan.tex`), Tài liệu tham khảo (`chapters/tai_lieu.tex`) & Phụ lục (`chapters/phu_luc.tex`):**
  - Phụ lục A: Hướng dẫn cài đặt môi trường và các lệnh biên dịch/tái lập kết quả.
  - Phụ lục B: Hình ảnh chụp đầy đủ hoạt động của chương trình và thêm các biểu đồ mở rộng.
  - Phụ lục C: Toàn văn mã nguồn C phần cấu trúc dữ liệu và thuật toán (`\tepma{...}`).

---

## 2. Cẩm nang Hỏi – Đáp Nhanh Khi Bảo vệ Đồ án Trước Hội đồng

### Câu 1: *"Tại sao lý thuyết nói Fibonacci Heap là $O(V\log V + E)$ tốt hơn Binary Heap $O((V+E)\log V)$ trên đồ thị dày, nhưng khi chạy đồ thị dày sinh ngẫu nhiên (`dense_random`), Binary Heap vẫn chạy nhanh hơn?"*
- **Trả lời (ăn điểm tuyệt đối):** Có **2 nguyên nhân gốc rễ**:
  1. **Số lần gọi `Decrease-Key` thực tế:** Trên đồ thị dày có trọng số ngẫu nhiên phân bố đều, dù vòng lặp kiểm tra hết $E \approx V^2$ cạnh nhưng xác suất một cạnh sau cải thiện được nhãn $d[v]$ rất thấp, nên số lần thực sự gọi `Decrease-Key` chỉ tăng theo chuỗi điều hòa $O(V \ln V) \ll E$. Khi `Decrease-Key` gọi ít, lợi thế $O(1)$ của Fibonacci Heap không được phát huy.
  2. **Hằng số ẩn $C$ và CPU Cache:** Mỗi lần `Extract-Min` của Fibonacci Heap phải duyệt các con, nối danh sách vòng và quét bảng bậc `A[]` trong `CONSOLIDATE`, đồng thời mỗi nút con trỏ nặng 48 byte (cộng header cấp phát động) nằm rải rác gây trượt bộ nhớ đệm (*cache miss*). Ngược lại Binary Heap chỉ tốn 16 byte/phần tử trên mảng liên tục nên rất thân thiện với L1/L2 cache.
  - **Minh chứng tiếp theo trên phần mềm:** Chuyển sang chạy mẫu `dense_adversarial` (đồ thị dày có trọng số phân tầng ép gần 100% cạnh đều gây giảm khóa, hàng triệu lệnh `Decrease-Key`), lúc này tổng số thao tác cơ bản của Binary Heap vọt lên gấp nhiều lần và Fibonacci Heap (nhất là bản tối ưu mảng chỉ số 32-byte) thể hiện rõ ưu thế tiệm cận!

### Câu 2: *"Em giải thích cho thầy phần giao diện Python kết nối với code C như thế nào? Dòng lệnh vẽ Heap hoạt động ra sao?"*
- **Trả lời (ngắn gọn trong 30 giây):**
  - Phần thuật toán và cấu trúc dữ liệu được biên dịch thành chương trình C độc lập `bin/dijkstra_engine.exe`.
  - Giao diện chỉ dùng thư viện chuẩn `tkinter` có sẵn của Python, gồm 3 bước rất đơn giản:
    1. Dùng `subprocess.run(...)` gọi `dijkstra_engine.exe`. Ở Tab Benchmark, Python đọc văn bản kết quả từ `stdout` của C và in thẳng vào ô `ScrolledText`.
    2. Ở Tab Mô phỏng đồ thị nhỏ, chương trình C xuất ra file `trace.json` lưu mảng trạng thái từng bước; Python dùng `json.load()` đọc thành danh sách `steps[]`. Bấm *Bước tiếp* hay *Bước trước* chỉ là tăng/giảm biến đếm `step_idx` rồi gọi lại hàm vẽ.
    3. Trong `ui/visualizer.py`, hàm vẽ chỉ tính tọa độ `(x, y)` rồi gọi 3 hàm cơ bản của `Canvas`: `create_line` (vẽ cạnh/nhánh cây), `create_oval` (vẽ hình tròn nút) và `create_text` (in nhãn khoảng cách và khóa).

### Câu 3: *"Trong Binary Heap của em, làm sao hàm `Decrease-Key(v, new_key)` tìm được đỉnh `v` đang nằm ở ô nào của mảng mà không mất $O(V)$ tìm kiếm tuyến tính?"*
- **Trả lời:** Trong struct `BinaryHeap` (`include/binary_heap.h`), nhóm duy trì thêm một mảng nguyên `pos[V]` lưu vị trí hiện tại của mỗi đỉnh `v` trong mảng `data[]`. Mỗi khi `sift_up` hoặc `sift_down` đổi chỗ hai phần tử ở chỉ số `i` và `j`, hàm `swap` cập nhật lại ngay `pos[data[i].vertex] = i` và `pos[data[j].vertex] = j` với chi phí $O(1)$. Nhờ đó `Decrease-Key` nhảy thẳng tới ô `i = pos[v]` trong $O(1)$ và vun lên (`sift_up`) trong $O(\log V)$.

### Câu 4: *"Ý nghĩa của biến `mark[x]` và hàm thế năng $\Phi(H) = t(H) + 2m(H)$ trong Fibonacci Heap là gì?"*
- **Trả lời:** Để giữ bậc tối đa của mọi nút luôn bị chặn bởi $O(\log V)$ (cụ thể $D(n) \le \lfloor \log_\phi n \rfloor$), mỗi nút không phải gốc chỉ được phép mất tối đa 1 người con. Khi mất con lần thứ nhất (do `Decrease-Key` cắt con đó lên gốc), ta đánh dấu `mark[x] = TRUE` (tương ứng nạp thêm 2 đơn vị thế năng vào $2m(H)$). Nếu `x` tiếp tục mất con thứ hai, `Cascading-Cut` sẽ cắt luôn `x` đưa lên danh sách gốc và xóa dấu `mark[x] = FALSE`: 2 đơn vị thế năng đã tích lũy trước đó sẽ chi trả 1 đơn vị cho chi phí cắt đưa `x` thành cây gốc mới (tăng $t(H)$ thêm 1) và 1 đơn vị cho công việc hợp nhất `CONSOLIDATE` về sau, giúp chi phí khấu hao của `Decrease-Key` giữ ở mức $O(1)$!
