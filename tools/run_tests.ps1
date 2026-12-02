# Builds and runs the unit tests (sim, content, music, texts, reference runs).
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools\run_tests.ps1 [-Filter json,trace] [-Verbose]
param([string]$Filter = '', [switch]$Verbose)
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot\build_common.ps1"

$sim = Get-SimObjects
$audio = Invoke-Compile -Sources (Get-Sources 'src\audio\*.cpp') -ObjDir 'build\obj\audio' -Flags $FlagsO2 `
    -Headers @('src\audio\*.h')
$tests = Invoke-Compile -Sources (Get-Sources 'tests\*.cpp') -ObjDir 'build\obj\tests' -Flags $FlagsO2 `
    -Headers @('src\sim\*.h', 'src\view\*.h', 'src\audio\*.h', 'tests\*.h')
$exe = 'build\tests\GeoRush.Tests.exe'
Invoke-Link -Objects ($sim + $audio + $tests) -Exe $exe

$args = @()
if ($Filter) { $args += @('--filter', $Filter) }
if ($Verbose) { $args += '--verbose' }
Push-Location $Root
try {
    & (Join-Path $Root $exe) @args
    $code = $LASTEXITCODE
} finally { Pop-Location }
exit $code
