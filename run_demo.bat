@echo off
REM Mo phan mem demo (giao dien Tkinter). Can Python 3.10+ ban chuan tu python.org (co san Tkinter).
REM Neu khong co Python, dung ban dong goi DemoDijkstraHeap.exe (xem README.md).
cd /d "%~dp0"
where pythonw >nul 2>nul
if %errorlevel%==0 (
    start "" pythonw gui\app.py
) else (
    where python >nul 2>nul
    if %errorlevel%==0 (
        python gui\app.py
    ) else (
        echo Khong tim thay Python. Hay cai Python tu python.org hoac dung DemoDijkstraHeap.exe
        pause
    )
)
