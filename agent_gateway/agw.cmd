@echo off
rem agw - coding-agent launcher: Claude Code / OpenCode / Codex CLI  x  OpenGateway / OpenRouter / custom gateway.
rem Temporary launcher - does not edit your normal agent settings or config files.
rem Usage:  agw [agent args...]     First arg /y = skip all menus and run with saved settings
rem Saved settings: agw.cfg next to this file.  Model picker: agw-models.ps1
rem NOTE: keep this file ASCII-only (non-ASCII text breaks cmd parsing).
setlocal EnableDelayedExpansion

set "CFG=%~dp0agw.cfg"
set "PICKFILE=%TEMP%\agw-pick.txt"
set "OCFG=%TEMP%\agw-opencode.json"
set "SAVEVARS=AGENT PROVIDER WORKDIR CUSTOM_URL MODEL_CLAUDE_OPENGATEWAY MODEL_CLAUDE_OPENROUTER MODEL_CLAUDE_CUSTOM MODEL_OPENCODE_OPENGATEWAY MODEL_OPENCODE_OPENROUTER MODEL_OPENCODE_CUSTOM MODEL_CODEX_OPENGATEWAY MODEL_CODEX_OPENROUTER MODEL_CODEX_CUSTOM"
set "SKIP="
set "ARGS=%*"
if /i "%~1"=="/y" (
  set "SKIP=1"
  set "ARGS="
  for /f "tokens=1,* delims= " %%a in ("%*") do set "ARGS=%%b"
)

rem ---- defaults + saved settings ----
set "AGENT=claude"
set "PROVIDER=opengateway"
set "WORKDIR=-"
set "CUSTOM_URL=-"
set "MODEL_CLAUDE_OPENGATEWAY=amazon/ergo-1.0-ultrafast"
set "MODEL_CLAUDE_OPENROUTER=-"
set "MODEL_CLAUDE_CUSTOM=-"
set "MODEL_OPENCODE_OPENGATEWAY=amazon/ergo-1.0-ultrafast"
set "MODEL_OPENCODE_OPENROUTER=-"
set "MODEL_OPENCODE_CUSTOM=-"
set "MODEL_CODEX_OPENGATEWAY=amazon/ergo-1.0-ultrafast"
set "MODEL_CODEX_OPENROUTER=-"
set "MODEL_CODEX_CUSTOM=-"
if exist "%CFG%" (
  for /f "usebackq tokens=1,* delims==" %%A in ("%CFG%") do set "%%A=%%B"
)
for %%V in (%SAVEVARS%) do if "!%%V!"=="-" set "%%V="

call :refresh

if defined SKIP goto run

rem =====================================================
rem  MAIN MENU
rem =====================================================
:main
call :summary
echo   [1] Run
echo   [2] Change settings
echo   [Q] Quit
choice /c 12Q /n /m "Select: "
if errorlevel 3 exit /b 0
if errorlevel 2 goto settings
goto prerun

rem =====================================================
rem  RUN: keep the workspace or pick another one (this run only)
rem =====================================================
:prerun
echo.
echo   Workspace for this run: !WD_SHOW!
echo   [1] Use this workspace
echo   [2] Use a different folder (this run only)
echo   [B] Back
choice /c 12B /n /m "Select: "
if errorlevel 3 goto main
if errorlevel 2 goto prerun_other
goto run

:prerun_other
set "IN="
set /p "IN=Folder path (Enter = cancel, - = current folder): "
if defined IN for /f "tokens=*" %%t in ("!IN!") do set "IN=%%t"
if not defined IN goto prerun
set "IN=!IN:"=!"
if "!IN!"=="-" (
  set "WORKDIR="
) else (
  set "WORKDIR=!IN!"
)
call :checkdir
goto run

