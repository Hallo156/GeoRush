# Builds GeoRush.exe (optimised, static CRT) into build\bin.
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools\build.ps1
#
# The exe imports only user32, gdi32, kernel32 and winmm; tools\package.ps1 checks that.
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot\build_common.ps1"

$sim = Get-SimObjects
$audio = Invoke-Compile -Sources (Get-Sources 'src\audio\*.cpp') -ObjDir 'build\obj\audio' -Flags $FlagsO2 `
    -Headers @('src\audio\*.h')
$platform = Invoke-Compile -Sources @((Join-Path $Root 'src\platform\main.cpp'), (Join-Path $Root 'src\platform\Audio.cpp')) `
    -ObjDir 'build\obj\platform' -Flags "$FlagsO2 /DUNICODE /D_UNICODE" `
    -Headers @('src\sim\*.h', 'src\view\*.h', 'src\audio\*.h', 'src\platform\*.h', 'src\platform\*.inl')

$res = Join-Path $Root 'build\obj\platform\georush.res'
$rc = Join-Path $Root 'src\platform\georush.rc'
$ico = Join-Path $Root 'data\img\GeoRush.ico'
$stale = -not (Test-Path $res)
if (-not $stale) {
    $rt = (Get-Item $res).LastWriteTimeUtc
    foreach ($f in @($rc, $ico, (Join-Path $Root 'src\platform\version.h'), (Join-Path $Root 'src\platform\resource.h'))) {
        if ((Get-Item $f).LastWriteTimeUtc -gt $rt) { $stale = $true }
    }
}
if ($stale) {
    Import-VcVars
    & rc.exe /nologo /fo $res $rc
    if ($LASTEXITCODE -ne 0) { throw 'rc failed' }
}

Invoke-Link -Objects ($sim + $audio + $platform + @($res)) -Exe 'build\bin\GeoRush.exe' `
    -Libs @('user32.lib', 'gdi32.lib', 'kernel32.lib', 'winmm.lib') -Flags '/SUBSYSTEM:WINDOWS /OPT:REF /OPT:ICF'
Write-Host "  build\bin\GeoRush.exe"
