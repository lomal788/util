$ErrorActionPreference = 'Stop'
$src = $PSScriptRoot
$build = New-Item -ItemType Directory -Path (Join-Path $env:TEMP ([guid]::NewGuid().ToString()))
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
Import-Module (Join-Path $vs 'Common7\Tools\Microsoft.VisualStudio.DevShell.dll')
Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64'
Push-Location -LiteralPath $build.FullName
try {
    cl.exe /nologo /std:c11 /utf-8 /W4 /WX /LD "$src\spas_more.c" /link /out:stock.dll /export:echo_expand /export:echo_compensate /export:echo_index /export:echo_times10 /export:echo_offset /export:temp_encoded /export:mode_recode /export:mode_group /export:mdps_rx /export:feedback /export:wheel_mean /export:angle_source /export:tx_fields /export:qsin /export:qcos /export:qasin /export:distance16 /export:signed_distance /export:line_xy /export:arc_xy /export:reference_point /export:mdps_frame /export:temp_frame /export:error_terms /export:limit_step /export:shadow_step /export:selection_event /export:display_fields /export:load_record /export:control_cycle
    if ($LASTEXITCODE) { throw 'Compile failed' }
    python -B "$src\verify_more.py" "$($build.FullName)\stock.dll"
    if ($LASTEXITCODE) { throw 'Comparison failed' }
} finally {
    Pop-Location
    Write-Output "Build directory $($build.FullName)"
}
