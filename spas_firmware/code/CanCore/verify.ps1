$ErrorActionPreference = 'Stop'
$src = $PSScriptRoot
$build = New-Item -ItemType Directory -Path (Join-Path $env:TEMP ([guid]::NewGuid().ToString()))
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
Import-Module (Join-Path $vs 'Common7\Tools\Microsoft.VisualStudio.DevShell.dll')
Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64'
Push-Location -LiteralPath $build.FullName
try {
    cl.exe /nologo /std:c11 /utf-8 /fp:strict /W4 /WX /LD "$src\can_core.c" "$src\ultrasound.c" "$src\..\Gear\spas_gear.c" "$src\..\StockStudy2\spas_more.c" "$src\..\StockStudy3\search.c" "$src\..\StockStudy4\odometry.c" /link /export:spas_core /export:spas_echo_route /out:core.dll
    if ($LASTEXITCODE) { throw 'Compile failed' }
    python -B "$src\verify.py" "$($build.FullName)\core.dll"
    if ($LASTEXITCODE) { throw 'Comparison failed' }
} finally {
    Pop-Location
}
