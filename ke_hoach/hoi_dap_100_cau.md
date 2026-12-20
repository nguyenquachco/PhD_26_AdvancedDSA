# 116 câu hỏi hội đồng có thể hỏi (kèm trả lời, giải thích, câu nhớ nhanh)

Soạn từ chính nội dung đã làm: báo cáo (`report/main.pdf`), mã (`core/`, `benchmark/`, `tools/`, `gui/`), số liệu (`results/summary.csv`, `results/NHAN_XET.md`) và lý thuyết đã học trên lớp. **Mỗi thành viên cần tự đọc, hiểu và nói lại bằng lời của mình.** Mọi con số lấy từ số liệu thật của dự án; các câu về lý thuyết dựa trên giáo trình (CLRS, bài giảng Binary/Fibonacci Heap).

Cách đọc mỗi câu: **Trả lời** (nói ngay, 1–2 câu) → **Giải thích** (nếu hội đồng hỏi tiếp) → **Nhớ** (một câu để thuộc).

Mục lục: A. Bài toán và Dijkstra (1–10) · B. Hàng đợi ưu tiên và Binary Heap (11–20) · C. Fibonacci Heap (21–32) · D. Phân tích khấu hao (33–40) · E. So sánh lý thuyết và đồ thị đối kháng (41–48) · F. Cài đặt (49–58) · G. Dữ liệu (59–66) · H. Phương pháp thực nghiệm (67–74) · I. Kết quả (75–88) · J. Kết luận, ý nghĩa, mở rộng (89–100) · K. Kiến thức chương trình học liên quan: Binomial Heap, Prim, phân tích thuật toán (101–112) · L. Phần mềm và tổ chức mã nguồn (113–116).

**10 câu nên thuộc nhất:** 1, 5, 12, 22, 25, 33, 41, 45, 77, 96.

---

## A. Bài toán và thuật toán Dijkstra

**Câu 1. Bài toán của đề tài là gì?**
- *Trả lời:* So sánh Binary Heap và Fibonacci Heap làm hàng đợi ưu tiên trong Dijkstra, trên đồ thị có mật độ cạnh khác nhau.
- *Giải thích:* Dijkstra tìm đường ngắn nhất từ một nguồn; chi phí chính nằm ở hàng đợi ưu tiên. Lý thuyết nói Fibonacci Heap tốt hơn, ta kiểm tra xem thực tế có đúng không và khi nào.
- *Nhớ:* Lý thuyết nói FH thắng, thực tế đo thì sao?

**Câu 2. Đầu vào và đầu ra của bài toán?**
- *Trả lời:* Vào: đồ thị vô hướng liên thông, n đỉnh, m cạnh, trọng số d ≥ 0, một đỉnh nguồn s. Ra: khoảng cách ngắn nhất từ s đến mọi đỉnh (kèm các số đo hiệu năng).
- *Giải thích:* Số đo gồm thời gian, số lần Insert/ExtractMin/DecreaseKey, so sánh/ghép/cắt, bộ nhớ.
- *Nhớ:* Vào: đồ thị + nguồn. Ra: khoảng cách + số đo.

**Câu 3. Vì sao không vét cạn hay dùng cách đơn giản hơn?**
- *Trả lời:* Dijkstra bản mảng là O(n²): với n = 23,9 triệu thì khoảng 6,6 ngày; Dijkstra dùng heap rẻ hơn rất nhiều trên đồ thị thưa.
- *Giải thích:* Bellman–Ford O(n·m) còn chậm hơn nhưng chịu được trọng số âm. Đường bộ có m ≈ 1,2n nên heap thắng mảng áp đảo.
- *Nhớ:* Thưa thì dùng heap, dày thì mảng cũng được.

**Câu 4. Phát biểu ý tưởng Dijkstra?**
- *Trả lời:* Giữ khoảng cách tạm thời d[v]; lần lượt chọn đỉnh chưa chốt có d nhỏ nhất, chốt nó, rồi nới lỏng các cạnh đi ra.
- *Giải thích:* Hình dung vệt dầu loang đều từ nguồn: đỉnh nào gần hơn bị loang tới trước, nên khi chốt thì không cần xét lại.
- *Nhớ:* Chọn gần nhất, chốt, nới lỏng, lặp lại.

**Câu 5. Vì sao Dijkstra đúng? (chứng minh tóm tắt)**
- *Trả lời:* Hai ý: (1) d[v] luôn là độ dài một đường đi có thật nên d[v] ≥ δ(s,v) (Bổ đề cận trên); (2) nếu đỉnh u là đỉnh đầu tiên bị chốt sai thì dọc đường đi ngắn nhất thật tới u có một đỉnh y trong heap với d[y] đúng và d[y] ≤ d[u], mâu thuẫn với việc u được chọn.
- *Giải thích:* Bước (2) dùng trọng số không âm: đi tiếp từ y tới u không làm khoảng cách giảm.
- *Nhớ:* Đường thật không ngắn hơn đường ngắn nhất; trọng số ≥ 0 nên không ai chen ngang.

**Câu 6. Vì sao Dijkstra sai khi có cạnh âm?**
- *Trả lời:* Vì khi đã chốt một đỉnh thì không xét lại, nhưng cạnh âm có thể làm đường đi qua đỉnh khác ngắn hơn sau đó.
- *Giải thích:* Phản ví dụ: s→a nặng 1, s→b nặng 3, b→a nặng −5. Dijkstra chốt a với d = 1 trong khi đúng là −2.
- *Nhớ:* Cạnh âm phá giả thiết "chốt là xong".

**Câu 7. Độ phức tạp của Dijkstra theo từng loại hàng đợi?**
- *Trả lời:* Mảng: O(n²). Binary Heap: O((n+m) log n). Fibonacci Heap: O(m + n log n).
- *Giải thích:* Có n lần Insert/ExtractMin và tối đa m − n + 1 lần DecreaseKey, cộng O(m) duyệt cạnh. Chi phí tổng = n·T_ins + n·T_ext + (m−n+1)·T_dec + O(m).
- *Nhớ:* Mảng n², BH (n+m) log n, FH m + n log n.

**Câu 8. Dijkstra gọi hàng đợi ưu tiên bao nhiêu lần mỗi thao tác?**
- *Trả lời:* n lần Insert, n lần ExtractMin, và nhiều nhất m − (n − 1) lần DecreaseKey.
- *Giải thích:* Mỗi cạnh chỉ được nới lỏng tối đa một lần theo hướng đi ra từ đỉnh được chốt trước; cạnh của cây đường đi ngắn nhất ứng với lần Insert, nên số giảm khóa tối đa là m − (n − 1).
- *Nhớ:* n, n và tối đa m − n + 1.

**Câu 9. Dijkstra có tìm được cả đường đi, không chỉ khoảng cách?**
- *Trả lời:* Có, nhờ mảng cha π[v]: mỗi lần nới lỏng thành công đặt π[v] = u; lần ngược từ đích về nguồn.
- *Giải thích:* Các cạnh (π[v], v) tạo thành cây đường đi ngắn nhất.
- *Nhớ:* Ghi cha mỗi khi nới lỏng.

**Câu 10. Vì sao đề tài chọn heap chứ không phải thuật toán khác?**
- *Trả lời:* Vì đề bài yêu cầu so sánh hai cấu trúc hàng đợi ưu tiên; thuật toán cố định là Dijkstra để so sánh công bằng.
- *Giải thích:* Chỉ thay hàng đợi, giữ nguyên mọi thứ khác (đồ thị, nguồn, hàm Dijkstra, bộ đếm).
- *Nhớ:* Đổi một biến duy nhất: hàng đợi.

---

## B. Hàng đợi ưu tiên và Binary Heap

**Câu 11. Hàng đợi ưu tiên là gì, cần thao tác nào?**
- *Trả lời:* Tập các phần tử có khóa, cho lấy nhanh phần tử khóa nhỏ nhất. Cần Insert, ExtractMin, DecreaseKey.
- *Giải thích:* Trong Dijkstra phần tử là đỉnh, khóa là khoảng cách tạm thời.
- *Nhớ:* Thêm, lấy nhỏ nhất, giảm khóa.

**Câu 12. Binary Heap là gì? Vì sao thao tác là O(log n)?**
- *Trả lời:* Cây nhị phân gần đầy đủ lưu trong mảng, khóa cha ≤ khóa con. Cây cao ⌊log₂ n⌋ nên Insert, ExtractMin, DecreaseKey đều O(log n).
- *Giải thích:* Con của vị trí i ở 2i+1 và 2i+2, cha ở ⌊(i−1)/2⌋; mỗi thao tác chỉ đi dọc một đường từ lá lên gốc hoặc ngược lại.
- *Nhớ:* Cây đầy đủ cao log n, đi một đường là xong.

