$ErrorActionPreference = 'Stop'
$src = $PSScriptRoot
$build = New-Item -ItemType Directory -Path (Join-Path $env:TEMP ([guid]::NewGuid().ToString()))
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
Import-Module (Join-Path $vs 'Common7\Tools\Microsoft.VisualStudio.DevShell.dll')
Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64'
Push-Location -LiteralPath $build.FullName
try {
    cl.exe /nologo /std:c11 /utf-8 /W4 /WX /LD "$src\odometry.c" /link /out:stock.dll /export:odo_init /export:odo_receive /export:odo_delta /export:odo_buffer /export:odo_motion /export:odo_pose
    if ($LASTEXITCODE) { throw 'Compile failed' }
    Write-Output "Build directory $($build.FullName)"
    cl.exe /nologo /std:c11 /utf-8 /W4 /WX /D_CRT_SECURE_NO_WARNINGS "$src\odometry.c" "$src\example.c" /Fe:example.exe
    if ($LASTEXITCODE) {throw 'Demo compile failed'}
    python -B "$src\verify.py" "$($build.FullName)\stock.dll"
    if ($LASTEXITCODE) { throw 'Comparison failed' }
    .\example.exe "$src\..\input\P-Flash.bin" | Set-Content -LiteralPath "$($build.FullName)\straight.csv" -Encoding ascii
    if ($LASTEXITCODE) {throw 'Demo check failed'}
} finally {
    Pop-Location
    Write-Output "Build directory $($build.FullName)"
}







