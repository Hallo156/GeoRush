# Compares the last harness run (build\harness\frame_hashes.txt) with the frozen baseline.
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools\run_harness.ps1             # first: the run
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools\check_baseline.ps1          # compare
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools\check_baseline.ps1 -Freeze  # accept as the NEW baseline
#
# It never runs the harness itself. A change meant to move nothing prints "0 difference(s)". A change
# that moves pixels on purpose: look at every picture it names (build\harness\frame_<name>.png), then
# freeze -- only on DEV's word. The baseline lives in tests\baseline, versioned, so every freeze is a
# diff with a reason in the history. GDI text differs between machines: the menu pictures hold for
# the machine the baseline was frozen on.
param([switch]$Freeze)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$list = Join-Path $root 'build\harness\frame_hashes.txt'
$report = Join-Path $root 'build\harness\harness_report.txt'
$base = Join-Path $root 'tests\baseline\frame_hashes.txt'
if (-not (Test-Path $list)) { throw 'no harness run -- run tools\run_harness.ps1 first' }
if ((Get-Content $report -Raw) -notmatch 'RESULT: OK') { throw 'the last harness run reported problems -- see build\harness\harness_report.txt' }

$utf8 = New-Object System.Text.UTF8Encoding($false)
$now = @([IO.File]::ReadAllLines($list, $utf8) | Where-Object { $_ })
if ($Freeze) {
    New-Item -ItemType Directory -Force -Path (Split-Path -Parent $base) | Out-Null
    [IO.File]::WriteAllLines($base, [string[]]$now, $utf8)
    Write-Host ("frozen: {0} picture(s) -> tests\baseline\frame_hashes.txt" -f $now.Count)
    exit 0
}
if (-not (Test-Path $base)) { throw 'no baseline yet -- look at the pictures, then run with -Freeze (on DEV''s word)' }

function Read-Map([string[]]$lines) {
    $m = @{}
    foreach ($l in $lines) { $p = $l -split '  ', 2; if ($p.Count -eq 2) { $m[$p[1]] = $p[0] } }
    return $m
}
$old = Read-Map ([IO.File]::ReadAllLines($base, $utf8))
$new = Read-Map $now
$bad = 0
foreach ($k in (@($old.Keys) + @($new.Keys) | Sort-Object -Unique)) {
    $what = $null
    if (-not $new.ContainsKey($k)) { $what = 'GONE   ' }
    elseif (-not $old.ContainsKey($k)) { $what = 'NEW    ' }
    elseif ($old[$k] -ne $new[$k]) { $what = 'CHANGED' }
    if ($what) { Write-Host "  $what $k"; $bad++ }
}
Write-Host ("{0} difference(s) against tests\baseline ({1} picture(s))" -f $bad, $new.Count)
exit $(if ($bad) { 1 } else { 0 })
