#!/bin/sh
# Bien dich 4 chuong trinh C vao bin/ (Linux/macOS). Can gcc. Xem giai thich trong build.bat.
cd "$(dirname "$0")" || exit 1
mkdir -p bin
CFLAGS="-O2 -std=c11 -Wall -Wextra"
CORE="core/*.c core/data_structures/*.c core/algorithms/*.c"
LIB="tools/graphlib/*.c"
gcc $CFLAGS -o bin/core_tests $CORE core/tests/core_tests.c -lm || { echo "BIEN DICH THAT BAI"; exit 1; }
gcc $CFLAGS -o bin/graphtool $CORE $LIB tools/graphtool.c -lm || { echo "BIEN DICH THAT BAI"; exit 1; }
gcc $CFLAGS -o bin/benchmark $CORE $LIB core/benchmark/benchmark.c -lm || { echo "BIEN DICH THAT BAI"; exit 1; }
gcc $CFLAGS -o bin/trace $CORE $LIB gui/trace/trace.c -lm || { echo "BIEN DICH THAT BAI"; exit 1; }
echo "Da tao bin/core_tests, bin/graphtool, bin/benchmark, bin/trace"
./bin/core_tests || exit 1
./bin/graphtool selftest || exit 1