**Câu 13. Insert hoạt động thế nào?**
- *Trả lời:* Đặt phần tử vào cuối mảng rồi sift-up: đổi chỗ với cha đến khi khóa cha ≤ khóa con.
- *Giải thích:* Tối đa ⌊log₂ n⌋ lần đổi chỗ.
- *Nhớ:* Thêm cuối, đẩy lên.

**Câu 14. ExtractMin hoạt động thế nào?**
- *Trả lời:* Lấy gốc, đưa phần tử cuối lên gốc, rồi sift-down: đổi với con nhỏ hơn đến khi đúng thứ tự.
- *Giải thích:* Mỗi tầng cần 2 phép so sánh (hai con với nhau, rồi với nút đang xét), nên hằng số lớn hơn Insert.
- *Nhớ:* Lấy gốc, đưa cuối lên, đẩy xuống.

**Câu 15. DecreaseKey trong Binary Heap hoạt động thế nào? Vì sao cần mảng pos[]?**
- *Trả lời:* Giảm khóa tại vị trí của đỉnh rồi sift-up; pos[v] cho biết đỉnh v đang ở đâu trong mảng.
- *Giải thích:* Không có pos[] thì phải tìm đỉnh trong heap tốn O(n). Mỗi lần đổi chỗ phải cập nhật pos.
- *Nhớ:* pos[] là "địa chỉ" của đỉnh trong heap.

**Câu 16. DecreaseKey của Binary Heap tệ nhất tốn bao nhiêu và vì sao điều này quan trọng?**
- *Trả lời:* O(log n) nếu nút đi tận gốc. Vì Fibonacci Heap làm việc này trong O(1) khấu hao nên khác biệt xuất hiện khi có nhiều giảm khóa.
- *Giải thích:* m − n + 1 lần giảm khóa × log n = O(m log n) so với O(m).
- *Nhớ:* Giảm khóa là chỗ BH yếu, FH mạnh.

**Câu 17. Xây heap từ n phần tử tốn bao nhiêu?**
- *Trả lời:* O(n) nếu dùng build-heap (sift-down từ giữa xuống), O(n log n) nếu chèn từng phần tử.
- *Giải thích:* Phần lớn nút ở gần lá nên sift-down ngắn. Dự án chèn đỉnh khi gặp lần đầu nên không cần build-heap.
- *Nhớ:* Build-heap là O(n), không phải n log n.

**Câu 18. Binary Heap tốn bao nhiêu bộ nhớ trong dự án?**
- *Trả lời:* 20 byte mỗi đỉnh: phần tử 16 byte (khóa 64 bit + chỉ số đỉnh 32 bit, căn lề) cộng pos[] 4 byte.
- *Giải thích:* Đo thật ở mọi cấu hình đều đúng 20,0 B/đỉnh, không phụ thuộc số cạnh.
- *Nhớ:* 20 byte, cố định.

**Câu 19. Vì sao Binary Heap thường nhanh trong thực tế?**
- *Trả lời:* Dữ liệu nằm trong mảng liên tục (tận dụng bộ nhớ đệm), không cấp phát động, mỗi thao tác chỉ là vài phép so sánh và đổi chỗ.
- *Giải thích:* Hằng số ẩn trong O(log n) rất nhỏ; đo được khoảng 0,9 phép toán trên mỗi đơn vị (n+m) log n.
- *Nhớ:* Mảng liền, hằng số nhỏ.

**Câu 20. Hạn chế của Binary Heap?**
- *Trả lời:* DecreaseKey luôn O(log n) ở trường hợp xấu; không gộp (merge) hai heap nhanh được.
- *Giải thích:* Gộp hai Binary Heap phải làm lại O(n). Fibonacci Heap gộp O(1).
- *Nhớ:* Giảm khóa và gộp là điểm yếu.

---

## C. Fibonacci Heap

**Câu 21. Fibonacci Heap là gì?**
- *Trả lời:* Một rừng các cây thỏa tính chất min-heap, các gốc nối thành danh sách vòng hai chiều, có con trỏ min tới gốc nhỏ nhất.
- *Giải thích:* Mỗi nút có khóa, cha, một con bất kỳ, anh em trái/phải, bậc (số con) và dấu mark. Cây có thể có bao nhiêu con tùy ý, không giữ dáng cân bằng.
- *Nhớ:* Rừng min-heap, nối vòng, có con trỏ min.

**Câu 22. Nguyên lý "lười" của Fibonacci Heap là gì?**
- *Trả lời:* Hoãn việc dọn dẹp: Insert và DecreaseKey làm rất ít, việc gom cây dồn vào ExtractMin.
- *Giải thích:* Chi phí rẻ ở thao tác thường gặp (nhiều Insert, DecreaseKey), trả giá một lần khi ExtractMin. Đây chính là lý do dùng phân tích khấu hao.
- *Nhớ:* Lười dọn, dọn một lần khi lấy min.

**Câu 23. Insert của Fibonacci Heap làm gì?**
- *Trả lời:* Tạo cây một nút, thêm vào danh sách gốc, cập nhật min. O(1) trường hợp xấu nhất.
- *Giải thích:* Không so sánh hay ghép gì khác.
- *Nhớ:* Thêm vào danh sách gốc, xong.

**Câu 24. ExtractMin của Fibonacci Heap làm gì?**
- *Trả lời:* Lấy gốc min, đưa mọi con của nó lên danh sách gốc, rồi gom cây (consolidate) cho đến khi không còn hai gốc cùng bậc; tìm lại min.
- *Giải thích:* Gom cây dùng bảng A[d] lưu cây bậc d đã gặp; hai cây cùng bậc thì ghép: gốc lớn hơn thành con của gốc nhỏ hơn.
- *Nhớ:* Lấy min, đẩy con lên, gom cây cùng bậc.

**Câu 25. DecreaseKey của Fibonacci Heap làm gì và vì sao O(1)?**
- *Trả lời:* Giảm khóa; nếu nhỏ hơn cha thì cắt nút khỏi cha đưa lên danh sách gốc; nếu cha đã bị đánh dấu thì cắt luôn cha (cắt dây chuyền). Chi phí khấu hao O(1).
- *Giải thích:* Mỗi cắt thêm 1 cây vào danh sách gốc (thế năng +1) nhưng xóa một dấu (−2 cho mỗi dấu bị xóa), nên chuỗi cắt dây chuyền được "trả" bằng thế năng đã tích.
- *Nhớ:* Cắt lên gốc, cha đã mất con thì cắt luôn.

**Câu 26. Dấu mark dùng để làm gì? Không có nó thì sao?**
- *Trả lời:* Bảo đảm mỗi nút mất tối đa một con trước khi bị cắt; nhờ đó cây bậc k vẫn đủ lớn (≥ F(k+2) nút) và bậc tối đa O(log n).
- *Giải thích:* Nếu cho một nút mất nhiều con, cây thành "cái cột" cao ít nút, bậc không còn bị chặn bởi log n và ExtractMin mất khấu hao tốt.
- *Nhớ:* Mark = "đã mất một con rồi, lần sau cắt tôi".

**Câu 27. Cắt dây chuyền (cascading cut) là gì?**
- *Trả lời:* Khi cha y của nút bị cắt đã có dấu, cắt luôn y, rồi xét tiếp cha của y theo cùng quy tắc, lặp lên tới gốc hoặc nút chưa đánh dấu.
- *Giải thích:* Nút chưa đánh dấu thì chỉ được đánh dấu rồi dừng.
- *Nhớ:* Mất con lần hai thì bị cắt theo.

**Câu 28. Bậc tối đa của Fibonacci Heap là bao nhiêu và vì sao?**
- *Trả lời:* D(n) ≤ ⌊log_φ n⌋ với φ = (1+√5)/2 ≈ 1,618, tức O(log n).
- *Giải thích:* Cây có gốc bậc k có ít nhất F(k+2) ≥ φ^k nút, trong đó F là dãy Fibonacci. Nên n ≥ φ^k, suy ra k ≤ log_φ n ≈ 1,44 log₂ n.
- *Nhớ:* Cây bậc k ≥ Fibonacci(k+2) nút ⇒ bậc ≤ log_φ n.

**Câu 29. Vì sao con thứ i của nút có bậc ≥ i − 2?**
- *Trả lời:* Khi con thứ i được ghép vào, nút đã có i − 1 con nên hai nút cùng bậc i − 1; sau đó con này chỉ được mất tối đa một con, nên bậc ≥ i − 2.
- *Giải thích:* Đây là chỗ dấu mark phát huy tác dụng: "mất tối đa một con".
- *Nhớ:* Ghép khi cùng bậc, rồi chỉ mất được một con.

**Câu 30. Tên "Fibonacci" từ đâu?**
- *Trả lời:* Từ việc kích thước nhỏ nhất của cây bậc k lớn theo dãy số Fibonacci, dẫn tới cận log_φ n cho bậc.
- *Giải thích:* Gọi s_k là số nút ít nhất của cây bậc k; s_k ≥ 2 + Σ s_j nên s_k ≥ F(k+2).
- *Nhớ:* Dãy Fibonacci chặn dưới kích thước cây.

