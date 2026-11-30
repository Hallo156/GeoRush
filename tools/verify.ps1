# One command per kind of change, instead of six typed in the right order.
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools\verify.ps1 -Auto     # what the changed files call for (git status)
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools\verify.ps1 -Sim      # rules, content loader, music, texts: the unit tests
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools\verify.ps1 -Data     # data\: the game's check and the content tests
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools\verify.ps1 -Ui       # anything drawn: the build, the harness, the baseline
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools\verify.ps1 -Editor   # editor\: its tests and the page check
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools\verify.ps1 -Legacy   # the Java reference runs regenerate identically
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools\verify.ps1 -Ship     # the release package with its own checks
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools\verify.ps1 -All      # all of the above
#
# Each step prints ONE line; the exit code is the verdict. Builds run one after the other (they share
# build\obj). -Ui fails on any picture that differs from tests\baseline: a picture that moved on purpose
# is looked at and frozen with check_baseline.ps1 -Freeze, on DEV's word -- never by this script.
param([switch]$Auto, [switch]$Sim, [switch]$Data, [switch]$Ui, [switch]$Editor, [switch]$Legacy, [switch]$Ship, [switch]$All)
$ErrorActionPreference = 'Continue'
$root = Split-Path -Parent $PSScriptRoot
Set-Location $root
if ($All) { $Sim = $Data = $Ui = $Editor = $Legacy = $Ship = $true }

if ($Auto) {
    $why = [ordered]@{ Sim = @(); Data = @(); Ui = @(); Editor = @(); Legacy = @() }
    $paths = @(git status --porcelain --untracked-files=all | ForEach-Object { ($_.Substring(3) -split ' -> ')[-1].Trim('"') })
    foreach ($p in $paths) {
        $f = $p -replace '\\', '/'
        if ($f -match '^src/(sim|audio)/' -or $f -match '^tests/' -or $f -match '^tools/(run_tests|build_common)\.ps1$') { $why.Sim += $f }
        if ($f -match '^data/') { $why.Data += $f }
        if ($f -match '^src/platform/' -or $f -match '^src/sim/' -or $f -match '^data/' -or $f -match '^tools/(render_frames\.cpp|run_harness\.ps1|check_baseline\.ps1|build\.ps1)$' -or
            $f -match '^tests/baseline/') { $why.Ui += $f }
        if ($f -match '^editor/' -or $f -match '^tools/editor\.ps1$') { $why.Editor += $f }
        if ($f -match '^legacy/' -or $f -match '^tools/(legacy-trace/|java_traces\.ps1)' -or $f -match '^tests/golden/') { $why.Legacy += $f }
    }
    foreach ($k in @($why.Keys)) {
        $list = @($why[$k] | Sort-Object -Unique)
        if (-not $list.Count) { continue }
        $more = if ($list.Count -gt 3) { ", +$($list.Count - 3)" } else { '' }
        Write-Host ("  auto: {0,-7} for {1}{2}" -f $k, (($list | Select-Object -First 3) -join ', '), $more)
        Set-Variable -Name $k -Value $true
    }
    if (-not ($Sim -or $Data -or $Ui -or $Editor -or $Legacy)) { Write-Host '  auto: nothing changed that a stage checks'; exit 0 }
}
if (-not ($Sim -or $Data -or $Ui -or $Editor -or $Legacy -or $Ship)) { Write-Host 'name a stage: -Auto -Sim -Data -Ui -Editor -Legacy -Ship -All'; exit 2 }

$failed = @()
function Step([string]$name, [scriptblock]$run, [string]$okPattern = '') {
    $sw = [Diagnostics.Stopwatch]::StartNew()
    $out = (& $run 2>&1 | Out-String)
    $ok = ($LASTEXITCODE -eq 0) -and (-not $okPattern -or $out -match $okPattern)
    $last = ($out.Trim() -split "`r?`n" | Where-Object { $_.Trim() } | Select-Object -Last 1)
    Write-Host ("  {0,-8} {1,-9} {2,5:N1} s  {3}" -f $(if ($ok) { 'OK' } else { 'FAILED' }), $name, $sw.Elapsed.TotalSeconds, $last)
    if (-not $ok) { $script:failed += $name; Write-Host ($out.Trim() -split "`r?`n" | Select-Object -Last 15 | Out-String) }
}
$ps = { param($script, [string[]]$rest) & powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $root "tools\$script") @rest }

if ($Sim -or $Data) { Step 'tests' { & $ps 'run_tests.ps1' } 'test\(s\) passed, 0 check failure' }
if ($Data -or $Ui -or $Ship) { Step 'build' { & $ps 'build.ps1' } }
# GeoRush.exe is a window program: PowerShell waits for it and reads its output only when piped directly.
if ($Data) {
    Step 'content' {
        $o = (& (Join-Path $root 'build\bin\GeoRush.exe') --check-data | Out-String)
        $o
        if ($o -match '"errors": (\d+),\s*"warnings": (\d+)') { "$($Matches[1]) error(s), $($Matches[2]) warning(s)" }
    } '"errors": 0'
}
if ($Ui) {
    Step 'harness' { & $ps 'run_harness.ps1' } 'RESULT: OK'
    if (Test-Path (Join-Path $root 'tests\baseline\frame_hashes.txt')) { Step 'baseline' { & $ps 'check_baseline.ps1' } '\b0 difference' }
    else { Write-Host '  SKIPPED  baseline  no tests\baseline yet: look at build\harness, then check_baseline.ps1 -Freeze (on DEV''s word)' }
}
if ($Editor) {
    Step 'editor' { & python -m unittest discover -s (Join-Path $root 'editor\tests') -p '*.py' } '^OK|\nOK'
}
if ($Legacy) { Step 'legacy' { & $ps 'java_traces.ps1' '-Check' } }
if ($Ship) { Step 'package' { & $ps 'package.ps1' } 'finds its data' }

if ($failed.Count) { Write-Host ("FAILED: " + ($failed -join ', ')); exit 1 }
Write-Host 'all OK'
exit 0
