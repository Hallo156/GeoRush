# Builds and runs the picture harness (tools\render_frames.cpp, which includes src\platform\main.cpp).
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools\run_harness.ps1            # build + run
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools\run_harness.ps1 -NoBuild   # run this exe again
#
# It builds first (incremental), because a picture drawn by a stale harness looks like a current one.
# The pictures and lists land in build\harness: frame_*.png, frame_hashes.txt, harness_report.txt.
# Afterwards tools\check_baseline.ps1 compares the hashes with tests\baseline. Exit code 1 when the
# report names a problem (a level that never plays, a window off the screen, ...).
param([switch]$NoBuild)
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot\build_common.ps1"

$exe = 'build\tools\render_frames.exe'
if (-not $NoBuild) {
    $sim = Get-SimObjects
    $audio = Invoke-Compile -Sources (Get-Sources 'src\audio\*.cpp') -ObjDir 'build\obj\audio' -Flags $FlagsO2 `
        -Headers @('src\audio\*.h')
    $own = Invoke-Compile -Sources @((Join-Path $Root 'tools\render_frames.cpp'), (Join-Path $Root 'src\platform\Audio.cpp')) `
        -ObjDir 'build\obj\harness' -Flags "$FlagsO2 /DUNICODE /D_UNICODE" `
        -Headers @('src\sim\*.h', 'src\view\*.h', 'src\audio\*.h', 'src\platform\*.h', 'src\platform\*.inl', 'src\platform\main.cpp')
    Invoke-Link -Objects ($sim + $audio + $own) -Exe $exe `
        -Libs @('user32.lib', 'gdi32.lib', 'kernel32.lib', 'winmm.lib') -Flags '/SUBSYSTEM:CONSOLE /OPT:REF'
}
$full = Join-Path $Root $exe
if (-not (Test-Path $full)) { throw "no harness at $exe -- run without -NoBuild" }
Push-Location $Root
try {
    $sw = [Diagnostics.Stopwatch]::StartNew()
    & $full --out (Join-Path $Root 'build\harness')
    $code = $LASTEXITCODE
    Write-Host ("  build\harness ({0:N1} s)" -f $sw.Elapsed.TotalSeconds)
} finally { Pop-Location }
exit $code
