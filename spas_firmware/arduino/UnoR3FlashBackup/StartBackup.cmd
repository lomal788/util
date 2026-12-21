@echo off
setlocal
cd /d "%~dp0" || exit /b 1
chcp 65001 >nul
set "PYTHONUTF8=1"
python -B "%~dp0backup.py" --port COM3
set "result=%errorlevel%"
echo.
pause
exit /b %result%
