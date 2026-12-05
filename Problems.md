Dự án này được tạo ra để giải quyết bài toán trong bài tập lớn môn Cấu trúc dữ liệu và thuật toán nâng cao.  

Chủ đề: So sánh hiệu quả của Binary Heap và Fibonacci Heap trong giải quyết bài toán tìm đường đi ngắn nhất ở các đồ thị với mật độ cạnh khác nhau.  

Học viên: Nhóm 12 (gồm các học viên Nguyễn Ngọc Tân, Lê Đình Quang, Huỳnh Đăng Linh và Nguyễn Quách Cơ (Nghiên cứu sinh)).  
Lớp: Cao học K38A.  
Giáo viên: Đại tá, TS 


Mô tả: Bài toán tìm đường đi ngắn nhất có nhiều ứng dụng trong thực tế (giao thông chẳng hạn). Thuật toán phổ biến nhất để giải quyết bài toán là thuật toán Dijkstra. Các loại Heap có thể được ứng dụng để mang lại hiệu quả cho thuật toán. Binary Heap có cấu trúc đơn giản, tiết kiệm bộ nhớ nhưng chi phí hầu hết các phép toán đều ở mức O(log(N)), trong khi Fibonacci Heap có cấu tạo phức tạp hơn nhưng có chi phí hầu hết các phép toán ở mức O(1) (khấu hao). Bài tập lớn so sánh hiệu quả của 2 cấu trúc dữ liệu này trong thực thi thuật toán Dijkstra cho các dạng đồ thị với mật độ cạnh khác nhau. Về mặt lý thuyết, đối với các đồ thị thưa (chẳng hạn hệ thống giao thông ở nông thôn hoặc ngoại ô), cả 2 đồ thị đều có độ phức tạp O(N*log(N)) nhưng Binary Heap ưu điểm ở cấu trúc và cài đặt đơn giản, tiết kiệm bộ nhớ hơn. Còn đối với các đồ thị dày (như hệ thống giao thông đô thị phức tạp với nhiều loại phương tiện, thậm chí có cả máy bay hay UAV), Fibonacci Heap lại tỏ ra ưu thế. Bài tập lớn tiến hành cài đặt và so sánh để thấy rõ hơn hiệu quả của từng cấu trúc dữ liệu trong từng trường hợp.  

Dữ liệu đầu vào: đồ thị tạo random và một số dạng đồ thị đặc biệt xét riêng, với số lượng đỉnh và tỷ lệ cạnh khác nhau, phân bố trọng số khác nhau được tạo ra bằng code. Thống kê về đầu vào cũng được thực hiện và hiển thị.  
Dữ liệu đầu ra: Kết quả so sánh độ phức tạp (bộ nhớ sử dụng, số phép toán cho từng loại thao tác, độ phức tạp trung bình của từng loại thao tác, v.v.) thống kê dựa trên tìm kiếm đường đi ngắn nhất sử dụng thuật toán Dijkstra với 2 kiểu cấu trúc dữ liệu là Binary Heap và Fibonacci Heap từ nhiều đỉnh đầu vào khác nhau. Một số trường hợp riêng được xét riêng. Trong đó, ít nhất các phép so sánh sau cần thực hiện cho từng loại đồ thị: bộ nhớ cần dùng, tổng số phép toán trung bình để xây dựng xong (đánh giá các hằng số ngầm trong ký hiệu Big O khi số đỉnh lớn, chẳng hạn O(N*log(N)) nghĩa là chi phí tính toán không vượt quá C*N*log(N) khi N lớn nhưng hệ số nhân C là bao nhiêu). Thiết kế đồ thị đầu vào để tăng cường số lượng của một số thao tác để đánh giá hiệu quả.  

Phương án thực hiện:
- Cấu trúc dữ liệu: 2 cấu trúc Binary Heap và Fibonacci Heap  
- Thuật toán: các thao tác với các cấu trúc dữ liệu trên; thuật toán Dijkstra.

Lập trình:
- Ngôn ngữ: C/C++; 
- Giao diện đồ họa để mô phỏng tính đúng đắn của các thuật toán (thuật toán Dijkstra và các cấu trúc dữ liệu).  

Ý tưởng nghiên cứu thêm: Cải tiến cài đặt thuật toán dùng Fibonacci Heap: Nếu sử dụng con trỏ trong cấu trúc nguyên gốc, ta thấy rằng kích thước mỗi ô khá lớn: 4 con trỏ, mỗi con trỏ 8 byte; 1 bit đánh dấu (coi như 1 byte); trong trường hợp tổng quát cần khoảng 8 byte chứa key; 1 byte số con (là đủ vì số con <= log2(N)); => tổng cộng khoảng 48 byte, sẽ làm tròn lên thành 48 byte. Nếu ta cấp phát bộ nhớ liên tục cho các node (hầu như sẽ cần N node), ta có thể dùng chỉ số để thay thế cho con trỏ và ta chỉ cần 4 byte cho mỗi chỉ số, 4 chỉ số là 16 byte. Kết hợp với 8 byte chứa key, 1 byte đánh dấu và 1 byte số con, bộ nhớ sẽ là 32 byte, giảm được 1/3 bộ nhớ. Hơn nữa, các thao tác sẽ được tiến hành nhanh hơn do cơ chế cache: các khối dữ liệu (thường có kích thước cho trước) sẽ được nạp toàn bộ vào cache/ghi ra bộ nhớ theo khối thay vì từng phần tử. Kiểm tra kết quả cụ thể bằng chương trình.  

