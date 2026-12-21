param([switch]$Full)
$ErrorActionPreference='Stop'
$base=$PSScriptRoot
$build=Join-Path $base 'build'
$oldUTF=$env:PYTHONUTF8
Push-Location $base
try {
    $env:PYTHONUTF8='1'
    python -B check_inputs.py
    if ($LASTEXITCODE) { throw 'Backup check failed' }
    $vs=& "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if (!$vs) { throw 'Visual Studio x64 C++ Build Tools required' }
    Import-Module (Join-Path $vs 'Common7\Tools\Microsoft.VisualStudio.DevShell.dll')
    Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64'
    New-Item -ItemType Directory -Force -Path $build | Out-Null
    Set-Location -LiteralPath $build
    $files=@('Gear/spas_gear','StockStudy/stock_model','StockStudy2/spas_more','StockStudy2/flow','StockStudy2/choices','StockStudy3/search','StockStudy4/odometry','DiagnosticStudy/diagnostic','SensorMap/sensor_display','DFlashView/spas_dflash','Boot/boot','Boot/capture','CanCore/can_core','CanCore/ultrasound','CanCore/network','CanCore/records','CanCore/faults')
    $sources=$files | ForEach-Object { Join-Path $base "$_.c" }
    $objects=$files | ForEach-Object { (Split-Path $_ -Leaf)+'.obj' }
    cl.exe /nologo /c /std:c11 /utf-8 /fp:strict /W4 /WX /D_CRT_SECURE_NO_WARNINGS @sources "$base/check_model.c"
    if ($LASTEXITCODE) { throw 'C build failed' }
    lib.exe /nologo /out:spas_model.lib @objects
    if ($LASTEXITCODE) { throw 'Static library build failed' }
    link.exe /nologo /out:check_model.exe check_model.obj spas_model.lib
    if ($LASTEXITCODE) { throw 'Integration link failed' }
    .\check_model.exe "$base/input/P-Flash.bin" "$base/input/D-Flash.bin"
    if ($LASTEXITCODE) { throw 'Integration test failed' }
    if ($Full) {
        Set-Location -LiteralPath $base
        foreach ($test in @('verify_390.py','SensorMap/verify.py','CanCore/tables.py','Coverage/measure.py')) {
            python -B $test
            if ($LASTEXITCODE) { throw "Failed $test" }
        }
    }
    Write-Output 'PASS offline model, Windows x64'
} finally {
    $env:PYTHONUTF8=$oldUTF
    Pop-Location
}
