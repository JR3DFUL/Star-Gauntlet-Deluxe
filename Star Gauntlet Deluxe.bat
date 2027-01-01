@echo off
rem Star Gauntlet Deluxe: one window to add your games, install, update and play.
rem The window is compiled on your PC from launcher\window.cs, with the C# compiler that is part of Windows.
setlocal
set "SRC=%~dp0launcher\window.cs"
set "OUT=%~dp0build\launcher"
set "EXE=%OUT%\Star Gauntlet Deluxe.exe"
set "CSC=%WINDIR%\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
if not exist "%SRC%" goto packed
if exist "%EXE%" fc /b "%SRC%" "%OUT%\window.cs" >nul 2>&1 && goto open
if not exist "%CSC%" goto nocompiler
if not exist "%OUT%" md "%OUT%"
"%CSC%" /nologo /target:winexe /optimize /out:"%EXE%" /r:System.Web.Extensions.dll /r:System.IO.Compression.dll /r:System.IO.Compression.FileSystem.dll "%SRC%"
if errorlevel 1 goto failed
copy /y "%SRC%" "%OUT%\window.cs" >nul
:open
start "" "%EXE%"
exit /b

:packed
echo Extract the whole ZIP first, then open this file in the extracted folder.
pause
exit /b 1
:nocompiler
echo The .NET Framework 4 of Windows was not found. Turn it on in "Windows features", then open this file again.
pause
exit /b 1
:failed
echo The launcher could not be made. The reason is above. If its window is still open, close it and try again.
pause
exit /b 1
