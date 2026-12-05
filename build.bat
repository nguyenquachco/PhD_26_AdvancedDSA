@echo off
setlocal enabledelayedexpansion
if not exist bin mkdir bin

set "SRCS="
for %%f in (src\*.c) do set "SRCS=!SRCS! %%f"

set "WINGET_GCC_DIR=C:\Users\QuachDaiHiep\AppData\Local\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\mingw64\bin"
set "VS2019_VCVARS=C:\Program Files (x86)\Microsoft Visual Studio\2019\Professional\VC\Auxiliary\Build\vcvars64.bat"

where gcc >nul 2>nul
if %ERRORLEVEL%==0 (
    echo [BUILD] Bien dich bang gcc trong PATH...
    gcc -O2 -Wall -Wextra -std=c11 -Iinclude !SRCS! -o bin\dijkstra_engine.exe -lm
    exit /b !ERRORLEVEL!
)

if exist "%WINGET_GCC_DIR%\gcc.exe" (
    echo [BUILD] Bien dich bang WinLibs gcc...
    set "PATH=%WINGET_GCC_DIR%;%PATH%"
    gcc -O2 -Wall -Wextra -std=c11 -Iinclude !SRCS! -o bin\dijkstra_engine.exe -lm
    exit /b !ERRORLEVEL!
)

if exist "%VS2019_VCVARS%" (
    echo [BUILD] Bien dich bang MSVC cl.exe (Visual Studio 2019)...
    call "%VS2019_VCVARS%" >nul
    cl /nologo /O2 /W3 /utf-8 /Iinclude !SRCS! /Fe:bin\dijkstra_engine.exe /Fo:bin\
    exit /b !ERRORLEVEL!
)

echo [ERROR] Khong tim thay trinh bien dich C (gcc hoac MSVC cl.exe)!
exit /b 1