rem =====================================================
rem  SETTINGS MENU: pick a number, edit only that item
rem =====================================================
:settings
call :summary
echo   Change which item?
echo   [1] Agent       (Claude Code / OpenCode / Codex CLI)
echo   [2] Provider    (OpenGateway / OpenRouter / Custom)
echo   [3] Model
echo   [4] Workspace
echo   [5] API key
echo   [B] Back
choice /c 12345B /n /m "Select: "
if errorlevel 6 goto main
if errorlevel 5 goto ed_key
if errorlevel 4 goto ed_dir
if errorlevel 3 goto ed_model
if errorlevel 2 goto ed_prov
goto ed_agent

rem ---- agent ----
:ed_agent
echo.
echo   Agent:
echo   [1] Claude Code   (Anthropic Messages API)
echo   [2] OpenCode      (OpenAI Chat Completions API)
echo   [3] Codex CLI     (OpenAI Responses API)
echo   [B] Back
choice /c 123B /n /m "Select: "
if errorlevel 4 goto settings
if errorlevel 3 (set "AGENT=codex"& goto agent_done)
if errorlevel 2 (set "AGENT=opencode"& goto agent_done)
set "AGENT=claude"
:agent_done
call :refresh
call :savecfg
echo   Agent set to !A_NAME!.
if not defined MODEL echo   No model chosen for !A_NAME! on !P_NAME! yet - use [3] Model.
goto settings