**Câu 31. Gộp hai Fibonacci Heap tốn bao nhiêu?**
- *Trả lời:* O(1): nối hai danh sách gốc vòng và chọn min mới.
- *Giải thích:* Binary Heap không làm được điều này (O(n)). Dijkstra không dùng gộp nên ưu thế này không xuất hiện trong đề tài.
- *Nhớ:* Gộp O(1), nhưng Dijkstra không cần.

**Câu 32. Vì sao Fibonacci Heap không phổ biến trong thực tế?**
- *Trả lời:* Cài đặt phức tạp, hằng số lớn, nhiều con trỏ làm trượt bộ nhớ đệm; lợi thế O(1) chỉ có ích khi có rất nhiều giảm khóa.
- *Giải thích:* Chính thực nghiệm của đề tài cho thấy trên đồ thị thưa FH chậm hơn BH 1,6–2,9 lần.
- *Nhớ:* Đẹp trên giấy, nặng trên máy.

---

## D. Phân tích khấu hao

**Câu 33. Phân tích khấu hao là gì? Khác gì phân tích trường hợp xấu nhất?**
- *Trả lời:* Tính chi phí trung bình mỗi thao tác trên cả một chuỗi thao tác xấu nhất, chứ không phải xác suất. Trường hợp xấu nhất xét từng thao tác riêng lẻ.
- *Giải thích:* Một thao tác có thể đắt nhưng nó dựa trên "tiền" đã tích từ các thao tác rẻ trước đó.
- *Nhớ:* Trung bình trên chuỗi thao tác, không dùng xác suất.

**Câu 34. Ba phương pháp phân tích khấu hao?**
- *Trả lời:* Tổng hợp (aggregate), kế toán (accounting), thế năng (potential).
- *Giải thích:* Dự án dùng phương pháp thế năng cho Fibonacci Heap.
- *Nhớ:* Tổng hợp, kế toán, thế năng.

**Câu 35. Hàm thế năng của Fibonacci Heap?**
- *Trả lời:* Φ(H) = t(H) + 2·m(H), với t là số cây trong danh sách gốc, m là số nút đang bị đánh dấu.
- *Giải thích:* Φ ≥ 0 và Φ ban đầu = 0, nên tổng chi phí khấu hao chặn trên tổng chi phí thực.
- *Nhớ:* Φ = số cây + 2 × số nút bị đánh dấu.

**Câu 36. Chi phí khấu hao của Insert?**
- *Trả lời:* O(1). Chi phí thực O(1), Φ tăng 1 (thêm một cây), nên khấu hao = O(1) + 1 = O(1).
- *Giải thích:* Không đánh dấu thêm nút nào.
- *Nhớ:* Thêm một cây, thế năng +1.

**Câu 37. Chứng minh DecreaseKey là O(1) khấu hao?**
- *Trả lời:* Giả sử có c lần cắt (một cắt đầu và c − 1 cắt dây chuyền). Chi phí thực O(c); số cây tăng c; số nút đánh dấu giảm tối đa c − 1 và tăng tối đa 1, nên ΔΦ ≤ c + 2(1 − (c − 1)) = 4 − c. Khấu hao = O(c) + 4 − c = O(1).
- *Giải thích:* Hệ số 2 của m đủ lớn để mỗi lần bỏ dấu "trả" cho một lần cắt.
- *Nhớ:* ΔΦ ≤ 4 − c: cắt càng nhiều càng được thế năng trả.

**Câu 38. Chi phí khấu hao của ExtractMin?**
- *Trả lời:* O(D(n)) = O(log n).
- *Giải thích:* Chi phí thực O(D(n) + t(H)) (đẩy con lên, gom cây). Sau gom, số cây ≤ D(n) + 1 nên thế năng giảm khoảng t(H) − D(n) − 1; phần t(H) bị triệt tiêu, còn lại O(D(n)).
- *Nhớ:* Gom cây "xả" thế năng đã tích từ Insert/cắt.

**Câu 39. Vì sao hệ số của m(H) là 2 chứ không phải 1?**
- *Trả lời:* Để mỗi lần bỏ dấu trả được hai việc: chi phí thực của một lần cắt và thế năng +1 do cây mới trong danh sách gốc.
- *Giải thích:* Nếu hệ số 1 thì ΔΦ ≤ 2 (không đủ khử c) khi cắt dây chuyền dài.
- *Nhớ:* 2 = một cho cắt, một cho cây mới.

**Câu 40. Khấu hao thì cái gì "đắt" trong Fibonacci Heap, có thể có thao tác đơn lẻ rất chậm không?**
- *Trả lời:* Có: một ExtractMin đơn lẻ có thể mất Θ(n) khi danh sách gốc dài, nhưng điều đó xảy ra sau nhiều thao tác Insert rẻ.
- *Giải thích:* Khấu hao đảm bảo tổng trên chuỗi, không đảm bảo thời gian từng thao tác (quan trọng với hệ thống thời gian thực).
- *Nhớ:* Trung bình tốt, từng lần có thể đắt.

---

## E. So sánh lý thuyết và đồ thị đối kháng

**Câu 41. Lý thuyết so sánh BH và FH trong Dijkstra thế nào?**
- *Trả lời:* BH: O((n+m) log n). FH: O(m + n log n). FH không bao giờ tệ hơn về bậc, và tốt hơn khi m ≫ n log n.
- *Giải thích:* Khi m lớn, BH có m·log n còn FH chỉ cần m. Nhưng chi phí thật phụ thuộc số lần giảm khóa xảy ra, không phải cận trên m − n + 1.
- *Nhớ:* FH bớt được chữ "log n" ở phần m.

**Câu 42. Vì sao hai cấu trúc có thể không khác nhau nhiều trên đồ thị ngẫu nhiên dày?**
- *Trả lời:* Vì số lần giảm khóa thực tế chỉ là một phần nhỏ của m (đo được 0,28% số cạnh ở bậc trung bình 4 000), nên phần log n ở DecreaseKey của Binary Heap ít bị "dùng tới".
- *Giải thích:* Nếu có k lần giảm khóa thì chi phí hàng đợi của BH là O((n + k) log n); với k nhỏ hơn nhiều so với m thì phần O(m) duyệt cạnh (giống nhau cho cả hai heap) át đi.
- *Nhớ:* Dày mà ít giảm khóa thì FH không có việc để thắng.

**Câu 43. Đồ thị đối kháng là gì? Dùng để làm gì?**
- *Trả lời:* Đồ thị đầy đủ được gán trọng số sao cho mọi cạnh dư đều gây một DecreaseKey, tức đúng m − (n − 1) lần, đỉnh được chốt theo thứ tự 1, 2, …, n.
- *Giải thích:* Tạo trường hợp thuận lợi nhất cho FH về mặt lý thuyết để kiểm tra lợi thế có thành thật không.
- *Nhớ:* Ép tối đa số lần giảm khóa.

**Câu 44. Công thức trọng số của đồ thị đối kháng và vì sao có n²?**
- *Trả lời:* Cạnh {i, i+1} nặng 1; cạnh {i, j} với j > i+1 nặng 2(n+1−i)n² + phần phụ (< n²). Thành phần 2(n+1−i)n² giảm 2n² mỗi khi i tăng 1.
- *Giải thích:* Vì phần chính giảm 2n² còn phần phụ nhỏ hơn n², nên đề xuất khoảng cách qua đỉnh i luôn nhỏ hơn qua i − 1: luôn có giảm khóa.
- *Nhớ:* Phần chính giảm nhiều hơn phần phụ dao động.

**Câu 45. Trình bày ý tưởng chứng minh đồ thị đối kháng đạt m − (n − 1) giảm khóa?**
- *Trả lời:* Ba ý: (1) đường ngắn nhất luôn là 1–2–…–n (cạnh dọc đường nặng 1, mọi cạnh khác nặng hơn cả đường); (2) mỗi lần chốt đỉnh mới thì mọi cạnh tới đỉnh chưa chốt đều cho khoảng cách nhỏ hơn đề xuất cũ nên luôn phải giảm khóa; (3) phần phụ có hai dạng (i lẻ/chẵn) làm đảo thứ tự cha–con trong heap nên Binary Heap phải sift-up nhiều tầng, tốn kém.
- *Giải thích:* Kiểm chứng bằng đo: 2 700/2 700 dòng đo đúng bằng m − (n − 1).
- *Nhớ:* Đường 1–2–…–n, luôn giảm khóa, đảo thứ tự nên đắt.

**Câu 46. Phần phụ có hai dạng (i lẻ, i chẵn) để làm gì?**
- *Trả lời:* Đảo thứ tự các khóa trong heap giữa hai bước liên tiếp, để nút vừa giảm khóa thường phải đi lên nhiều tầng trong Binary Heap.
- *Giải thích:* Không đảo thì nút giảm khóa có thể chỉ phải lên 1–2 tầng, BH không bị thiệt nhiều.
- *Nhớ:* Chủ ý làm khó Binary Heap.

