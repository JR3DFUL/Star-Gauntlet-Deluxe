@echo off
rem Starts Kirby: Redream (the Desktop shortcut starts the game directly).
rem Python: the installer's own copy here, or the one beside the build folder that build_location.txt names, or the system's.
setlocal
set "PY=%~dp0deps\python\python.exe"
set "WHERE="
if exist "%~dp0build_location.txt" set /p WHERE=<"%~dp0build_location.txt"
if not exist "%PY%" if defined WHERE set "PY=%WHERE%\..\deps\python\python.exe"
if not exist "%PY%" set "PY=python"
"%PY%" "%~dp0scripts\run.py" %*
if errorlevel 1 (
  echo.
  echo The game did not start or stopped with an error. The reason is above.
  echo If there is no reason above, Python is missing: double-click "Install Kirby Redream.bat" first.
  pause
)
