@echo off
chcp 65001 >nul
setlocal
title 유튜브 라이브 녹화
set "OUT=C:\Users\lomal\Videos\yt_live"

echo ============================================================
echo   유튜브 라이브 녹화
echo ============================================================
echo.
echo   - 방송 맨 처음부터 받아서 현재 시점까지 따라잡은 뒤,
echo     방송이 끝날 때까지 계속 녹화합니다.
echo   - 방송이 끝나면 영상과 소리를 자동으로 합쳐 파일 하나로 만듭니다.
echo   - 끝나기 전에 이 창을 닫으면 합쳐지지 않습니다. 그대로 두세요.
echo   - 저장 위치: %OUT%
echo.

set "URL=%*"
:ask
if not defined URL set /p "URL=방송 주소를 붙여 넣고 Enter 를 누르세요: "
if not defined URL goto ask
set "URL=%URL:"=%"
if not defined URL goto ask

echo.
echo ------------------------------------------------------------
echo   다운로드 중입니다. 방송이 끝날 때까지 기다려 주세요.
echo   아래에 진행 상황이 표시됩니다.
echo ------------------------------------------------------------
echo.

"%~dp0yt-dlp.exe" --live-from-start --js-runtimes node --ffmpeg-location "%~dp0ffmpeg" -P "%OUT%" "%URL%"
set "RC=%errorlevel%"

echo.
echo ------------------------------------------------------------
if "%RC%"=="0" goto done
echo   [실패] 녹화 중 오류가 났습니다. 위 메시지를 확인하세요.
goto end
:done
echo   [완료] 녹화가 끝났습니다.
echo   저장 위치: %OUT%
:end
echo ------------------------------------------------------------
echo.
pause