**Câu 47. Biến thể dạng dải (band) là gì?**
- *Trả lời:* Chỉ giữ cạnh {i, j} với j − i ≤ k, để dùng n lớn (100 000) mà số cạnh vẫn ≤ 10^8; vẫn đạt đúng m − (n − 1) giảm khóa.
- *Giải thích:* k nhỏ nghĩa là đồ thị thưa hơn: bậc trung bình khoảng 2k.
- *Nhớ:* Dải rộng k: thưa dần khi k nhỏ.

**Câu 48. Kết quả đối kháng cho thấy điều gì?**
- *Trả lời:* FH nhanh hơn BH 1,6–1,8 lần trên đồ thị đầy đủ; dạng dải thì điểm giao nằm giữa k = 10 và k = 100.
- *Giải thích:* Lợi thế lý thuyết chỉ thành lợi thế thực khi có rất nhiều giảm khóa và đồ thị đủ lớn/đủ dày.
- *Nhớ:* Có nhiều giảm khóa thì FH thắng thật.

---

## F. Cài đặt

**Câu 49. Cấu trúc mã nguồn tổ chức thế nào?**
- *Trả lời:* Bốn phần. `core/` là phần lõi của môn học: `common`, `graph` (CSR), `data_structures/` (mỗi heap một tệp: `binary_heap`, `fib_heap`, `fib_heap_pool`), `algorithms/dijkstra`, chương trình đo `benchmark/benchmark.c`, kiểm thử `tests/core_tests.c`. Ba phần còn lại: `benchmark/` (Python chạy và tổng hợp thực nghiệm), `tools/` (đọc/ghi tệp, sinh đồ thị, chuẩn hóa dữ liệu), `gui/` (giao diện).
- *Giải thích:* Khoảng 4 320 dòng C (27 tệp), riêng `core/` 2 610 dòng (15 tệp); khoảng 4 750 dòng Python. Chú thích tiếng Việt: mỗi hàm có khối mô tả, thân hàm theo "Bước 1, 2, …", chỗ quan trọng ghi "TẠI SAO".
- *Nhớ:* Lõi riêng, mỗi cấu trúc một tệp, dễ đọc.

**Câu 50. Vì sao chọn C và không dùng thư viện có sẵn?**
- *Trả lời:* C cho kiểm soát bố cục bộ nhớ chính xác, đo thời gian và bộ nhớ đúng cấu trúc; không có chi phí ẩn của thư viện mẫu hay bộ gom rác.
- *Giải thích:* Cũng để nhóm giải thích được từng dòng và không phụ thuộc thư viện ngoài.
- *Nhớ:* Tự viết để hiểu và để đo cho đúng.

**Câu 51. Vì sao Dijkstra "chèn khi gặp lần đầu" thay vì chèn sẵn n đỉnh với khóa ∞?**
- *Trả lời:* Heap nhỏ hơn (chỉ chứa biên), và mỗi lần nới lỏng thành công rõ ràng là Insert hoặc DecreaseKey nên đếm được.
- *Giải thích:* Chèn sẵn cho cùng đáp số nhưng mọi nới lỏng đều là DecreaseKey và heap luôn có n phần tử.
- *Nhớ:* Chỉ giữ biên trong heap.

**Câu 52. CSR là gì? Vì sao không dùng ma trận kề?**
- *Trả lời:* CSR lưu cạnh của mọi đỉnh trong 3 mảng liên tục (offset, adj, w). Ma trận kề cần n² ô: với n ≈ 2,4·10⁷ thì cỡ 72 TB dù 1 bit/ô.
- *Giải thích:* CSR tốn khoảng 12 byte mỗi cung cộng 8 byte mỗi đỉnh (đồ thị toàn nước Mỹ: 843 MiB) và duyệt cạnh là đọc một đoạn mảng liền.
- *Nhớ:* CSR: liền, gọn, nhanh.

**Câu 53. Hai bản Fibonacci Heap (FH và FHP) khác nhau thế nào?**
- *Trả lời:* FH cấp phát từng nút 48 byte nối bằng con trỏ; FHP dùng mảng nút nối bằng chỉ số int32, 32 byte mỗi nút.
- *Giải thích:* FHP mong nhỏ hơn và liền hơn nên nhanh hơn, nhưng phải giữ chỗ cho n nút kể cả khi heap nhỏ.
- *Nhớ:* FH con trỏ, FHP chỉ số 32 bit.

**Câu 54. Bộ nhớ của hai bản Fibonacci Heap?**
- *Trả lời:* FHP luôn 36 B/đỉnh. FH tốn khoảng 16n + 48L (L là số nút đang sống): 16 B/đỉnh trên đường bộ, tới 64 B/đỉnh trên đồ thị dày hoặc đối kháng.
- *Giải thích:* Trên đường bộ, heap Dijkstra chỉ chứa vài nghìn đỉnh "biên" (≈ 4 300 trên 23,9 triệu đỉnh) nên FH tốn ít hơn cả BH.
- *Nhớ:* FH theo số nút sống, FHP theo n.

**Câu 55. Bộ đếm thao tác gồm những gì, đếm để làm gì?**
- *Trả lời:* so sánh, đổi chỗ, ghép, cắt, cắt dây chuyền; tổng gọi là ops = compare + move + link + cut + cascade.
- *Giải thích:* Đếm số phép toán tách ảnh hưởng của thuật toán khỏi ảnh hưởng phần cứng; dùng để tính hằng số C_ops và kiểm chứng độ phức tạp.
- *Nhớ:* Đếm phép toán để kiểm lý thuyết, đếm thời gian để kiểm thực tế.

**Câu 56. Làm sao biết cài đặt đúng?**
- *Trả lời:* Hai bộ kiểm thử tự chạy sau mỗi lần biên dịch: `core_tests` (phần lõi) và `graphtool selftest` (bộ sinh đồ thị). Mỗi heap chạy 200 000 thao tác ngẫu nhiên × 5 seed × 2 kích thước đối chiếu với mô hình đơn giản; Dijkstra của ba heap phải trùng Dijkstra O(n²) trên ví dụ giáo trình và 300 đồ thị ngẫu nhiên.
- *Giải thích:* Trong thực nghiệm, checksum khoảng cách của ba heap trùng nhau ở mọi lần chạy (0/3 500 lệch); đã cố ý phá mã theo 8 cách và bộ kiểm thử đều phát hiện.
- *Nhớ:* Đối chiếu mô hình, ba heap phải cho cùng đáp số.

**Câu 57. Làm sao đo bộ nhớ?**
- *Trả lời:* Heap tự tính số byte của mình: BH và FHP cấp phát mảng cố định theo n (20 và 36 B/đỉnh); FH ghi lại số nút sống lớn nhất cùng lúc (mức đỉnh) nhân 48 byte, cộng hai mảng con trỏ (16 B/đỉnh). Đồ thị và tiến trình đo riêng.
- *Giải thích:* Con số của FH chưa tính ~16 byte quản lý của malloc mỗi nút.
- *Nhớ:* Tự đếm byte, ghi mức đỉnh.

**Câu 58. Biên dịch và chạy ra sao, có cần cài gì?**
- *Trả lời:* `build.bat` (gcc `-O2 -std=c11 -Wall -Wextra -static`, không cảnh báo); Python chỉ dùng thư viện chuẩn (Tkinter, csv, json, subprocess).
- *Giải thích:* Không `-march=native` để chạy được trên máy khác. `build.bat` tạo bốn tệp dựng sẵn trong `bin/`: `core_tests`, `graphtool`, `benchmark`, `trace`, rồi tự chạy hai bộ kiểm thử.
- *Nhớ:* Chỉ cần gcc (hoặc exe dựng sẵn) và Python chuẩn.

---

## G. Dữ liệu

**Câu 59. Dữ liệu lấy từ đâu?**
- *Trả lời:* Ba nhóm: đồ thị ngẫu nhiên tự sinh, đồ thị đối kháng, và dữ liệu thực: 8 mạng đường bộ nước Mỹ của 9th DIMACS Challenge (từ TIGER/Line) cùng mạng đường bay OpenFlights.
- *Giải thích:* Trang gốc DIMACS không còn nên tệp lấy từ bản lưu Internet Archive.
- *Nhớ:* Ngẫu nhiên, đối kháng, thực.

**Câu 60. Vì sao chọn dữ liệu có trọng số?**
- *Trả lời:* Đường phố không có độ dài đoạn đường thì không phản ánh bài toán đường đi ngắn nhất thật; dữ liệu DIMACS có trọng số là độ dài thật (đơn vị 0,1 m).
- *Giải thích:* Dijkstra dùng trọng số; đồ thị chỉ có cấu trúc không đủ ý nghĩa.
- *Nhớ:* Đường đi ngắn nhất cần độ dài thật.

