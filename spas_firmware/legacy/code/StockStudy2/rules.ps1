$ErrorActionPreference='Stop'
$src=$PSScriptRoot
$build=New-Item -ItemType Directory -Path (Join-Path $env:TEMP ([guid]::NewGuid().ToString()))
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
Import-Module (Join-Path $vs 'Common7\Tools\Microsoft.VisualStudio.DevShell.dll')
Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64'
Push-Location -LiteralPath $build.FullName
try {
    cl.exe /nologo /std:c11 /utf-8 /W4 /WX /LD "$src\candidate_rules.c" "$src\choices.c" "$src\spas_more.c" "$src\flow.c" "$src\..\StockStudy4\odometry.c" /link /export:follow_boot /export:follow_commit /export:source_setting /export:source_task /export:choices_unpack /export:peripheral_panel /export:mode_recode /export:candidate_rule /out:rules.dll
    if($LASTEXITCODE){throw 'C compile failed'}
    python -B "$src\verify_rules.py" "$($build.FullName)\rules.dll"
    if($LASTEXITCODE){throw 'Rules failed'}
    python -B "$src\verify_persistent_modes.py" "$($build.FullName)\rules.dll"
    if($LASTEXITCODE){throw 'Reload comparison failed'}
} finally {Pop-Location}

