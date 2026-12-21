# Ghidra 프로젝트 ghidra/SPAS.gpr 를 새로 만든다 (기존 프로젝트의 같은 프로그램은 덮어쓴다).
# Ghidra 에서 붙인 이름은 config/symbols.csv 로 복원되므로, 다시 만들기 전에 sync.ps1 -Export 로 내보내 둔다.
# 순서: 메모리·규약 설정 → 자동 분석 → 함수 탐색 → 이름 복원 → 호출 규약·파라미터 식별 → 헤더 타입 적용
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools/ghidra/make_project.ps1 [-Ghidra <Ghidra 설치 폴더>]
param(
    [string]$Ghidra = $(if ($env:GHIDRA_INSTALL_DIR) { $env:GHIDRA_INSTALL_DIR } else { 'E:\programming\python\elencia\pylancia\ghidra' })
)
$ErrorActionPreference = 'Stop'
$root = Resolve-Path (Join-Path $PSScriptRoot '..\..')
$scripts = $PSScriptRoot
$projDir = Join-Path $root 'ghidra'
New-Item -ItemType Directory -Force -Path $projDir | Out-Null
$headless = Join-Path $Ghidra 'support\analyzeHeadless.bat'
if (!(Test-Path $headless)) { throw "analyzeHeadless.bat not found: $headless" }

$log = Join-Path $projDir 'make_project.log'
if (Test-Path $log) { Remove-Item $log }
# 네이티브 명령의 stderr 를 로그로 돌릴 때 PowerShell 5.1 이 오류로 취급하지 않게 한다
$ErrorActionPreference = 'Continue'
& $headless $projDir SPAS `
    -import (Join-Path $root 'org\P-Flash.bin') -overwrite `
    -processor 'HCS-12X:BE:24:default' -cspec default `
    -loader BinaryLoader -loader-baseAddr 0x780000 `
    -scriptPath $scripts `
    -preScript SpasSetup.java `
    -postScript SpasDiscover.java `
    -postScript SpasPageContext.java `
    -postScript SpasImportSymbols.java `
    -postScript SpasCallConv.java `
    -postScript SpasImportHeaders.java *> $log
$code = $LASTEXITCODE
$ErrorActionPreference = 'Stop'
if ($code) { throw "analyzeHeadless failed: $code, see $log" }
# analyzeHeadless 는 스크립트가 실패해도 0 을 돌려주므로 로그로 확인한다
if (Select-String -Path $log -Pattern 'SCRIPT ERROR|Exception|\.java:\d+: error' -Quiet) { throw "Ghidra script failed, see $log" }
Get-Content $log | Select-String 'Spas\w+\.java>'
