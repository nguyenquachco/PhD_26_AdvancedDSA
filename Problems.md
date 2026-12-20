Dự án này được tạo ra để giải quyết bài toán trong bài tập lớn môn Cấu trúc dữ liệu và thuật toán nâng cao.  

Chủ đề: So sánh hiệu quả của Binary Heap và Fibonacci Heap trong giải quyết bài toán tìm đường đi ngắn nhất ở các đồ thị với mật độ cạnh khác nhau.  

Học viên: Nhóm 12 (gồm các học viên Nguyễn Ngọc Tân, Lê Đình Quang, Huỳnh Đăng Linh và Nguyễn Quách Cơ (Nghiên cứu sinh)).  
Lớp: Cao học K38A.  
Giảng viên: Đại tá, TS Phạm Văn Việt

Mô tả: Bài toán tìm đường đi ngắn nhất có nhiều ứng dụng trong thực tế (giao thông chẳng hạn). Thuật toán phổ biến nhất để giải quyết bài toán là thuật toán Dijkstra. Các loại Heap có thể được ứng dụng để mang lại hiệu quả cho thuật toán. Binary Heap có cấu trúc đơn giản, tiết kiệm bộ nhớ nhưng chi phí hầu hết các phép toán đều ở mức O(log(N)), trong khi Fibonacci Heap có cấu tạo phức tạp hơn nhưng có chi phí hầu hết các phép toán ở mức O(1) (khấu hao). Bài tập lớn so sánh hiệu quả của 2 cấu trúc dữ liệu này trong thực thi thuật toán Dijkstra cho các dạng đồ thị với mật độ cạnh khác nhau. Về mặt lý thuyết, đối với các đồ thị thưa (chẳng hạn hệ thống giao thông ở nông thôn hoặc ngoại ô), cả 2 đồ thị đều có độ phức tạp O(N*log(N)) nhưng Binary Heap ưu điểm ở cấu trúc và cài đặt đơn giản, tiết kiệm bộ nhớ hơn. Còn đối với các đồ thị dày (như hệ thống giao thông đô thị phức tạp với nhiều loại phương tiện, thậm chí có cả máy bay hay UAV), Fibonacci Heap lại tỏ ra ưu thế. Bài tập lớn tiến hành cài đặt và so sánh để thấy rõ hơn hiệu quả của từng cấu trúc dữ liệu trong từng trường hợp.  

Dữ liệu đầu vào: Đồ thị vô hướng với các tính chất khác nhau. Có 2 nhóm dữ liệu chính:  
- Nhóm dữ liệu tự tạo: có 2 dạng là tự tạo ngẫu nhiên mô phỏng thực tế và tự tạo cố ý để tăng cường loại phép toán nào đó. Đối với dạng tự tạo ngẫu nhiên mô phỏng thực tế: Đầu tiên sẽ tạo ra N đỉnh có tọa độ ngẫu nhiên và tạo ra các cạnh nối các đỉnh gần nhau kèm một tỷ lệ nhỏ các cạnh nối các đỉnh xa nhau tạo thành một mạng lưới liên thông (như mạng lưới giao thông với đường bộ, đường sắt, đường thủy và đường không), sau đó tiếp tục bổ sung các cạnh giữa các đỉnh ngẫu nhiên cho đủ số lượng cạnh (để tạo ra đồ thị thưa, trung bình và dày). Đối với đồ thị cố ý: cố ý tạo đồ thị với cấu trúc và trọng số cho trước để ép số lượng phép toán (chẳng hạn phép decrease-key thực sự phải cập nhật lại cây) rất lớn, tạo ưu thế cho Fibonacci Heap (chẳng hạn đồ thị vô hướng đầy đủ n đỉnh với độ dài cạnh: với 1 <= i < j <= n thì ta có khoảng cách giữa các đỉnh: d[i,j] = d[j,i] = 1 nếu j = i + 1; d[i,j] = d[j,i] = 2 * (n+1-i) * n * n + (j-i) * n nếu j > i + 1 và i lẻ; d[i,j] = d[j,i] = 2 * (n+1-i) * n * n + (n+1-j) * n nếu j > i + 1 và i chẵn).  
- Nhóm dữ liệu thực: Ở nhóm này, bài tập so sánh trên một số bộ đồ thị thưa (một số bộ của Mỹ nằm trong DIMACS) và đồ thị trung bình là `openflights` (các chuyến bay) - thực tế rất khó kiếm bộ đồ thị dày. Các đồ thị đã được chuẩn hóa và lưu trong thư mục `resources`, tên file tạo thành từ tên bộ dữ liệu kèm theo số đỉnh, thông tin về bộ dữ liệu đó được lưu trong file .json tương ứng.  
- Ngoài ra, hãy tạo ra một số đồ thị nhỏ (với số đỉnh từ 6 đến 12) và mật độ cạnh thưa, trung bình và dày (để phục vụ cho mục đích demo hoạt động của thuật toán và cấu trúc dữ liệu ở kích thước nhỏ) và đồ thị được lấy làm ví dụ trong giáo trình.     

