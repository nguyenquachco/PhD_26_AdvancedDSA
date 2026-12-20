/* ======================================================================================
 * bench.h — Lệnh `dsp bench`: đo hiệu năng Binary Heap / Fibonacci Heap / Fibonacci Heap pool
 * trong Dijkstra qua NHIỀU lần chạy, ghi kết quả thô ra file CSV.
 *
 *   dsp bench --type geo|adv|band|file [--input F] [--n N] [--m M] [--k K]
 *             --runs R [--seed S] [--heaps bh,fh,fhp] [--regen 1]
 *             --out results/raw/TAG.csv --tag TAG
 *
 * Mỗi lần chạy, cả ba heap chạy trên CÙNG đồ thị và CÙNG đỉnh nguồn; kết quả (checksum của
 * dist) phải giống nhau, nếu không chương trình dừng và báo lỗi. Cột của CSV: xem
 * ke_hoach/00_phan_tich_va_thiet_ke.md mục 6.
 * ====================================================================================== */
#ifndef BENCH_H
#define BENCH_H

int run_bench(int argc, char **argv);

#endif /* BENCH_H */
