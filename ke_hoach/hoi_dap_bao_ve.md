# Hỏi đáp chuẩn bị bảo vệ

Bản nháp do AI soạn từ chính số liệu và mã của dự án. **Mỗi thành viên cần tự đọc, hiểu và sửa lại bằng lời của mình**; số liệu lấy từ `results/NHAN_XET.md` và báo cáo (`report/main.pdf`, Chương 4).

---

**1. Vì sao về lý thuyết Fibonacci Heap tốt hơn nhưng thực tế (đồ thị thưa) lại chậm hơn?**
Ba lý do: (a) *hằng số ẩn*: thao tác `O(1)` khấu hao của Fibonacci Heap vẫn gồm nhiều lần đọc/ghi con trỏ, còn một lần sift của Binary Heap chỉ là vài phép so sánh và đổi chỗ trên mảng; (b) *bộ nhớ đệm*: nút Fibonacci Heap cấp phát riêng, rải rác trong bộ nhớ, mỗi lần đi theo con trỏ dễ trượt cache, trong khi mảng Binary Heap nằm liền nhau; (c) *số lần giảm khóa thực tế nhỏ*: trên đường bộ chỉ 6–9% số cạnh gây giảm khóa nên ưu thế `O(1)` gần như không dùng tới. Số đo: FH làm ít phép toán hơn ~20% nhưng chậm hơn 1,9–2,9 lần.

**2. Chứng minh `DecreaseKey` của Fibonacci Heap là `O(1)` khấu hao? Vì sao cần dấu `mark`?**
Dùng hàm thế năng `Φ = t + 2m` (t: số cây trong danh sách gốc, m: số nút bị đánh dấu). Giảm khóa gây `c` lần cắt (1 lần cắt đầu + `c−1` lần cắt dây chuyền): chi phí thực `O(c)`, `t` tăng `c`, `m` giảm tối đa `c−1` và tăng tối đa 1 → `ΔΦ ≤ 4 − c`, nên chi phí khấu hao `O(c) + 4 − c = O(1)`. Dấu `mark` bảo đảm mỗi nút chỉ mất tối đa một con trước khi bị cắt, nhờ đó cây bậc `k` có ≥ `F(k+2)` nút (xem Bổ đề 2.7 trong báo cáo); nếu không có thì cây có thể thành "cái cột" cao, bậc không còn `O(log n)`.

**3. Vì sao bậc tối đa là `O(log n)`? Liên hệ số Fibonacci?**
Con thứ `i` (theo thứ tự được ghép) của một nút có bậc ≥ `i − 2` (khi ghép thì hai nút cùng bậc, sau đó chỉ được mất tối đa một con). Gọi `s_k` là kích thước nhỏ nhất của nút bậc `k`: `s_k ≥ 2 + Σ s_j` ⇒ `s_k ≥ F(k+2) ≥ φ^k`. Suy ra `k ≤ log_φ n ≈ 1,44 log₂ n`.

**4. Dijkstra sai khi nào? Vì sao?**
Khi có cạnh âm. Chứng minh đúng đắn dùng bước `δ(s,y) ≤ δ(s,u)` (đường đi tiếp từ `y` tới `u` không làm khoảng cách giảm), chỉ đúng khi trọng số ≥ 0. Phản ví dụ: cung `s→a` nặng 1, `s→b` nặng 3, `b→a` nặng −5: `a` bị chốt với `d=1` trong khi khoảng cách đúng là −2.

**5. Đồ thị đối kháng hoạt động thế nào? Vì sao công thức có `n²`?**
Đường 1–2–…–n có trọng số 1 nên `dist(j) = j−1` và các đỉnh được chốt theo thứ tự 1..n. Mọi cạnh khác có trọng số `2(n+1−i)n² + (phần phụ < n²)`: thành phần `2(n+1−i)n²` giảm 2n² mỗi khi `i` tăng 1, lớn hơn mọi phần phụ, nên đề xuất khoảng cách tới `j` qua đỉnh `i` luôn nhỏ hơn đề xuất qua `i−1` ⇒ mọi cạnh dư gây đúng một giảm khóa, tổng `m − (n−1)`. Phần phụ có hai dạng (i lẻ/chẵn) để đảo thứ tự khóa trong heap, làm nút phải đi lên nhiều tầng trong Binary Heap. Kiểm chứng: 2 700/2 700 dòng đo đúng bằng `m − (n−1)`.

**6. Đo bộ nhớ thế nào? Vì sao FH (con trỏ) lại ít tốn hơn FHP ở đường bộ?**
Heap tự tính số byte của mình (`bh_peak_bytes`, `fh_peak_bytes`, `fhp_peak_bytes`): BH và FHP cấp phát mảng cố định theo n; FH ghi lại số nút sống lớn nhất cùng lúc (mức đỉnh). BH = 20,0 B/đỉnh, FHP = 36,0 B/đỉnh (cố định theo n). FH chỉ tốn `16n + 48L` (L = số nút đang sống): trên đường bộ heap Dijkstra chỉ chứa vài nghìn đỉnh "biên" (≈ 4 300 trên 23,9 triệu đỉnh) nên FH chỉ ~16 B/đỉnh, ít hơn cả BH; FHP luôn giữ chỗ cho n nút (36 B/đỉnh). Trên đồ thị dày/đối kháng gần như mọi đỉnh nằm trong heap nên FH lên 64 B/đỉnh, FHP rẻ hơn. (Con số của FH chưa tính ~16 byte quản lý của `malloc` mỗi nút.)

