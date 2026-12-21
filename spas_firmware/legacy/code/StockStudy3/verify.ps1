$ErrorActionPreference = 'Stop'
$src = $PSScriptRoot
$build = New-Item -ItemType Directory -Path (Join-Path $env:TEMP ([guid]::NewGuid().ToString()))
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
Import-Module (Join-Path $vs 'Common7\Tools\Microsoft.VisualStudio.DevShell.dll')
Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64'
Push-Location -LiteralPath $build.FullName
try {
    cl.exe /nologo /std:c11 /fp:strict /utf-8 /W4 /WX /LD "$src\search.c" /link /out:stock.dll /export:search_candidates /export:search_calibrate /export:selection_step /export:mode_dispatch /export:wheel_filter /export:search_wheel_receive /export:edge_event /export:edge_spans /export:gap_width
    if ($LASTEXITCODE) { throw 'Compile failed' }
    python -B "$src\verify.py" "$($build.FullName)\stock.dll"
    if ($LASTEXITCODE) { throw 'Comparison failed' }
} finally {
    Pop-Location
    Write-Output "Build directory $($build.FullName)"
}



