#ifndef COMMON_H
#define COMMON_H

#include <stdint.h>
#include <stddef.h>
#include <math.h>

// Hằng số vô cực hữu hạn để tương thích chuẩn JSON (không sinh chuỗi "inf")
#define DIST_INF 1e18
#define DIST_EPS 1e-9

// Hàm lấy mốc thời gian độ phân giải cao (mili-giây) đa nền tảng
double now_ms(void);

// Bộ sinh số ngẫu nhiên Xorshift64* độc lập nền tảng để tái lập 100% kết quả
typedef struct {
    uint64_t state;
} RngState;

void rng_seed(RngState *rng, uint64_t seed);
uint64_t rng_next_u64(RngState *rng);
double rng_next_double(RngState *rng);               // [0.0, 1.0)
int rng_next_int(RngState *rng, int min_v, int max_v); // [min_v, max_v]

#endif // COMMON_H
