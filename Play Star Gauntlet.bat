@echo off
rem Starts Star Gauntlet: the game begins in Magolor's ship, its exit door starts the run through all bosses.
setlocal
set "PY=%~dp0deps\python\python.exe"
set "WHERE="
if exist "%~dp0build_location.txt" set /p WHERE=<"%~dp0build_location.txt"
if not exist "%PY%" if defined WHERE set "PY=%WHERE%\..\deps\python\python.exe"
if not exist "%PY%" set "PY=C:\Games\KirbyRedream\deps\python\python.exe"
if not exist "%PY%" set "PY=python"
if not defined WHERE set "WHERE=%~dp0build"
if not exist "%WHERE%\mods\StarGauntletHub\start_hub.py" (
  echo Star Gauntlet is not set up yet: double-click "Setup Star Gauntlet.bat" first.
  pause
  exit /b 1
)
"%PY%" "%WHERE%\mods\StarGauntletHub\start_hub.py" %*
if errorlevel 1 (
  echo.
  echo Star Gauntlet did not start or stopped with an error. The reason is above.
  pause
)
