# emu_s12x 를 MSVC 로 build/emu/ 에 빌드한다: 실행기 emu_run.exe, Python(ctypes) 검증용 emu_s12x.dll.
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools/emu/build.ps1
# Visual Studio 2022 Build Tools(x64)가 필요하다. PlatformIO native 환경은 gcc 가 생기면 그쪽으로 옮긴다.
$ErrorActionPreference = 'Stop'
$root = Resolve-Path (Join-Path $PSScriptRoot '..\..')
$out = Join-Path $root 'build\emu'
New-Item -ItemType Directory -Force $out | Out-Null

$vcvars = 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat'
if (-not (Test-Path $vcvars)) { throw "vcvars64.bat not found: $vcvars" }

$lib = Join-Path $root 'lib\emu_s12x'
$libsrc = @(
    "$lib\emu.c", "$lib\cpu.c", "$lib\mem.c", "$lib\int.c", "$lib\cover.c",
    "$lib\periph\crg.c", "$lib\periph\ect.c", "$lib\periph\pit.c", "$lib\periph\mscan.c",
    "$lib\periph\ftm.c", "$lib\periph\atd.c", "$lib\periph\port.c", "$lib\periph\pwm.c"
)
$q = { param($l) ($l | ForEach-Object { '"' + $_ + '"' }) -join ' ' }
$flags = "/nologo /O2 /W4 /utf-8 /std:c11 /D_CRT_SECURE_NO_WARNINGS /I`"$lib`""

# DLL 내보내기 목록: emu.h 의 emu_* 함수
$def = Join-Path $out 'emu_s12x.def'
$names = Select-String -Path "$lib\emu.h" -Pattern '\b(emu_\w+)\s*\(' -AllMatches |
    ForEach-Object { $_.Matches } | ForEach-Object { $_.Groups[1].Value } | Sort-Object -Unique
Set-Content -Encoding ascii $def (@('EXPORTS') + $names)

$obj = Join-Path $out 'obj'
New-Item -ItemType Directory -Force $obj | Out-Null
$exe = "cl $flags /Fo`"$obj\\`" /Fe`"$out\emu_run.exe`" " + (& $q ($libsrc + (Join-Path $PSScriptRoot 'emu_run.c')))
$dll = "cl $flags /LD /Fo`"$obj\\`" /Fe`"$out\emu_s12x.dll`" " + (& $q $libsrc) + " /link /DEF:`"$def`""
cmd /c "`"$vcvars`" >nul 2>nul && $exe && $dll"
if ($LASTEXITCODE -ne 0) { throw "build failed ($LASTEXITCODE)" }
Write-Host "built $out\emu_run.exe, $out\emu_s12x.dll"
