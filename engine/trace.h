/* ======================================================================================
 * trace.h — Lệnh `dsp trace`: chạy Dijkstra TỪNG BƯỚC trên đồ thị nhỏ và xuất mọi sự kiện.
 *
 * Giao diện (Tab 1) và hình trong báo cáo chỉ "phát lại" các sự kiện này, nên hình minh họa
 * chính là hoạt động của mã C đã được kiểm thử và đo hiệu năng.
 *
 *   dsp trace --input F --heap bh|fh|fhp [--source S] [--target T]
 *
 * Đầu ra: mỗi dòng một đối tượng JSON (đỉnh là chỉ số từ 0). Các loại sự kiện:
 *   init      {"ev":"init","n":6,"heap":"fh","source":0}
 *   scan      xét một cạnh: {"ev":"scan","u":..,"v":..,"w":..,"old":null|số,"new":số,"result":
 *             "insert"|"decrease"|"skip_done"|"no_improve"}
 *   insert / decrease / extract   thao tác heap đã thực hiện
 *   swap      (BH)  link / cut / cascade / mark   (FH): sự kiện bên trong heap
 *   snapshot  ảnh chụp sau mỗi insert / decrease / extract (một "bước" của giao diện):
 *             {"ev":"snapshot","heap":{...},"dist":[..],"prev":[..],"state":[..]}
 *   done      {"ev":"done","dist":[..],"prev":[..],"ops":{...}}
 * dist có giá trị null cho đỉnh chưa đến được; state: 0 chưa gặp, 1 trong heap, 2 đã chốt.
 * ====================================================================================== */
#ifndef TRACE_H
#define TRACE_H

int run_trace(int argc, char **argv);

#endif /* TRACE_H */
