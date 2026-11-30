# Throws away what the tools write and the next run writes again.
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools\clean.ps1              # say what WOULD go, delete nothing
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools\clean.ps1 -Runs -Go    # one scope, for real
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools\clean.ps1 -All -Go     # every scope below
#
# The scopes and why each is safe:
#   -Objects  build\obj and build\x64: compiler output; the next build compiles it again.
#   -Runs     what runs leave: build\harness (the next harness run draws it again), build\autopilot-*,
#             build\editor-probe, build\legacy-trace (java_traces.ps1 copies the Java code there anew).
#   -Release  build\release: package.ps1 builds it again.
#   -History  editor\history: the editor's undo steps. Only with this switch, never with -All: after it
#             the editor cannot undo what it did before.
# tests\baseline, tests\golden and data\ are never touched: they are reviewed results under version control.
param([switch]$Objects, [switch]$Runs, [switch]$Release, [switch]$History, [switch]$All, [switch]$Go)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
if ($All) { $Objects = $Runs = $Release = $true }
if (-not ($Objects -or $Runs -or $Release -or $History)) {
    Write-Host 'no scope given, listing all but -History: -Objects -Runs -Release -History -All   (add -Go to delete)'
    $Objects = $Runs = $Release = $true
}
$targets = @()
if ($Objects) { $targets += 'build\obj', 'build\x64' }
if ($Runs) {
    $targets += 'build\harness', 'build\editor-probe', 'build\legacy-trace'
    $targets += @(Get-ChildItem (Join-Path $root 'build') -Directory -Filter 'autopilot*' -ErrorAction SilentlyContinue | ForEach-Object { "build\$($_.Name)" })
}
if ($Release) { $targets += 'build\release' }
if ($History) { $targets += 'editor\history' }

$total = 0
foreach ($t in $targets) {
    $p = Join-Path $root $t
    if (-not (Test-Path $p)) { continue }
    $size = (Get-ChildItem $p -Recurse -File -ErrorAction SilentlyContinue | Measure-Object Length -Sum).Sum
    $total += $size
    Write-Host ("  {0,-24} {1,8:N1} MB{2}" -f $t, ($size / 1MB), $(if ($Go) { '  deleted' } else { '' }))
    if ($Go) { Remove-Item -Recurse -Force $p }
}
Write-Host ("{0:N1} MB {1}" -f ($total / 1MB), $(if ($Go) { 'freed' } else { 'would go (add -Go to delete)' }))
