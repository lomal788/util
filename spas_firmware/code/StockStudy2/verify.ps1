$ErrorActionPreference = 'Stop'
$src = $PSScriptRoot
$build = New-Item -ItemType Directory -Path (Join-Path $env:TEMP ([guid]::NewGuid().ToString()))
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
Import-Module (Join-Path $vs 'Common7\Tools\Microsoft.VisualStudio.DevShell.dll')
Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64'
Push-Location -LiteralPath $build.FullName
try {
    cl.exe /nologo /std:c11 /DSPAS_ISOLATED_TEST /utf-8 /W4 /WX /LD "$src\spas_more.c" "$src\flow.c" "$src\choices.c" "$src\..\StockStudy4\odometry.c" "$src\..\Boot\capture.c" "$src\..\CanCore\ultrasound.c" /link /export:follow_boot /export:follow_commit /export:gap_test /export:boot_capture /export:spas_xirq_snapshot /export:peripheral_panel /export:peripheral_exec /export:peripheral_apply /export:decision_exec /export:decision_field /export:origin_gc /export:origin_lookup /export:origin_exec /export:source_route /export:source_gate /export:source_input /export:source_replicate /export:source_finish /export:source_frame /export:source_setting /export:source_task /export:source_shadow /export:source_crc /export:source_prepare /export:source_record /export:source_step /export:source_cursor /export:choices_limit /export:choices_fit /export:choices_reference /export:choices_rx /export:choices_cluster_flags /export:choices_unpack /export:choices_vote /export:choices_poll /export:choices_queue /export:flow_profile /export:flow_reference /export:flow_primary_copy /export:flow_other_copy /export:flow_slot5 /export:flow_switch /export:flow_track /export:flow_route /export:flow_calibrate /export:flow_fit_seed /export:flow_second_arc /export:flow_join /export:flow_mdps /export:flow_parking /out:stock.dll /export:echo_expand /export:echo_compensate /export:echo_index /export:echo_times10 /export:echo_offset /export:temp_encoded /export:mode_recode /export:mode_group /export:mdps_rx /export:feedback /export:wheel_mean /export:angle_source /export:tx_fields /export:qsin /export:qcos /export:qasin /export:distance16 /export:signed_distance /export:line_xy /export:arc_xy /export:reference_point /export:mdps_frame /export:temp_frame /export:error_terms /export:limit_step /export:shadow_step /export:selection_event /export:display_fields /export:load_record /export:control_cycle /export:control_from_ram
    if ($LASTEXITCODE) { throw 'Compile failed' }
    python -B "$src\verify_more.py" "$($build.FullName)\stock.dll"
    if ($LASTEXITCODE) { throw 'Comparison failed' }
} finally {
    Pop-Location
    Write-Output "Build directory $($build.FullName)"
}