rem ---- provider ----
:ed_prov
echo.
echo   Provider:
echo   [1] OpenGateway   (https://apis.opengateway.ai)
echo   [2] OpenRouter    (https://openrouter.ai/api)
echo   [3] Custom        (any compatible base URL)
echo   [B] Back
choice /c 123B /n /m "Select: "
if errorlevel 4 goto settings
if errorlevel 3 goto ed_prov_custom
if errorlevel 2 (
  set "PROVIDER=openrouter"
) else (
  set "PROVIDER=opengateway"
)
goto prov_done

:ed_prov_custom
set "IN="
set /p "IN=Base URL, no /v1 at the end (Enter = cancel) [!CUSTOM_URL!]: "
if defined IN for /f "tokens=*" %%t in ("!IN!") do set "IN=%%t"
if not defined IN goto ed_prov
set "IN=!IN:"=!"
set "CUSTOM_URL=!IN!"
set "PROVIDER=custom"

:prov_done
call :refresh
call :savecfg
echo   Provider set to !P_NAME!.
if not defined MODEL echo   No model chosen for !A_NAME! on !P_NAME! yet - use [3] Model.
if not defined KEY echo   No API key found for this provider - use [5] API key.
goto settings

rem ---- model ----
:ed_model
echo.
echo   Model for !A_NAME! on !P_NAME!  (current: !MODEL!)
echo   [1] Pick from the provider's model list
echo   [2] Type a model ID
echo   [B] Back
choice /c 12B /n /m "Select: "
if errorlevel 3 goto settings
if errorlevel 2 goto ed_model_type
if exist "%PICKFILE%" del "%PICKFILE%" >nul 2>&1
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0agw-models.ps1" -Url "!P_MODELS!" -Out "%PICKFILE%" !P_NEEDARG!
set "IN="
if exist "%PICKFILE%" set /p "IN="<"%PICKFILE%"
if defined IN (
  call :setmodel
  echo   Model saved: !MODEL!
) else (
  echo   No model selected.
)
goto settings

:ed_model_type
set "IN="
set /p "IN=Model ID (Enter = cancel): "
if defined IN for /f "tokens=*" %%t in ("!IN!") do set "IN=%%t"
if defined IN (
  set "IN=!IN:"=!"
  call :setmodel
  echo   Model saved: !MODEL!
)
goto settings

rem ---- workspace ----
:ed_dir
set "IN="
set /p "IN=New workspace folder (Enter = cancel, - = current folder): "
if defined IN for /f "tokens=*" %%t in ("!IN!") do set "IN=%%t"
if defined IN (
  set "IN=!IN:"=!"
  if "!IN!"=="-" (
    set "WORKDIR="
  ) else (
    set "WORKDIR=!IN!"
  )
  call :checkdir
  call :savecfg
  echo   Workspace saved.
)
goto settings

rem ---- api key (stored per provider as a user environment variable) ----
:ed_key
set "IN="
set /p "IN=New API key for !P_NAME! (Enter = cancel): "
if defined IN for /f "tokens=*" %%t in ("!IN!") do set "IN=%%t"
if defined IN (
  set "IN=!IN:"=!"
  set "%P_KEYVAR%=!IN!"
  setx %P_KEYVAR% "!IN!" >nul
  call :loadkey
  echo   API key saved as user environment variable %P_KEYVAR%.
)
goto settings

rem =====================================================
rem  SUBROUTINES
rem =====================================================
:refresh
call :loadprov
call :loadkey
exit /b 0

:loadprov
set "ATAG=CLAUDE"
set "A_NAME=Claude Code"
set "A_EXE=claude"
set "A_NEED=messages"
if /i "!AGENT!"=="opencode" call :ag_opencode
if /i "!AGENT!"=="codex" call :ag_codex
set "PTAG=OPENGATEWAY"
set "P_NAME=OpenGateway"
set "P_URL=https://apis.opengateway.ai"
set "P_MODELS=https://apis.opengateway.ai/v1/models"
set "P_NEEDARG=-Need !A_NEED!"
if /i "!PROVIDER!"=="openrouter" call :prov_or
if /i "!PROVIDER!"=="custom" call :prov_custom
set "P_OAI=!P_URL!/v1"
set "P_KEYVAR=%PTAG%_API_KEY"
set "MODEL=!MODEL_%ATAG%_%PTAG%!"
exit /b 0

:ag_opencode
set "ATAG=OPENCODE"
set "A_NAME=OpenCode"
set "A_EXE=opencode"
set "A_NEED=chat_completions"
exit /b 0

:ag_codex
set "ATAG=CODEX"
set "A_NAME=Codex CLI"
set "A_EXE=codex"
set "A_NEED=responses"
exit /b 0

:prov_or
set "PTAG=OPENROUTER"
set "P_NAME=OpenRouter"
set "P_URL=https://openrouter.ai/api"
set "P_MODELS=https://openrouter.ai/api/v1/models"
set "P_NEEDARG="
exit /b 0

:prov_custom
set "PTAG=CUSTOM"
set "P_NAME=Custom"
set "P_URL=!CUSTOM_URL!"
set "P_MODELS=!CUSTOM_URL!/v1/models"
set "P_NEEDARG="
exit /b 0

:loadkey
set "KEY=!%P_KEYVAR%!"
if defined KEY exit /b 0
for /f "tokens=2,*" %%A in ('reg query "HKCU\Environment" /v %P_KEYVAR% 2^>nul ^| findstr /i "%P_KEYVAR%"') do set "KEY=%%B"
exit /b 0

:setmodel
set "MODEL=!IN!"
set "MODEL_%ATAG%_%PTAG%=!IN!"
call :savecfg
exit /b 0

:summary
set "WD_SHOW=!WORKDIR!"
if not defined WORKDIR set "WD_SHOW=[current folder] %CD%"
set "KM=NOT SET"
if defined KEY (
  set "K=!KEY!"
  if "!K:~12,1!"=="" (
    set "KM=set [short key - check it]"
  ) else (
    set "KM=!K:~0,4!****!K:~-4!"
  )
)
set "MD_SHOW=!MODEL!"
if not defined MODEL set "MD_SHOW=NOT SET"
echo.
echo ==================================================
echo   agw  current settings
echo ==================================================
echo   Agent     : !A_NAME!
echo   Provider  : !P_NAME!  [!P_URL!]
echo   Model     : !MD_SHOW!
echo   Workspace : !WD_SHOW!
echo   API key   : !KM!  [!P_KEYVAR!]
echo ==================================================
exit /b 0

:checkdir
if not defined WORKDIR exit /b 0
if exist "!WORKDIR!\" exit /b 0
echo   Folder does not exist: !WORKDIR!
choice /c YN /n /m "  Create it? [Y/N]: "
if errorlevel 2 (
  set "WORKDIR="
  echo   Using the current folder instead.
) else (
  mkdir "!WORKDIR!"
)
exit /b 0

:savecfg
(
  for %%V in (%SAVEVARS%) do (
    if defined %%V (echo %%V=!%%V!) else echo %%V=-
  )
) > "%CFG%"
exit /b 0

rem =====================================================
rem  RUN
rem =====================================================
:run
if not defined KEY (
  echo [agw] No API key for !P_NAME!. Run without /y, open [2] Change settings, then [5] API key.
  exit /b 1
)
if not defined MODEL (
  echo [agw] No model chosen for !A_NAME! on !P_NAME!. Run without /y, open [2] Change settings, then [3] Model.
  exit /b 1
)
if "!P_URL!"=="" (
  echo [agw] No base URL set for the custom provider.
  exit /b 1
)
where !A_EXE! >nul 2>&1
if errorlevel 1 (
  echo [agw] "!A_EXE!" was not found in PATH. Install !A_NAME! first.
  exit /b 1
)
if defined WORKDIR (
  if not exist "!WORKDIR!\" (
    echo [agw] Workspace folder not found: !WORKDIR!
    exit /b 1
  )
  cd /d "!WORKDIR!"
)

echo [agw] agent=!A_NAME! provider=!P_NAME! model=!MODEL! dir=%CD%
if /i "!AGENT!"=="opencode" goto run_opencode
if /i "!AGENT!"=="codex" goto run_codex

rem ---- Claude Code: Anthropic Messages API ----
rem Claude Code must not send a real Anthropic key to a third-party gateway
set "ANTHROPIC_API_KEY="
set "ANTHROPIC_BASE_URL=!P_URL!"
set "ANTHROPIC_AUTH_TOKEN=!KEY!"
set "ANTHROPIC_MODEL=!MODEL!"
set "ANTHROPIC_DEFAULT_OPUS_MODEL=!MODEL!"
set "ANTHROPIC_DEFAULT_SONNET_MODEL=!MODEL!"
set "ANTHROPIC_DEFAULT_HAIKU_MODEL=!MODEL!"
set "CLAUDE_CODE_SUBAGENT_MODEL=!MODEL!"
call claude !ARGS!
endlocal
exit /b

rem ---- OpenCode: temporary config file, key passed through the environment (never written to the file) ----
:run_opencode
set "AGW_KEY=!KEY!"
(
  echo {
  echo   "$schema": "https://opencode.ai/config.json",
  echo   "model": "agw/!MODEL!",
  echo   "provider": {
  echo     "agw": {
  echo       "npm": "@ai-sdk/openai-compatible",
  echo       "name": "!P_NAME!",
  echo       "options": { "baseURL": "!P_OAI!", "apiKey": "{env:AGW_KEY}" },
  echo       "models": { "!MODEL!": { "name": "!MODEL!" } }
  echo     }
  echo   }
  echo }
) > "%OCFG%"
set "OPENCODE_CONFIG=%OCFG%"
call opencode !ARGS!
endlocal
exit /b

rem ---- Codex CLI: one-off -c overrides, nothing written to ~/.codex ----
:run_codex
set "AGW_KEY=!KEY!"
call codex -c "model_provider=\"agw\"" -c "model=\"!MODEL!\"" -c "model_providers.agw.name=\"!P_NAME!\"" -c "model_providers.agw.base_url=\"!P_OAI!\"" -c "model_providers.agw.env_key=\"AGW_KEY\"" -c "model_providers.agw.wire_api=\"responses\"" !ARGS!
endlocal
exit /b