**Câu 61. Định dạng tệp đồ thị chuẩn?**
- *Trả lời:* Dòng đầu "n m"; m dòng "u v d" (đỉnh từ 0); n dòng "i tên x y" (tọa độ nếu có).
- *Giải thích:* Mọi nguồn dữ liệu được quy về một định dạng nên mã đọc chỉ có một.
- *Nhớ:* n m / u v d / i tên x y.

**Câu 62. Bước làm sạch dữ liệu thực gồm gì?**
- *Trả lời:* Năm bước: bỏ đỉnh tọa độ hỏng; bỏ khuyên; gộp cung ngược chiều/trùng thành cạnh vô hướng (giữ trọng số nhỏ nhất); sửa trọng số ngắn hơn khoảng cách chim bay; giữ thành phần liên thông lớn nhất.
- *Giải thích:* DIMACS rất sạch (không lỗi ở bước 1, 2, 4); OpenFlights có 7 thành phần liên thông, ta giữ thành phần 3 188 sân bay.
- *Nhớ:* Lọc hỏng, bỏ khuyên, gộp, sửa, giữ thành phần lớn.

**Câu 63. Vì sao giữ trọng số nhỏ nhất khi gộp cạnh song song?**
- *Trả lời:* Đường ngắn nhất chỉ bao giờ dùng cạnh nhẹ nhất giữa hai đỉnh.
- *Giải thích:* Giữ cạnh nặng hơn không thay đổi đáp án nhưng làm đồ thị thừa cạnh.
- *Nhớ:* Giữ cạnh ngắn nhất.

**Câu 64. Vì sao chỉ giữ thành phần liên thông lớn nhất?**
- *Trả lời:* Để mọi đỉnh nguồn đến được mọi đỉnh, các lần chạy có cùng số đỉnh đạt tới và so sánh được với nhau.
- *Giải thích:* Đồ thị không liên thông thì khoảng cách tới đỉnh khác thành phần là vô hạn.
- *Nhớ:* Liên thông để so sánh công bằng.

**Câu 65. Đồ thị ngẫu nhiên "mô phỏng thực tế" sinh thế nào?**
- *Trả lời:* Hàm `gen_geo` đặt N điểm ngẫu nhiên trong một hình vuông rồi nối các điểm theo khoảng cách (trọng số là khoảng cách Euclid), đảm bảo liên thông bằng Union-Find; điều khiển được số đỉnh và bậc trung bình (4 đến 4 000).
- *Giải thích:* Gồm 7 bước (xem Chương 1 báo cáo). Mỗi lần chạy sinh lại đồ thị mới để trung bình không phụ thuộc một đồ thị cụ thể.
- *Nhớ:* Điều khiển n và bậc, sinh lại mỗi lần.

**Câu 66. Vì sao nhóm đồ thị dày chỉ gồm dữ liệu tự tạo?**
- *Trả lời:* Đồ thị thực rất dày hầu như không có sẵn công khai (mạng thật thường thưa).
- *Giải thích:* Đây là hạn chế đã nêu: kết luận về đồ thị dày dựa trên dữ liệu sinh.
- *Nhớ:* Dày thật khó có, đành tự sinh.

---

## H. Phương pháp thực nghiệm

**Câu 67. Điều kiện thực nghiệm?**
- *Trả lời:* Intel Core i7-12700H, 15,7 GB RAM, Windows 11; gcc 15.2.0 với `-O2 -std=c11 -static`; một luồng, seed 2026; 35 cấu hình × 3 heap × 100 lần = 10 500 lượt, khoảng 3 giờ 15 phút.
- *Giải thích:* Máy cắm sạc, không chạy ứng dụng nặng khác (nhưng vẫn có tiến trình nền).
- *Nhớ:* 35 × 3 × 100.

**Câu 68. Vì sao phải chạy từ 100 lần?**
- *Trả lời:* Để lấy trung bình và đo độ dao động (nhiễu hệ điều hành; với đồ thị ngẫu nhiên còn do mỗi lần sinh đồ thị khác).
- *Giải thích:* Đề bài yêu cầu ≥ 100 lần; nhờ vậy CI95 tối đa chỉ khoảng 4% giá trị trung bình.
- *Nhớ:* 100 lần để trung bình ổn định.

**Câu 69. CI95 là gì?**
- *Trả lời:* Khoảng tin cậy 95% của giá trị trung bình, CI95 = 1,96·σ/√N: giá trị trung bình thật nằm trong đó với xác suất khoảng 95%.
- *Giải thích:* Khác biệt giữa hai heap lớn hơn CI95 nhiều (hầu hết lớn hơn 10%) nên đáng tin.
- *Nhớ:* ±1,96 σ/√N.

**Câu 70. "Chạy ghép cặp" nghĩa là gì và vì sao?**
- *Trả lời:* Mỗi lần chạy cả ba heap trên cùng đồ thị và cùng đỉnh nguồn, thứ tự xoay vòng giữa các lần.
- *Giải thích:* Loại bỏ khác biệt do đồ thị và thứ tự (cache nóng/lạnh), nên phần chênh chỉ do cấu trúc heap.
- *Nhớ:* Cùng đề bài, đổi thứ tự thi.

**Câu 71. Vì sao đếm cả số phép toán, không chỉ thời gian?**
- *Trả lời:* Thời gian bị ảnh hưởng bởi phần cứng (cache, cấp phát), còn số phép toán phản ánh thuật toán.
- *Giải thích:* Nhờ đó ta thấy trên đường bộ FH làm ít phép toán hơn BH nhưng vẫn chậm hơn.
- *Nhớ:* Phép toán = thuật toán; thời gian = thuật toán + máy.

**Câu 72. Hằng số C_ops, C_time tính thế nào?**
- *Trả lời:* C_ops = ops / ((n+m) log₂ n) cho BH hoặc ops / (m + n log₂ n) cho FH; C_time là thời gian (ns) chia cùng mô hình.
- *Giải thích:* Nếu độ phức tạp đúng thì C gần như không đổi khi n tăng.
- *Nhớ:* C đo "hằng số ẩn" trong Big-O.

**Câu 73. Có điểm yếu gì trong phép đo?**
- *Trả lời:* Một máy, một trình biên dịch, một đợt chạy; có nhiễu nền (antivirus, Task Manager); bộ đếm luôn bật; đồ thị thực chỉ 100 nguồn ngẫu nhiên.
- *Giải thích:* Vì vậy kết luận về tỉ lệ nên hiểu là "trên máy này"; số liệu không bị loại bỏ hay hiệu chỉnh.
- *Nhớ:* Nêu hạn chế trước khi hội đồng hỏi.

**Câu 74. Độ lệch chuẩn có nhỏ không?**
- *Trả lời:* Phần lớn dưới 10% trung bình; ngoại lệ tới ~20% ở cấu hình chạy rất ngắn (dưới 100 ms) hoặc đồ thị sinh lại mỗi lần.
- *Giải thích:* Nhờ 100 lần, CI95 vẫn ≤ 4% nên không ảnh hưởng kết luận.
- *Nhớ:* Ngắn thì nhiễu, nhưng 100 lần cứu được.

---

## I. Kết quả

**Câu 75. Kết quả trên đồ thị ngẫu nhiên thưa tăng dần số đỉnh (50 nghìn → 2 triệu)?**
- *Trả lời:* BH nhanh hơn FH 2,35 → 1,64 lần: chênh lệch thu hẹp khi n lớn.
- *Giải thích:* Hằng số ẩn lớn của FH được bù dần khi n lớn; nhưng với bậc 4 thì ít giảm khóa nên FH chưa đủ để vượt.
- *Nhớ:* BH nhanh hơn, khoảng cách thu hẹp.

**Câu 76. Kết quả khi tăng mật độ cạnh?**
- *Trả lời:* FH/BH giảm từ 2,38 xuống 1,03 (50 nghìn đỉnh, bậc 4 → 4 000) và từ 2,16 xuống 1,20 (200 nghìn đỉnh, bậc 4 → 1 000).
- *Giải thích:* Đồ thị càng dày thì phần O(m) duyệt cạnh càng át, hai heap gần nhau; trong phạm vi tới 10^8 cạnh FH chưa vượt.
- *Nhớ:* Dày thì ngang nhau, chưa ai vượt.

**Câu 77. Kết luận chính của đề tài?**
- *Trả lời:* Thưa/đường bộ: dùng Binary Heap (nhanh hơn 1,6–2,9 lần). Dày ngẫu nhiên: hai heap gần nhau. Đối kháng (rất nhiều giảm khóa): Fibonacci Heap thắng 1,6–1,8 lần.
- *Giải thích:* Lợi thế O(1) của FH chỉ có ích khi số giảm khóa đủ lớn.
- *Nhớ:* Thưa BH, dày hòa, đối kháng FH.

