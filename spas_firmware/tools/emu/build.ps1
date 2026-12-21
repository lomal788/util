# emu_s12x 를 build/emu/ 에 빌드한다: 실행기 emu_run.exe, Python(ctypes) 검증용 emu_s12x.dll.
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools/emu/build.ps1            # gcc (기본, MSYS2 mingw64)
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools/emu/build.ps1 -Cc msvc   # Visual Studio 2022 Build Tools(x64)
# PlatformIO native 환경(platformio.ini env:native)도 같은 lib/emu_s12x 를 gcc 로 빌드한다.
param([ValidateSet('gcc', 'msvc')][string]$Cc = 'gcc')
$ErrorActionPreference = 'Stop'
$root = Resolve-Path (Join-Path $PSScriptRoot '..\..')
$out = Join-Path $root 'build\emu'
New-Item -ItemType Directory -Force $out | Out-Null

$lib = Join-Path $root 'lib\emu_s12x'
$libsrc = @(Get-ChildItem -Path $lib, (Join-Path $lib 'periph') -Filter *.c | ForEach-Object { $_.FullName })
$run = Join-Path $PSScriptRoot 'emu_run.c'

# DLL 내보내기 목록: emu.h 의 emu_* 함수
$names = Select-String -CaseSensitive -Path "$lib\emu.h" -Pattern '\b(emu_\w+)\s*\(' -AllMatches |
    ForEach-Object { $_.Matches } | ForEach-Object { $_.Groups[1].Value } | Sort-Object -Unique
$def = Join-Path $out 'emu_s12x.def'
Set-Content -Encoding ascii $def (@('EXPORTS') + $names)

if ($Cc -eq 'gcc') {
    $gcc = (Get-Command gcc -ErrorAction SilentlyContinue).Source
    if (-not $gcc) { $gcc = 'C:\msys64\mingw64\bin\gcc.exe' }
    if (-not (Test-Path $gcc)) { throw "gcc not found (MSYS2 mingw64)" }
    $env:PATH = (Split-Path $gcc) + ';' + $env:PATH
    $flags = @('-O2', '-std=gnu11', '-Wall', '-Wextra', '-Wno-unused-parameter', "-I$lib")
    & $gcc @flags -o "$out\emu_run.exe" @libsrc $run -static
    if ($LASTEXITCODE -ne 0) { throw "gcc emu_run failed ($LASTEXITCODE)" }
    & $gcc @flags -shared -o "$out\emu_s12x.dll" @libsrc $def -static
    if ($LASTEXITCODE -ne 0) { throw "gcc dll failed ($LASTEXITCODE)" }
}
else {
    $vcvars = 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat'
    if (-not (Test-Path $vcvars)) { throw "vcvars64.bat not found: $vcvars" }
    $q = { param($l) ($l | ForEach-Object { '"' + $_ + '"' }) -join ' ' }
    $cflags = "/nologo /O2 /W4 /utf-8 /std:c11 /D_CRT_SECURE_NO_WARNINGS /I`"$lib`""
    $obj = Join-Path $out 'obj'
    New-Item -ItemType Directory -Force $obj | Out-Null
    $exe = "cl $cflags /Fo`"$obj\\`" /Fe`"$out\emu_run.exe`" " + (& $q ($libsrc + $run))
    $dll = "cl $cflags /LD /Fo`"$obj\\`" /Fe`"$out\emu_s12x.dll`" " + (& $q $libsrc) + " /link /DEF:`"$def`""
    cmd /c "`"$vcvars`" >nul 2>nul && $exe && $dll"
    if ($LASTEXITCODE -ne 0) { throw "msvc build failed ($LASTEXITCODE)" }
}
Write-Host "built ($Cc) $out\emu_run.exe, $out\emu_s12x.dll"
