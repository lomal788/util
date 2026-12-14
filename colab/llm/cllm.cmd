@echo off
rem cllm launcher: runs cllm.ps1 next to this file. Keep this file ASCII-only.
rem   cllm.cmd           menu
rem   cllm.cmd /y [args] start with saved settings, extra args go to the agent
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0cllm.ps1" %*
