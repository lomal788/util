# Ghidra 프로젝트와 저장소 파일을 동기화한다.
#   -Export   Ghidra 의 이름 → config/symbols.csv
#   -Import   config/symbols.csv → Ghidra 이름
#   -Headers  include/**/*.h → Ghidra 타입, 함수 프로토타입, 전역 변수 타입
#   -ProjectDir  Ghidra 프로젝트 폴더 (기본: ghidra/)
# 여러 개를 함께 주면 Import, Headers, Export 순서로 실행한다. 아무것도 안 주면 -Headers -Export.
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools/ghidra/sync.ps1 -Headers -Export
#
# Ghidra GUI 에서 프로젝트를 열어 둔 상태에서는 잠금 때문에 실행할 수 없다. 그때는 GUI 의 Script Manager 에
# tools/ghidra 를 스크립트 폴더로 추가하고 SpasImportHeaders / SpasExportSymbols 를 직접 실행한다.
param(
    [switch]$Export,
    [switch]$Import,
    [switch]$Headers,
    [string]$ProjectDir = '',
    [string]$Ghidra = $(if ($env:GHIDRA_INSTALL_DIR) { $env:GHIDRA_INSTALL_DIR } else { 'E:\programming\python\elencia\pylancia\ghidra' })
)
$ErrorActionPreference = 'Stop'
if (!($Export -or $Import -or $Headers)) { $Headers = $true; $Export = $true }
$root = Resolve-Path (Join-Path $PSScriptRoot '..\..')
$projDir = if ($ProjectDir) { $ProjectDir } else { Join-Path $root 'ghidra' }
if (!(Test-Path (Join-Path $projDir 'SPAS.gpr'))) { throw "Ghidra project not found. Run tools/ghidra/make_project.ps1 first." }
$headless = Join-Path $Ghidra 'support\analyzeHeadless.bat'

$scripts = @()
if ($Import) { $scripts += '-postScript', 'SpasImportSymbols.java' }
if ($Headers) { $scripts += '-postScript', 'SpasImportHeaders.java' }
if ($Export) { $scripts += '-postScript', 'SpasExportSymbols.java' }

$log = Join-Path $projDir 'sync.log'
if (Test-Path $log) { Remove-Item $log }
# 네이티브 명령의 stderr 를 로그로 돌릴 때 PowerShell 5.1 이 오류로 취급하지 않게 한다
$ErrorActionPreference = 'Continue'
& $headless $projDir SPAS -process P-Flash.bin -noanalysis -scriptPath $PSScriptRoot @scripts *> $log
$code = $LASTEXITCODE
$ErrorActionPreference = 'Stop'
if ($code) { throw "analyzeHeadless failed: $code, see $log" }
if (Select-String -Path $log -Pattern 'SCRIPT ERROR|Exception|\.java:\d+: error' -Quiet) { throw "Ghidra script failed, see $log" }
Get-Content $log | Select-String 'Spas\w+\.java>'