**7. 100 lần chạy để làm gì? CI95 nghĩa là gì?**
Để lấy trung bình và đo độ dao động (nhiễu hệ điều hành; với đồ thị ngẫu nhiên còn do mỗi lần sinh một đồ thị khác). CI95 = 1,96·σ/√N là khoảng mà giá trị trung bình thật nằm trong đó với xác suất ~95%. Ở đây CI95 tối đa ≈ 4% giá trị trung bình, nên các khác biệt > 10% là đáng tin. Với đồ thị đối kháng (tất định), 100 lần chỉ để lấy trung bình thời gian, các bộ đếm thao tác giống hệt nhau.

**8. Vì sao chèn đỉnh khi gặp lần đầu thay vì chèn sẵn n đỉnh với khóa ∞?**
Heap nhỏ hơn (chỉ chứa biên), mỗi lần nới lỏng thành công là *hoặc* insert *hoặc* decrease-key nên đếm rõ ràng, và đây là cách cài phổ biến. Với cách chèn sẵn, số `Insert` là `n` nhưng mọi nới lỏng đều là `DecreaseKey`; cả hai cách cho cùng kết quả.

**9. Dữ liệu đường phố lấy ở đâu, trọng số là gì, đã lọc lỗi nào? Vì sao không dùng các bộ trên Network Repository/SuiteSparse?**
Lấy từ cuộc thi 9th DIMACS Challenge (Shortest Paths), nguồn gốc TIGER/Line của Mỹ; trọng số là độ dài đoạn đường (đơn vị 0,1 m), có tọa độ. Trang gốc đã ngừng hoạt động nên tải từ Internet Archive. Các bộ roadNet-CA, great-britain-osm, road-usa trên Network Repository chỉ có cấu trúc (không trọng số) nên không phản ánh đúng thực tế. Làm sạch 5 bước: tọa độ hỏng, khuyên, gộp cung hai chiều/trùng lấy nhỏ nhất, kiểm tra trọng số với khoảng cách chim bay, giữ thành phần liên thông lớn nhất. DIMACS rất sạch (không có lỗi ở B1, B2, B4); OpenFlights có 7 thành phần liên thông.

**10. Hằng số C tính thế nào, ý nghĩa?**
`C_ops = ops / ((n+m) log₂ n)` (BH) hoặc `ops / (m + n log₂ n)` (FH); `ops = so sánh + đổi chỗ + ghép + cắt + cắt dây chuyền`. C là "hằng số ẩn" trong Big-O: số phép toán thực cho mỗi đơn vị của mô hình. Đo được BH ≈ 0,9, FH ≈ 1,8 và gần như không đổi (±6%) khi n tăng 40 lần ⇒ xác nhận độ phức tạp. Nhưng `C_time` (ns mỗi đơn vị) tăng 2–2,8 lần khi n lớn vì hiệu ứng cache nên thời gian tăng nhanh hơn số phép toán.

**11. Có cách nào nhanh hơn cả hai không?**
Có, tùy bài toán: với trọng số nguyên nhỏ dùng thuật toán Dial hoặc radix heap; heap ghép đôi (pairing heap) đơn giản và thường nhanh hơn Fibonacci Heap trong thực tế; với truy vấn nhiều lần trên cùng một mạng đường bộ dùng kỹ thuật tiền xử lý (như phân cấp co rút, contraction hierarchies) nhanh hơn nhiều bậc; với một cặp đỉnh dùng tìm kiếm hai chiều hoặc A*. (Đây là hướng mở rộng, chưa được thực nghiệm trong bài.)

**12. CSR là gì, vì sao không dùng ma trận kề?**
CSR (Compressed Sparse Row) lưu cung của mọi đỉnh trong 3 mảng liên tục (`offset`, `adj`, `w`), duyệt các đỉnh kề là đọc một đoạn mảng. Bộ nhớ ≈ 12 byte/cung + 8 byte/đỉnh (đồ thị toàn nước Mỹ: 843 MiB). Ma trận kề cần `n²` ô: với n ≈ 2,4·10⁷ là ~5,7·10¹⁴ ô, ngay cả 1 bit/ô cũng ~72 TB.

**13. Làm sao biết cài đặt đúng?**
Hai bộ kiểm thử tự chạy sau mỗi lần biên dịch (`core_tests` cho phần lõi, `graphtool selftest` cho bộ sinh đồ thị; vài giây): mỗi heap chạy 200 000 thao tác ngẫu nhiên × 5 seed × 2 kích thước đối chiếu với mô hình đơn giản; kịch bản dựng sẵn ép cắt dây chuyền; Dijkstra của cả ba heap phải trùng Dijkstra `O(n²)` trên ví dụ giáo trình và 300 đồ thị ngẫu nhiên; trong thực nghiệm, checksum khoảng cách của ba heap phải trùng ở mỗi lần chạy (0/3 500 lệch). Đã cố ý phá mã theo 8 cách và bộ kiểm thử đều phát hiện.

**14. Điểm yếu của thực nghiệm?**
Một máy, một trình biên dịch, một đợt chạy; nhiễu nền của hệ điều hành; bộ đếm luôn bật (như nhau cho cả ba heap); đồ thị dày thực tế khó có nên nhóm dày chỉ gồm dữ liệu tự tạo; các Fibonacci Heap cài thẳng theo sách (chưa có cải tiến thực tế).

**15. Kết luận để khuyến nghị?**
Mạng giao thông thật rất thưa → dùng Binary Heap (nhanh hơn 1,6–2,9 lần, đơn giản, 20 B/đỉnh). Chỉ cân nhắc Fibonacci Heap (nên dùng bản chỉ số 32 bit) khi biết dữ liệu có rất nhiều lần giảm khóa (đồ thị dày với trọng số có cấu trúc đặc biệt).