Dữ liệu đầu ra: Kết quả so sánh độ phức tạp (bộ nhớ sử dụng, số phép toán cho từng loại thao tác, độ phức tạp trung bình của từng loại thao tác, v.v.) thống kê dựa trên tìm kiếm đường đi ngắn nhất sử dụng thuật toán Dijkstra với 2 kiểu cấu trúc dữ liệu là Binary Heap và Fibonacci Heap từ nhiều đỉnh đầu vào khác nhau. Trong đó, ít nhất các phép so sánh sau cần thực hiện cho từng loại đồ thị: bộ nhớ cần dùng, tổng số phép toán trung bình để xây dựng xong (đánh giá các hằng số ngầm trong ký hiệu Big O khi số đỉnh lớn, chẳng hạn O(N*log(N)) nghĩa là chi phí tính toán không vượt quá C*N*log(N) khi N lớn nhưng hệ số nhân C là bao nhiêu). Thiết kế đồ thị đầu vào để tăng cường số lượng của một số thao tác để đánh giá hiệu quả.  

Phương án thực hiện:
- Cấu trúc dữ liệu: 2 cấu trúc Binary Heap và Fibonacci Heap  
- Thuật toán: các thao tác với các cấu trúc dữ liệu trên; thuật toán Dijkstra.

Lập trình:
- Ngôn ngữ: C/C++ cho phần xử lý cấu trúc dữ liệu và thuật toán (để đánh giá tốc độ chính xác hơn); 
- Giao diện đồ họa để mô phỏng tính đúng đắn của các thuật toán (thuật toán Dijkstra và các cấu trúc dữ liệu).  

Ý tưởng nghiên cứu thêm: Cải tiến cài đặt thuật toán dùng Fibonacci Heap: Nếu sử dụng con trỏ trong cấu trúc nguyên gốc, ta thấy rằng kích thước mỗi ô khá lớn: 4 con trỏ, mỗi con trỏ 8 byte; 1 bit đánh dấu (coi như 1 byte); trong trường hợp tổng quát cần khoảng 8 byte chứa key; 1 byte số con (là đủ vì số con <= log2(N)); => tổng cộng khoảng 48 byte, sẽ làm tròn lên thành 48 byte. Nếu ta cấp phát bộ nhớ liên tục cho các node (hầu như sẽ cần N node), ta có thể dùng chỉ số để thay thế cho con trỏ và ta chỉ cần 4 byte cho mỗi chỉ số, 4 chỉ số là 16 byte. Kết hợp với 8 byte chứa key, 1 byte đánh dấu và 1 byte số con, bộ nhớ sẽ là 32 byte, giảm được 1/3 bộ nhớ. Hơn nữa, các thao tác sẽ được tiến hành nhanh hơn do cơ chế cache: các khối dữ liệu (thường có kích thước cho trước) sẽ được nạp toàn bộ vào cache/ghi ra bộ nhớ theo khối thay vì từng phần tử. Kiểm tra kết quả cụ thể bằng chương trình.  

Phần thực thi cấu trúc dữ liệu và thuật toán sẽ được viết bằng C/C++ để thể hiện rõ nhất về tốc độ và bộ nhớ (các ngôn ngữ cấp cao khác thường hy sinh tốc độ hoặc bộ nhớ cho sự đơn giản trong lập trình). Phần giao diện đồ họa chỉ cần đơn giản, không quá phức tạp và yêu cầu ít thư viện cài đặt thêm (nhưng vẫn truyền tải được quá trình thực thi của thuật toán và các thao tác trên cấu trúc dữ liệu ở cỡ nhỏ - kiểm chứng tính đúng đắn trên đồ thị được nhập từ file và hiển các đồ thị và bảng kết quả thống kê về dữ liệu đầu vào - số đỉnh, số cạnh, phân bố trọng số, v.v. và kết quả đầu ra như so sánh cấu trúc dữ liệu - bộ nhớ, số phép toán, thời gian chạy thực tế trên cấu trúc dữ liệu cỡ lớn với độ dày khác nhau).  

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

Báo cáo dài khoảng 35 trang (không tính phần phụ lục và tài liệu tham khảo), trình bày ở định dạng LaTEX để có thể biên dịch thành file PDF dễ dàng, đồng thời có thể chia sẻ lên Overleaf được. 

