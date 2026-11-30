# Builds the release: GeoRush.exe (optimised, static CRT, icon and version from src\platform) with
# data\ beside it, as a folder and a zip.
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools\package.ps1
#
# Result: build\release\GeoRush\ and build\release\GeoRush-<version>.zip. Before it calls the release
# good it checks three things and stops on the first that fails:
#   1. the exe imports only user32, gdi32, kernel32 and winmm (no VC++ runtime, nothing to install);
#   2. the content passes the game's own check (GeoRush.exe --check-data: 0 errors);
#   3. the zip, unpacked into a foreign folder and started from yet another one, finds its data.
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot\build_common.ps1"

& powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot 'build.ps1') | Out-Null
if ($LASTEXITCODE -ne 0) { throw 'build failed -- run tools\build.ps1 to see why' }
$exe = Join-Path $Root 'build\bin\GeoRush.exe'
$version = ([regex]::Match((Get-Content (Join-Path $Root 'src\platform\version.h') -Raw), 'GEORUSH_VERSION_STR "([^"]+)"')).Groups[1].Value
if (-not $version) { throw 'no GEORUSH_VERSION_STR in src\platform\version.h' }

# 1. Imports.
Import-VcVars
$allowed = @('USER32.dll', 'GDI32.dll', 'KERNEL32.dll', 'WINMM.dll')
$deps = @(& dumpbin.exe /nologo /dependents $exe | ForEach-Object { $_.Trim() } | Where-Object { $_ -match '\.dll$' })
$foreign = @($deps | Where-Object { $d = $_; -not ($allowed | Where-Object { $_ -ieq $d }) })
if ($foreign.Count) { throw ("GeoRush.exe imports more than it may: " + ($foreign -join ', ')) }
Write-Host ("  imports: " + ($deps -join ', '))

# 2. The content.
$check = (& $exe --check-data --data (Join-Path $Root 'data') | Out-String)
if ($LASTEXITCODE -ne 0 -or $check -notmatch '"errors": 0') { Write-Host $check; throw 'the content has errors' }
$warnings = ([regex]::Match($check, '"warnings": (\d+)')).Groups[1].Value
Write-Host "  content: 0 errors, $warnings warning(s)"

# The folder and the zip.
$out = Join-Path $Root 'build\release'
$dir = Join-Path $out 'GeoRush'
if (Test-Path $dir) { Remove-Item -Recurse -Force $dir }
New-Item -ItemType Directory -Force -Path $dir | Out-Null
Copy-Item $exe $dir
Copy-Item -Recurse (Join-Path $Root 'data') (Join-Path $dir 'data')
$readme = @"
GeoRush $version
================

Start GeoRush.exe. The data folder must stay beside it.

Recommended controls: A / D or the mouse wheel move, W or Space jumps, Shift hovers, 1-9 or C / X
switch the character, F uses the time stop once you have collected it. Every sideways step skips the
music one second ahead. The legacy controls (Space and the mouse wheel only) are under Options.

Windows 10 or newer, nothing to install.
"@
[IO.File]::WriteAllText((Join-Path $dir 'README.txt'), $readme.Replace("`n", "`r`n"), (New-Object System.Text.UTF8Encoding($false)))
$zip = Join-Path $out "GeoRush-$version.zip"
if (Test-Path $zip) { Remove-Item -Force $zip }
Compress-Archive -Path $dir -DestinationPath $zip

# 3. Unpacked elsewhere, started from somewhere else again.
$probe = Join-Path ([IO.Path]::GetTempPath()) ("georush_probe_" + [Guid]::NewGuid().ToString('N').Substring(0, 8))
try {
    Expand-Archive -Path $zip -DestinationPath $probe
    Push-Location ([IO.Path]::GetTempPath())
    try { $res = (& (Join-Path $probe 'GeoRush\GeoRush.exe') --check-data | Out-String) } finally { Pop-Location }
    if ($res -notmatch '"errors": 0') { Write-Host $res; throw 'the unpacked release does not find its data' }
} finally {
    if (Test-Path $probe) { Remove-Item -Recurse -Force $probe }
}
$mb = (Get-Item $zip).Length / 1MB
Write-Host ("  build\release\GeoRush-{0}.zip ({1:N1} MB): unpacked and started from a foreign folder, finds its data" -f $version, $mb)