**Câu 78. Bao nhiêu phần trăm số cạnh gây ra giảm khóa trong các thực nghiệm?**
- *Trả lời:* Giảm dần khi đồ thị dày hơn: đồ thị ngẫu nhiên 26,0% (bậc 4), 9,7% (bậc 64), 1,1% (bậc 1 024), 0,28% (bậc 4 000); đường bộ 5,9–9,5%; OpenFlights 8,2%; đồ thị đối kháng gần 100%.
- *Giải thích:* Đây là số đo trực tiếp (bộ đếm n_decrease chia m). Số này càng nhỏ thì ưu thế O(1) của Fibonacci Heap càng ít được dùng, giải thích vì sao FH chỉ thắng ở đồ thị đối kháng.
- *Nhớ:* Ít giảm khóa thì FH không có việc để thắng; đối kháng thì ép gần 100%.

**Câu 79. Trên đường bộ thật kết quả thế nào?**
- *Trả lời:* BH nhanh hơn FH 1,9–2,9 lần trên 8 bộ (264 nghìn – 23,9 triệu đỉnh) và 2,4 lần trên OpenFlights.
- *Giải thích:* Chênh lệch giảm khi n lớn (2,90 ở New York còn 1,85–2,20 ở miền Trung và toàn nước Mỹ).
- *Nhớ:* Đường bộ thưa: BH thắng, càng lớn càng sát.

**Câu 80. Phát hiện thú vị trên đường bộ?**
- *Trả lời:* FH làm ít phép toán hơn BH (BH/FH = 1,19–1,22 lần) nhưng vẫn chậm hơn 1,9–2,9 lần.
- *Giải thích:* Mỗi phép toán của FH đắt hơn: nhảy con trỏ, trượt bộ nhớ đệm, cấp phát nút.
- *Nhớ:* Ít phép toán chưa chắc nhanh hơn.

**Câu 81. Vì sao FH chậm hơn dù lý thuyết tốt hơn trên đồ thị thưa?**
- *Trả lời:* Ba lý do: hằng số ẩn lớn, truy cập bộ nhớ rải rác (cache miss), và số lần giảm khóa thực tế nhỏ nên ưu thế O(1) ít được dùng.
- *Giải thích:* Trên đường bộ chỉ 6–9% số cạnh gây giảm khóa.
- *Nhớ:* Hằng số lớn, cache kém, ít giảm khóa.

**Câu 82. Hằng số C_ops có ổn định theo n?**
- *Trả lời:* Có: BH 0,86 → 0,91; FH và FHP 1,76 → 1,85 khi n tăng 40 lần (dao động chỉ 5–6%).
- *Giải thích:* Xác nhận độ phức tạp O((n+m) log n) và O(m + n log n) về số phép toán; hằng số ẩn khoảng 0,9 và 1,8.
- *Nhớ:* Số phép toán đúng mô hình.

**Câu 83. Còn C_time có ổn định không?**
- *Trả lời:* Không: BH tăng 3,40 → 9,51 ns (×2,8), FH 21,2 → 42,6 ns (×2,0) khi n tăng 40 lần.
- *Giải thích:* Thời gian tăng nhanh hơn số phép toán do hiệu ứng bộ nhớ đệm: mỗi phép toán ngày càng đắt khi dữ liệu vượt kích thước cache.
- *Nhớ:* Phép toán ổn định, thời gian thì không.

**Câu 84. Hồi quy tuyến tính T ≈ a·f + b cho kết quả gì?**
- *Trả lời:* Nhóm E2: a = 9,72 (BH), 43,4 (FH), 38,0 (FHP) ns/đơn vị, R² ≥ 0,994; đường bộ: a = 3,61 / 15,8 / 17,1 ns/đơn vị, R² = 0,95–0,99.
- *Giải thích:* Hệ số chặn b âm vì đường thẳng cố khớp một đường cong cong lên; không nên diễn giải b là "overhead".
- *Nhớ:* Hệ số a: giá nhân của mỗi heap; b đừng diễn giải.

**Câu 85. So FHP với FH?**
- *Trả lời:* Không bên nào hơn hẳn. FHP nhanh hơn 3–22% trên đồ thị lớn/dày, nhưng chậm hơn 2–8% trên đường bộ; đồ thị nhỏ thì ngang nhau.
- *Giải thích:* Nút nhỏ hơn một phần ba (32 so với 48 byte) giúp trên đồ thị dày; nhưng trên đồ thị thưa FHP tốn nhiều bộ nhớ heap hơn (36 so với 16 B/đỉnh) vì giữ chỗ cho n nút.
- *Nhớ:* FHP hơn khi dày, thua khi thưa.

**Câu 86. Bộ nhớ của ba heap?**
- *Trả lời:* BH 20, FHP 36, FH từ 16 (đường bộ) đến 64 (dày/đối kháng) byte mỗi đỉnh.
- *Giải thích:* Dự đoán ban đầu 56–72 B/đỉnh cho FH chỉ đúng khi heap chứa gần hết đỉnh.
- *Nhớ:* BH 20, FHP 36, FH tùy số nút sống.

**Câu 87. Các giả thuyết ban đầu đúng đến đâu?**
- *Trả lời:* H2 (dày: hai heap gần nhau) và H3 (đối kháng: FH thắng) xác nhận; H1 (thưa: BH nhanh) và H4 (FHP nhanh hơn) xác nhận một phần; H5 đúng cho số phép toán, không đúng cho thời gian.
- *Giải thích:* H1 sai ở chỗ FHP không nằm giữa FH và BH như dự kiến; H4 sai trên đường bộ.
- *Nhớ:* 2 đúng, 2 một phần, 1 nửa đúng nửa sai.

**Câu 88. Vì sao có kết quả chưa như dự đoán (kết quả "xấu")?**
- *Trả lời:* Dự đoán ban đầu thiếu hiệu ứng bộ nhớ đệm và đặc thù đường bộ (heap rất nhỏ, ít giảm khóa); thực nghiệm sửa lại nhận định đó.
- *Giải thích:* Đó là giá trị của thực nghiệm: phát hiện lý thuyết (cận tiệm cận) chưa đủ để chọn cấu trúc.
- *Nhớ:* Tiệm cận không bằng đo thật.

---

## J. Kết luận, ý nghĩa, mở rộng

**Câu 89. Nên chọn heap nào cho mạng giao thông thật?**
- *Trả lời:* Binary Heap: nhanh hơn 1,6–2,9 lần, đơn giản, chỉ 20 byte mỗi đỉnh.
- *Giải thích:* Mạng đường bộ rất thưa (bậc trung bình 2,4–2,8), ít giảm khóa.
- *Nhớ:* Thật thưa, dùng nhị phân.

**Câu 90. Khi nào nên cân nhắc Fibonacci Heap?**
- *Trả lời:* Khi biết dữ liệu có rất nhiều giảm khóa (đồ thị dày với trọng số có cấu trúc đặc biệt) và đủ lớn; nên dùng bản chỉ số 32 bit.
- *Giải thích:* Bản chỉ số nhanh hơn 3–22% trên đồ thị lớn/dày.
- *Nhớ:* Nhiều giảm khóa mới đáng.

**Câu 91. Ý nghĩa học thuật của bài tập?**
- *Trả lời:* Kiểm chứng bằng số liệu khoảng cách giữa phân tích lý thuyết (tiệm cận) và hiệu năng thực tế, kể cả lý do (hằng số ẩn, bộ nhớ đệm).
- *Giải thích:* Minh họa vì sao cần cả lý thuyết lẫn thực nghiệm.
- *Nhớ:* Lý thuyết cho hướng đi, thực nghiệm cho đáp số.

**Câu 92. Ý nghĩa thực tiễn?**
- *Trả lời:* Gợi ý lựa chọn cấu trúc dữ liệu theo loại đồ thị trong các hệ thống định tuyến, bản đồ.
- *Giải thích:* Với đa số mạng thật (thưa) thì cấu trúc đơn giản đã tối ưu.
- *Nhớ:* Chọn theo dữ liệu, đừng chọn theo tên.

**Câu 93. Hạn chế của đề tài?**
- *Trả lời:* Một máy, một trình biên dịch, một đợt chạy; đồ thị dày chỉ là dữ liệu tự sinh; các Fibonacci Heap cài thẳng theo sách (chưa có cải tiến thực tế).
- *Giải thích:* Nêu rõ giúp người đọc biết phạm vi kết luận.
- *Nhớ:* Kết luận đúng "trên máy này, với bộ dữ liệu này".

**Câu 94. Có cách nào nhanh hơn cả hai heap?**
- *Trả lời:* Có, tùy bài toán: Dial hoặc radix heap (trọng số nguyên nhỏ), pairing heap (đơn giản, thường nhanh hơn FH), A*/tìm kiếm hai chiều (một cặp đỉnh), contraction hierarchies (truy vấn nhiều lần trên cùng mạng).
- *Giải thích:* Đây là hướng mở rộng, chưa thực nghiệm trong bài.
- *Nhớ:* Còn Dial, radix, pairing, A*, CH.

