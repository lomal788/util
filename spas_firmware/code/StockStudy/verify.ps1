$ErrorActionPreference = 'Stop'
$src = $PSScriptRoot
$build = New-Item -ItemType Directory -Path (Join-Path $env:TEMP ([guid]::NewGuid().ToString()))
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
Import-Module (Join-Path $vs 'Common7\Tools\Microsoft.VisualStudio.DevShell.dll')
Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64'
Push-Location -LiteralPath $build.FullName
try {
    cl.exe /nologo /std:c11 /utf-8 /W4 /WX /LD "$src\stock_model.c" /link /out:stock.dll /export:record_slice /export:dcopy /export:sensor_addr /export:minimum /export:bucket /export:space_state /export:candidate /export:mode_hmi /export:debounce /export:button_sample /export:switch_masks /export:indicators /export:hmi_step /export:hmi_cycle /export:display /export:timed /export:display_route /export:display_distances /export:button_events /export:key_class /export:space_calibration /export:space_region /export:space_latch /export:space_error /export:space_window
    if ($LASTEXITCODE) { throw 'Compile failed' }
    python -B "$src\verify_stock.py" "$($build.FullName)\stock.dll"
    if ($LASTEXITCODE) { throw 'Comparison failed' }
} finally {
    Pop-Location
    Write-Output "Build directory $($build.FullName)"
}
