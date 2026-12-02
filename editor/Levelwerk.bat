@echo off
rem Levelwerk - the content editor of GeoRush. Double-click: starts without a console window and opens the
rem page (http://127.0.0.1:8790/); while it runs, a double-click only opens the page again (one with older
rem code is replaced). Quit with "Beenden" in the page. Diagnostics in logs\run.log.
rem From a terminal: powershell -NoProfile -ExecutionPolicy Bypass -File tools\editor.ps1
cd /d "%~dp0"
if not exist "%~dp0logs" mkdir "%~dp0logs"
where pyw >nul 2>nul
if not errorlevel 1 (
  start "" pyw -3 "%~dp0server.py" --singleton --log "%~dp0logs\run.log"
  exit /b 0
)
where pythonw >nul 2>nul
if not errorlevel 1 (
  start "" pythonw "%~dp0server.py" --singleton --log "%~dp0logs\run.log"
  exit /b 0
)
echo Levelwerk braucht Python 3 (pyw oder pythonw auf dem PATH): https://www.python.org/downloads/
pause
exit /b 1