**Câu 95. Làm sao mở rộng đề tài?**
- *Trả lời:* Thêm pairing heap và d-ary heap, chạy trên máy/trình biên dịch khác, thêm dữ liệu thực dày, dùng bộ đếm phần cứng (cache miss).
- *Giải thích:* d-ary heap với d ≈ m/n cho O(m log_{m/n} n), một đối thủ mạnh.
- *Nhớ:* Thêm heap, thêm máy, thêm dữ liệu.

**Câu 96. Tóm tắt toàn bộ đề tài trong ba câu?**
- *Trả lời:* Ta so sánh Binary Heap và Fibonacci Heap trong Dijkstra trên đồ thị ngẫu nhiên, đối kháng và đường bộ thật, 35 cấu hình × 100 lần. Lý thuyết nói FH tốt hơn nhưng trên đồ thị thưa BH nhanh hơn 1,6–2,9 lần vì hằng số và bộ nhớ đệm. FH chỉ thắng (1,6–1,8 lần) khi có rất nhiều giảm khóa như đồ thị đối kháng.
- *Giải thích:* Đây là câu mở đầu/kết đầy đủ.
- *Nhớ:* Thưa BH, đối kháng FH, vì giảm khóa và cache.

**Câu 97. Phần giao diện và giao tiếp C–Python hoạt động thế nào?**
- *Trả lời:* Giao diện Tkinter chạy các chương trình C (`trace`, `benchmark`, `graphtool`) như tiến trình con và đọc từng dòng đầu ra có tiền tố (LOG, PROGRESS, GRAPH, RUN, DONE, ERROR); `trace --detail 1` xuất toàn bộ sự kiện và ảnh chụp heap dạng JSON để Tab 1 phát lại từng bước lớn (bước Dijkstra) và bước nhỏ (thao tác bên trong heap).
- *Giải thích:* Giao diện không cài lại thuật toán nên minh họa từng bước chính là mã C đã kiểm thử; phần này do AI thực hiện, nhóm đã đọc và giải thích được.
- *Nhớ:* Giao diện là vỏ, mã C là lõi.

**Câu 98. Phần việc của AI và của nhóm?**
- *Trả lời:* AI thực hiện giao diện đồ họa và giao tiếp C–Python; bốn thành viên chia cài đặt cấu trúc dữ liệu/thuật toán, chạy và khảo sát kết quả, tổng hợp báo cáo.
- *Giải thích:* Mọi thành viên phải tự giải thích được mã lõi (nguyên tắc "dễ bảo vệ").
- *Nhớ:* AI làm vỏ, nhóm làm lõi và phân tích.

**Câu 99. Kết quả có tái lập được không?**
- *Trả lời:* Có: mã nguồn, dữ liệu chuẩn hóa, seed cố định (2026), lệnh chạy lại toàn bộ (`benchmark/run_experiments.py`) và tổng hợp (`benchmark/aggregate.py`) đều đi kèm.
- *Giải thích:* Dữ liệu thực tải lại bằng `tools/prepare_real_data.py`. Môi trường đã dùng được ghi trong `results/environment.json`.
- *Nhớ:* Seed cố định, lệnh có sẵn.

**Câu 100. Nếu làm lại, các em sẽ đổi điều gì?**
- *Trả lời:* Chạy trên nhiều máy và trình biên dịch, thêm pairing heap và d-ary heap, và cố tìm dữ liệu thực dày để kiểm chứng nhóm đồ thị dày.
- *Giải thích:* Vì kết luận hiện giới hạn bởi một máy và một đợt chạy.
- *Nhớ:* Thêm máy, thêm heap, thêm dữ liệu dày.

---

## K. Kiến thức chương trình học liên quan (Binomial Heap, Prim, phân tích thuật toán)

**Câu 101. Ký hiệu O, Ω, Θ nghĩa là gì? Vì sao O "giấu" hằng số lại quan trọng trong đề tài?**
- *Trả lời:* f = O(g): f bị chặn trên bởi g nhân hằng số; Ω: chặn dưới; Θ: chặn cả hai phía. Hằng số bị bỏ qua nên hai thuật toán cùng O vẫn có thể chênh nhau nhiều.
- *Giải thích:* Đề tài đo đúng hằng số ẩn này: Binary Heap khoảng 0,9 phép toán mỗi đơn vị (n+m) log n, Fibonacci Heap khoảng 1,8; về thời gian chênh còn lớn hơn do bộ nhớ đệm.
- *Nhớ:* Big-O nói về tốc độ tăng, không nói về hằng số.

**Câu 102. Binomial Heap là gì? Cây nhị thức B_k có tính chất gì?**
- *Trả lời:* Binomial Heap là tập các cây nhị thức thỏa tính chất min-heap, có tối đa một cây mỗi bậc. Cây B_k có 2^k nút, chiều cao k, gốc có k con là B_0, B_1, …, B_{k−1}.
- *Giải thích:* Số cây tương ứng với số bit 1 trong biểu diễn nhị phân của n, nên có tối đa ⌊log₂ n⌋ + 1 cây.
- *Nhớ:* B_k = hai cây B_{k−1} ghép nhau; heap = biểu diễn nhị phân của n.

**Câu 103. Độ phức tạp các thao tác của Binomial Heap?**
- *Trả lời:* Insert, ExtractMin, DecreaseKey, Union đều O(log n) trường hợp xấu nhất; tìm min O(log n) (hoặc O(1) nếu giữ con trỏ).
- *Giải thích:* Union giống phép cộng hai số nhị phân (ghép hai cây cùng bậc, có "nhớ"). ExtractMin: bỏ gốc nhỏ nhất, các con của nó tạo thành một Binomial Heap, rồi Union.
- *Nhớ:* Binomial: mọi thứ O(log n), Union cũng vậy.

**Câu 104. So sánh ba cấu trúc Binary, Binomial, Fibonacci Heap?**
- *Trả lời:* Insert: O(log n) / O(log n) / O(1). ExtractMin: O(log n) cả ba (FH khấu hao). DecreaseKey: O(log n) / O(log n) / O(1) khấu hao. Union: O(n) / O(log n) / O(1).
- *Giải thích:* Binary Heap đơn giản nhất và có hằng số nhỏ nhất; Fibonacci Heap tốt nhất về tiệm cận nhưng phức tạp nhất; Binomial Heap ở giữa, mạnh ở việc gộp.
- *Nhớ:* Khác nhau ở Insert, DecreaseKey và Union.

**Câu 105. Fibonacci Heap liên hệ thế nào với Binomial Heap?**
- *Trả lời:* Fibonacci Heap có thể coi là Binomial Heap "lười": không gom cây khi Insert, chỉ gom (consolidate) khi ExtractMin, và thêm thao tác cắt cùng dấu mark để giảm khóa nhanh.
- *Giải thích:* Bước consolidate giống phép cộng nhị phân của Binomial Heap (ghép hai cây cùng bậc). Vì không còn giữ dáng cây nhị thức nên cần dấu mark để vẫn chặn được bậc bởi O(log n).
- *Nhớ:* FH = Binomial lười + cắt + mark.

**Câu 106. Thuật toán Prim có dùng hàng đợi ưu tiên không? Kết quả đề tài có áp dụng cho Prim được không?**
- *Trả lời:* Có. Prim tìm cây khung nhỏ nhất, dùng cùng khung với Dijkstra, chỉ khác khóa: khóa của đỉnh là trọng số cạnh nhẹ nhất nối đỉnh vào cây (không phải khoảng cách tới nguồn). Độ phức tạp: Binary Heap O(m log n), Fibonacci Heap O(m + n log n).
- *Giải thích:* Vì cùng mẫu Insert/ExtractMin/DecreaseKey nên lập luận so sánh hai heap tương tự; nhưng đề tài chưa đo Prim nên đó chỉ là suy luận, chưa là kết quả thực nghiệm.
- *Nhớ:* Prim = Dijkstra khác chỗ khóa; chưa đo nên chỉ suy luận.

**Câu 107. Dijkstra là thuật toán tham lam? Vì sao tham lam lại đúng ở đây?**
- *Trả lời:* Đúng: mỗi bước chọn đỉnh có khoảng cách tạm thời nhỏ nhất. Đúng nhờ trọng số không âm: đường đi qua đỉnh chưa chốt chỉ có thể dài hơn, nên lựa chọn hiện tại không bao giờ phải xét lại.
- *Giải thích:* Đường đi ngắn nhất còn có tính chất đường con tối ưu: mọi đoạn con của đường ngắn nhất cũng là đường ngắn nhất, nên khoảng cách của đỉnh mới chốt xây từ các đỉnh đã chốt đúng.
- *Nhớ:* Tham lam đúng vì cạnh không âm và đường con của đường ngắn nhất cũng ngắn nhất.

