/* ======================================================================================
 * selftest.h — Bộ kiểm thử tự động của dự án (lệnh `dsp selftest`).
 * ====================================================================================== */
#ifndef SELFTEST_H
#define SELFTEST_H

#include "common.h"

/* Chạy toàn bộ kiểm thử, in "LOG [PASS]/[FAIL] ..." cho từng mục.
 * Trả về 0 nếu tất cả đạt, 1 nếu có mục thất bại. */
int run_selftest(void);

/* Kiểm thử ngẫu nhiên từng loại heap với n đỉnh, `ops` thao tác ngẫu nhiên, đối chiếu với
 * mô hình ngây thơ. Trả về 0 nếu đúng. */
int test_bh_random(uint64_t seed, int32_t n, int ops);
int test_fh_random(uint64_t seed, int32_t n, int ops);
int test_fhp_random(uint64_t seed, int32_t n, int ops);

#endif /* SELFTEST_H */
