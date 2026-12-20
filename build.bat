@echo off
REM Bien dich 4 chuong trinh C vao bin\. Can gcc (w64devkit, MinGW-w64 hoac "scoop install gcc").
REM -O2     : toi uu tieu chuan; KHONG dung -march=native de exe chay duoc tren may khac.
REM -static : nhung thu vien vao exe, may khac khong can DLL.
REM -Wall -Wextra : bat canh bao; yeu cau khong con canh bao nao.
REM
REM   core_tests.exe  kiem thu phan loi (core\)                      = core
REM   graphtool.exe   sinh do thi, thong ke, kiem thu bo sinh        = core + tools\graphlib + tools\graphtool.c
REM   benchmark.exe   do hieu nang                                   = core + tools\graphlib + core\benchmark\
REM   trace.exe       chay Dijkstra tung buoc cho giao dien          = core + tools\graphlib + gui\trace\
cd /d "%~dp0"
if not exist bin mkdir bin
set CFLAGS=-O2 -std=c11 -Wall -Wextra -static
set CORE=core\*.c core\data_structures\*.c core\algorithms\*.c
set LIB=tools\graphlib\*.c
gcc %CFLAGS% -o bin\core_tests.exe %CORE% core\tests\core_tests.c || goto fail
gcc %CFLAGS% -o bin\graphtool.exe %CORE% %LIB% tools\graphtool.c -lpsapi || goto fail
gcc %CFLAGS% -o bin\benchmark.exe %CORE% %LIB% core\benchmark\benchmark.c -lpsapi || goto fail
gcc %CFLAGS% -o bin\trace.exe %CORE% %LIB% gui\trace\trace.c -lpsapi || goto fail
echo Da tao bin\core_tests.exe, bin\graphtool.exe, bin\benchmark.exe, bin\trace.exe
bin\core_tests.exe || exit /b 1
bin\graphtool.exe selftest || exit /b 1
exit /b 0
:fail
echo BIEN DICH THAT BAI
exit /b 1