**Câu 108. Có thể làm Dijkstra nhanh hơn O(m + n log n) bằng hàng đợi dựa trên so sánh không?**
- *Trả lời:* Không về tổng quát: phần n log n là tối ưu cho hàng đợi dựa trên so sánh, vì Dijkstra có thể dùng để sắp xếp.
- *Giải thích:* Xét đồ thị sao: nguồn nối tới n đỉnh với trọng số bằng n số cần sắp xếp; Dijkstra chốt các đỉnh theo đúng thứ tự tăng dần, tức đã sắp xếp n số, mà sắp xếp dựa trên so sánh cần Ω(n log n). Vì vậy O(m + n log n) của Fibonacci Heap là tối ưu cho loại hàng đợi này.
- *Nhớ:* Dijkstra có thể sắp xếp, nên không thể nhanh hơn n log n.

**Câu 109. Ví dụ kinh điển của phân tích khấu hao ngoài Fibonacci Heap?**
- *Trả lời:* Bộ đếm nhị phân tăng 1: một lần tăng có thể đảo nhiều bit, nhưng n lần tăng liên tiếp chỉ tốn O(n) tổng, tức khấu hao O(1) mỗi lần.
- *Giải thích:* Phương pháp tổng hợp: bit thứ i chỉ đổi mỗi 2^i lần tăng, nên tổng số lần đổi bit ≤ n(1 + 1/2 + 1/4 + …) < 2n. Phương pháp kế toán: mỗi lần đặt một bit lên 1 trả sẵn một "đồng" để sau này đặt lại về 0.
- *Nhớ:* Bit đổi càng cao càng hiếm; tổng < 2n.

**Câu 110. Danh sách kề khác ma trận kề thế nào? Ảnh hưởng đến Dijkstra?**
- *Trả lời:* Danh sách kề tốn O(n + m) bộ nhớ và duyệt đỉnh kề của u trong O(bậc của u); ma trận kề tốn O(n²) và duyệt đỉnh kề mất O(n). Dijkstra với danh sách kề cộng heap cho O((n+m) log n); với ma trận kề cộng mảng cho O(n²).
- *Giải thích:* Đồ thị thưa (m ≈ n) nên danh sách kề (cài đặt CSR trong đề tài) vừa tiết kiệm vừa nhanh.
- *Nhớ:* Thưa thì danh sách kề, dày mới ma trận.

**Câu 111. Khi nào dùng BFS, Dijkstra, Bellman–Ford, Floyd–Warshall?**
- *Trả lời:* BFS cho đồ thị không trọng số, O(n + m). Dijkstra cho trọng số không âm từ một nguồn. Bellman–Ford, O(n·m), cho một nguồn khi có cạnh âm (phát hiện được chu trình âm). Floyd–Warshall, O(n³), cho đường đi ngắn nhất giữa mọi cặp đỉnh.
- *Giải thích:* Đề tài chọn Dijkstra vì dữ liệu mạng đường có trọng số không âm và cần so sánh hàng đợi ưu tiên, thứ mà BFS không có.
- *Nhớ:* BFS không trọng số; Dijkstra không âm; Bellman–Ford có âm; Floyd mọi cặp.

**Câu 112. Công thức dự báo số lần giảm khóa n·ln(m/n) trong báo cáo lấy từ đâu? Các em có chứng minh không?**
- *Trả lời:* Đó là kết quả tham khảo từ bài báo của Noshita (1985) trong danh mục tài liệu tham khảo của báo cáo; nhóm không chứng minh, vì phần này không có trong chương trình học.
- *Giải thích:* Nhóm chỉ dùng công thức như một con số tham khảo để đối chiếu với số đo thật, không dùng làm cơ sở cho kết luận chính. Các kết luận chính dựa trên số đo trực tiếp (bộ đếm giảm khóa, thời gian) và trên lý thuyết đã học (độ phức tạp, khấu hao).
- *Nhớ:* Tham khảo từ bài báo, không chứng minh, kết luận dựa trên số đo.

---

## L. Phần mềm và tổ chức mã nguồn

**Câu 113. Tab 1 làm sao xem được từng thao tác bên trong heap? Có làm chậm phép đo không?**
- *Trả lời:* `core/common.h` có một con trỏ hàm `g_heap_event` ("chuông báo"). Ở mỗi thay đổi bên trong heap (đặt vào ô, đổi chỗ, đưa con lên danh sách gốc, ghép cây, cắt, cắt dây chuyền, đánh dấu…), heap gọi hàm này nếu con trỏ khác NULL. Chương trình `trace` gắn hàm in sự kiện; chương trình đo để NULL.
- *Giải thích:* Khi đo, mỗi điểm báo chỉ tốn một phép so sánh con trỏ. Đo xen kẽ trước và sau khi thêm các điểm báo cho bước nhỏ: thời gian chênh không quá 1,5%, ở mức nhiễu. Heap vẫn không in gì, không phụ thuộc giao diện.
- *Nhớ:* Chuông báo tắt khi đo, bật khi minh họa.

**Câu 114. Mã đã được tách lại thành bốn phần sau khi chạy thực nghiệm. Số liệu còn đúng không?**
- *Trả lời:* Đúng. Thuật toán không đổi, chỉ sắp xếp lại tệp, đổi tên kiểu, chú thích thêm và bổ sung điểm báo sự kiện cho Tab 1. Nhóm chạy bản cũ và bản mới trên 6 trường hợp: tệp CSV trùng nhau ở mọi cột trừ thời gian và bộ nhớ tiến trình.
- *Giải thích:* 6 trường hợp gồm ngẫu nhiên sinh lại, ngẫu nhiên cố định, đối kháng đầy đủ, đối kháng dải, OpenFlights, đường bộ New York. Thời gian chạy xen kẽ hai bản chênh không quá 1,5%, nên không cần chạy lại 3 giờ 15 phút thực nghiệm. Riêng bước đổi chú thích cho mã máy giống hệt; bước đổi tên kiểu chỉ làm khác địa chỉ vài chuỗi thông báo.
- *Nhớ:* Cùng số đếm, cùng đáp số; thời gian chênh dưới 1,5%.

**Câu 115. Biểu đồ phân bố bậc và trọng số ở Tab 2 chia khoảng thế nào?**
- *Trả lời:* Tự động theo dữ liệu (mã C trong `tools/graphlib/graph_stats.c`). Độ rộng khoảng là số tròn (1, 2, 5, 10, …) sao cho không quá 16 cột. Các khoảng thưa (dưới 2% số mẫu) ở hai đầu gộp thành cột "<X", ">X" (mỗi cột gộp tối đa 5%). Cột cao vượt trội (gấp 2,5 lần trung bình hoặc 1,5 lần cột kề) được chia nhỏ, tối đa 20 cột.
- *Giải thích:* Chia đều thì đồ thị đường bộ có đuôi rất dài (vài cạnh rất dài) và dồn gần hết vào một, hai cột đầu. Cách này vừa thấy được đuôi vừa thấy chi tiết phần đông. Di chuột lên cột để xem số chính xác. Tổng các cột luôn bằng n (bậc) hoặc m (trọng số).
- *Nhớ:* Khoảng tròn, gộp đuôi thưa, tách cột quá cao.

**Câu 116. Vì sao tách mã nguồn thành bốn phần (core, benchmark, tools, gui)?**
- *Trả lời:* Để tách nội dung môn học (`core/`: ba heap, Dijkstra, đồ thị, chương trình đo, kiểm thử) khỏi phần hỗ trợ (chạy thực nghiệm, công cụ dữ liệu, giao diện). Phụ thuộc một chiều: các phần kia dùng `core/`; cấu trúc dữ liệu và thuật toán trong `core/` chỉ dùng thư viện chuẩn C.
- *Giải thích:* Hội đồng chỉ cần đọc `core/` để kiểm tra phần thuật toán. Cấu trúc dữ liệu và thuật toán không đo thời gian, không đọc tệp, không in; chỉ `benchmark.c` bấm giờ và ghi CSV. Kiểm thử lõi (`core_tests`) chỉ cần `core/`.
- *Nhớ:* Lõi môn học tách riêng, các phần khác dùng lõi.

---

## Mẹo trả lời trước hội đồng
- Luôn nói số liệu kèm điều kiện: "trên máy này, 100 lần, CI95 tối đa 4%".
- Câu lý thuyết (Fibonacci Heap, khấu hao) trả lời theo thứ tự: **định nghĩa → ví dụ → công thức → vì sao**.
- Khi bị hỏi điều ngoài phạm vi (ví dụ cải tiến mới): nói rõ "hướng mở rộng, chưa thực nghiệm".
- Khi bị hỏi phần giao diện/C–Python: nói thẳng "do AI thực hiện, nhóm đã đọc và kiểm tra", rồi nêu nguyên lý.
