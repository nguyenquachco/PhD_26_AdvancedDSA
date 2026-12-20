#!/bin/sh
# Bien dich loi C thanh bin/dsp (Linux/macOS). Can gcc.
# -O2: toi uu tieu chuan; khong dung -march=native de file chay duoc tren may khac.
cd "$(dirname "$0")" || exit 1
mkdir -p bin
gcc -O2 -std=c11 -Wall -Wextra -o bin/dsp engine/*.c -lm || { echo "BIEN DICH THAT BAI"; exit 1; }
echo "Da tao bin/dsp"
./bin/dsp selftest || exit 1
