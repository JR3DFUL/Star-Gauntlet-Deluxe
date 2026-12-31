@echo off
rem Sets up Star Gauntlet after "Install Kirby Redream.bat" is done. Drop your Kirby's Dream Land (.gb or .zip) on this file, or put it into the folder "games".
setlocal
set "PY=%~dp0deps\python\python.exe"
set "WHERE="
if exist "%~dp0build_location.txt" set /p WHERE=<"%~dp0build_location.txt"
if not exist "%PY%" if defined WHERE set "PY=%WHERE%\..\deps\python\python.exe"
if not exist "%PY%" set "PY=C:\Games\KirbyRedream\deps\python\python.exe"
if not exist "%PY%" call :ask
if not exist "%PY%" (
  echo Kirby: Redream was not found. Install it first, then open this file again.
  pause
  exit /b 1
)
"%PY%" "%~dp0mods\setup_star_gauntlet.py" %*
pause
exit /b

:ask
echo Kirby: Redream is not in C:\Games\KirbyRedream.
set "DIR="
set /p "DIR=Folder you installed it to (Enter to stop): "
if not defined DIR exit /b
set "DIR=%DIR:"=%"
set "PY=%DIR%\deps\python\python.exe"
if exist "%DIR%\build\state.json" >"%~dp0build_location.txt" echo %DIR%\build
exit /b
