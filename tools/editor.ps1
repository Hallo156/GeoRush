# Starts Levelwerk, the content editor, and opens it in the browser.
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools\editor.ps1
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools\editor.ps1 -Port 8791 -NoBrowser
#
# It edits data\ in place: every change is written at once (atomically) and is a named step in
# editor\history for undo/redo. The check runs the newest GeoRush.exe in build\ (tools\build.ps1);
# without one the editor works, only the check and "Spielen" are off.
param([int]$Port = 8790, [switch]$NoBrowser)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$python = (Get-Command python -ErrorAction SilentlyContinue).Source
if (-not $python) { throw 'Python 3 is needed (python on PATH)' }
$args = @((Join-Path $root 'editor\server.py'), '--port', $Port)
if ($NoBrowser) { $args += '--no-browser' }
& $python @args
exit $LASTEXITCODE
