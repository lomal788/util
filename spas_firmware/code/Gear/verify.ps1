$ErrorActionPreference = 'Stop'
$src = $PSScriptRoot
$build = New-Item -ItemType Directory -Path (Join-Path $env:TEMP ([guid]::NewGuid().ToString()))
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
Import-Module (Join-Path $vs 'Common7\Tools\Microsoft.VisualStudio.DevShell.dll')
Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64'
Push-Location -LiteralPath $build.FullName
try {
    cl.exe /nologo /std:c11 /W4 /WX "$src\spas_gear.c" "$src\test_gear.c"
    if ($LASTEXITCODE) { throw 'Compile failed' }
    .\spas_gear.exe
    if ($LASTEXITCODE) { throw 'C regression failed' }
    link.exe /nologo /dll /out:gear.dll spas_gear.obj /export:gear_get /export:gear_class /export:gear_receive /export:gear_tick /export:reverse_get /export:direction_mode2 /export:direction_mode3 /export:gear_branch_b395 /export:gear_bit_ab82 /export:wheel_receive /export:field_47f /export:predicate_a37c /export:field_4f1 /export:field_580
    if ($LASTEXITCODE) { throw 'DLL link failed' }
    python -B "$src\compare_gear.py" "$($build.FullName)\gear.dll"
    if ($LASTEXITCODE) { throw 'Binary comparison failed' }
} finally {
    Pop-Location
    Write-Output "Build directory $($build.FullName)"
}