Phần thực thi cấu trúc dữ liệu và thuật toán sẽ được viết bằng C/C++ để thể hiện rõ nhất về tốc độ và bộ nhớ (các ngôn ngữ cấp cao khác thường hy sinh tốc độ hoặc bộ nhớ cho sự đơn giản trong lập trình). Phần giao diện đồ họa chỉ cần đơn giản, không quá phức tạp và yêu cầu ít thư viện cài đặt thêm (nhưng vẫn truyền tải được quá trình thực thi của thuật toán và các thao tác trên cấu trúc dữ liệu ở cỡ nhỏ - kiểm chứng tính đúng đắn và hiển thị đồ thị thống kê về dữ liệu đầu vào - số đỉnh, số cạnh, phân bố trọng số, v.v.; so sánh cấu trúc dữ liệu - bộ nhớ, số phép toán, thời gian chạy thực tế trên cấu trúc dữ liệu cỡ lớn với độ dày khác nhau).  

Trình bày báo cáo:  Cần có các phần như sau:  
- Mở đầu: Giới thiệu chung về sự cần thiết của các cấu trúc dữ liệu và thuật toán khác nhau, sự đánh đổi trong thực thi các thuật toán, sự cần thiết phải phân tích so sánh kỹ hơn các cấu trúc dữ liệu và thuật toán khác nhau để ứng dụng đúng trong từng tình huống. Nêu tình huống thực tế phát sinh bài toán mà bài tập lớn đang định giải quyết, từ đó làm nổi bật sự cần thiết hoặc ý nghĩa của bài tập lớn.   
- Trình bày bài toán (ứng dụng): Phân tích làm rõ được bài toán, đầu vào, đầu ra, một số khó khăn khi giải bài toán bằng phương pháp thông thường, lý giải tại sao lại cần đến cấu trúc dữ liệu như vậy (Binary Heap và Fibonacci Heap) - như lượng dữ liệu lớn, tốc độ đáp ứng phải nhanh, số lượng yêu cầu tại mỗi thời điểm lớn, v.v.   
- Trình bày giải pháp: 
  + Cấu trúc dữ liệu sử dụng: mô tả được cấu trúc dữ liệu đó gồm những thành phần nào, có những thao tác nào, đặc điểm của các cấu trúc dữ liệu đó, ưu/nhược điểm.  
  + Thuật toán sử dụng: mô tả được các bước thực hiện (các thao tác với cấu trúc dữ liệu và thuật toán chính). Lý giải được từng bước trong thuật toán (lý do hoặc nhiệm vụ bước đó giải quyết, ý tưởng đứng đằng sau bước xử lý đó).  
  + Đánh giá độ phức tạp: của cấu trúc dữ liệu và thuật toán. Đánh giá ở 2 mức: độ phức tạp theo lý thuyết (số thao tác, theo định nghĩa Big-O) và độ phức tạp thực tế (hằng số nhân vào, hằng số thời gian chuẩn bị - overhead, tỷ lệ của chúng khi kích thước dữ liệu nhỏ, trung bình và lớn).  
- Trình bày phần cài đặt chương trình:  
  + Ngôn ngữ lập trình, tổ chức project, các file mã nguồn, các hàm, nhiệm vụ thực hiện của chúng.  
  + Logic hoạt động: 
  + Giao diện đồ họa: mô tả các thành phần trên đó, sau mỗi thao tác thì thông tin gì được cập nhật, hiển thị lên (tùy theo chức năng). 
  + Một số đoạn code chính quan trọng (chủ yếu là các mã C/C++ cho cấu trúc dữ liệu và thuật toán).   
- Kết quả thực nghiệm và bình luận:  
  + Hoạt động của phần mềm ở các bộ dữ liệu nhỏ.  
  + Kết quả so sánh trên nhiều mặt: 
  + Lý giải nguyên nhân của kết quả trong các tình huống khác nhau đó.  
  + Đưa ra khuyến nghị sử dụng trong thực tế.  
- Kết luận: Tổng kết các nội dung đã thực hiện trong bài tập lớn, đúc rút ngắn gọn kết quả.  
- Tài liệu tham khảo.  
- Phục lục: Hình ảnh chụp đầy đủ hơn hoạt động của chương trình, các biểu đổ so sánh trong các trường hợp phong phú hơn, mã nguồn C/C++ phần thực hiện cấu trúc dữ liệu và thuật toán, môi trường và cách tái lập (các thư viện cần cài đặt, các bước cần thiết lập để chạy chương trình, v.v.)  

Báo cáo trình bày ở định dạng LaTEX để có thể biên dịch thành file PDF dễ dàng, đồng thời có thể chia sẻ lên Overleaf được. 

