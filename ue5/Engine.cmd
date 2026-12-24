@echo off
if not defined UE_ROOT if exist "%~d0\Epic Games\UE_5.9\Engine\Build\BatchFiles\Build.bat" set "UE_ROOT=%~d0\Epic Games\UE_5.9"
if not defined UE_ROOT set "UE_ROOT=%ProgramFiles%\Epic Games\UE_5.9"
set "UE=%UE_ROOT%"
if exist "%UE%\Engine\Build\BatchFiles\Build.bat" set "UE=%UE%\Engine"
if not exist "%UE%\Build\BatchFiles\Build.bat" (
  echo Set UE_ROOT to your Unreal Engine 5.9 install directory.
  exit /b 1
)
set "PROJECT=%~dp0Lab701Live.uproject"
exit /b 0
