$ErrorActionPreference = 'Stop'
$src = $PSScriptRoot
$build = New-Item -ItemType Directory -Path (Join-Path $env:TEMP ([guid]::NewGuid().ToString()))
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
Import-Module (Join-Path $vs 'Common7\Tools\Microsoft.VisualStudio.DevShell.dll')
Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64'
Push-Location -LiteralPath $build.FullName
try {
    cl.exe /nologo /std:c11 /utf-8 /W4 /WX /LD "$src\diagnostic.c" /link /out:diag.dll /export:profile_report /export:profile_status_nibble /export:test_flag /export:profile_reset /export:evaluate_cycle /export:refresh_inputs /export:inspect_event /export:pwm_snapshot
    if ($LASTEXITCODE) {throw 'compile error'}
    python -B "$src\verify.py" "$($build.FullName)\diag.dll"
    if ($LASTEXITCODE) {throw 'differential verification error'}
} finally {
    Pop-Location
    Write-Output "Build directory $($build.FullName)"
}

