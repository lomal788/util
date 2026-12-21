$ErrorActionPreference = 'Stop'
$src = $PSScriptRoot
$build = New-Item -ItemType Directory -Path (Join-Path $env:TEMP ([guid]::NewGuid().ToString()))
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
Import-Module (Join-Path $vs 'Common7\Tools\Microsoft.VisualStudio.DevShell.dll')
Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64'
Push-Location -LiteralPath $build.FullName
try {
    cl.exe /nologo /std:c11 /DSPAS_NET_PROBE /utf-8 /fp:strict /W4 /WX /LD "$src\can_core.c" "$src\network.c" "$src\records.c" "$src\faults.c" "$src\..\StockStudy2\choices.c" "$src\..\StockStudy2\flow.c" "$src\..\Boot\capture.c" "$src\ultrasound.c" "$src\..\Gear\spas_gear.c" "$src\..\StockStudy2\spas_more.c" "$src\..\StockStudy3\search.c" "$src\..\StockStudy4\odometry.c" "$src\..\DiagnosticStudy\diagnostic.c" /link /export:control_from_ram /export:spas_dtc_select /export:spas_dtc_read /export:spas_item44 /export:spas_fault_65 /export:spas_fault_66 /export:spas_fault_rule /export:spas_fault_input /export:spas_fault_cycle /export:spas_fault_references /export:spas_fault_tick_row /export:spas_fragment /export:spas_access_rejection /export:spas_net_mode /export:spas_net_pending /export:spas_net_transition /export:spas_net_match /export:spas_net_service_target /export:spas_net_subtarget /export:spas_net_diag /export:network_exec /export:net_event /export:net_probe /export:spas_net_irq /export:spas_net_clocks /export:spas_net_panel /export:spas_net_run /export:spas_net_rx /export:spas_net_done /export:spas_net_fast /export:spas_net_slow /export:spas_core /export:spas_tx_912 /export:spas_rx_914 /export:spas_echo_route /out:core.dll
    if ($LASTEXITCODE) { throw 'Compile failed' }
    python -B "$src\verify.py" "$($build.FullName)\core.dll"
    if ($LASTEXITCODE) { throw 'Comparison failed' }
} finally {
    Pop-Location
}
