$ErrorActionPreference = 'Stop'
$src = $PSScriptRoot
$build = New-Item -ItemType Directory -Path (Join-Path $env:TEMP ([guid]::NewGuid().ToString()))
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
Import-Module (Join-Path $vs 'Common7\Tools\Microsoft.VisualStudio.DevShell.dll')
Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64'
Push-Location -LiteralPath $build.FullName
try {
    cl.exe /nologo /std:c11 /utf-8 /W4 /WX /LD "$src\boot.c" "$src\capture.c" /link /export:boot_capture /out:boot.dll /export:boot_fixture /export:boot_reset /export:boot_route /export:boot_application /export:boot_vector /export:boot_can_entry /export:boot_init_calls /export:boot_timer_start /export:boot_poll /export:boot_jobs /export:boot_scan
    if ($LASTEXITCODE) { throw 'Compile failed' }
    python -B "$src\verify.py" "$($build.FullName)\boot.dll"
    if ($LASTEXITCODE) { throw 'Comparison failed' }
} finally {
    Pop-Location
}
