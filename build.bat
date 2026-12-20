@echo off
REM Bien dich loi C thanh bin\dsp.exe. Can gcc (w64devkit, MinGW-w64 hoac "scoop install gcc").
REM -O2     : toi uu tieu chuan; KHONG dung -march=native de exe chay duoc tren may khac.
REM -static : nhung thu vien vao exe, may khac khong can DLL.
REM -Wall -Wextra : bat canh bao; yeu cau khong con canh bao nao.
cd /d "%~dp0"
if not exist bin mkdir bin
gcc -O2 -std=c11 -Wall -Wextra -static -o bin\dsp.exe engine\*.c -lpsapi
if errorlevel 1 (
    echo BIEN DICH THAT BAI
    exit /b 1
)
echo Da tao bin\dsp.exe
bin\dsp.exe selftest
if errorlevel 1 exit /b 1
