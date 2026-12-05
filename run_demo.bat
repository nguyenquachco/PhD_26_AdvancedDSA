@echo off
setlocal
if not exist bin\dijkstra_engine.exe (
    call build.bat
    if %ERRORLEVEL% NEQ 0 exit /b %ERRORLEVEL%
)
python ui\app.py
