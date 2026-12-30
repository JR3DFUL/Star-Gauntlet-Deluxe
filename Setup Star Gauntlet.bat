@echo off
rem Sets up Star Gauntlet after "Install Kirby Redream.bat" is done. Drop your Kirby's Dream Land (.gb or .zip) on this file, or put it into the folder "games".
setlocal
set "PY=%~dp0deps\python\python.exe"
set "WHERE="
if exist "%~dp0build_location.txt" set /p WHERE=<"%~dp0build_location.txt"
if not exist "%PY%" if defined WHERE set "PY=%WHERE%\..\deps\python\python.exe"
if not exist "%PY%" set "PY=python"
"%PY%" "%~dp0mods\setup_star_gauntlet.py" %*
pause
