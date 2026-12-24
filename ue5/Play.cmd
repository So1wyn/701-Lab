@echo off
setlocal
cd /d "%~dp0"
call "%~dp0Engine.cmd"
if errorlevel 1 exit /b 1
if not exist "%CD%\Binaries\Win64\UnrealEditor-Lab701Live.dll" (
  call "%CD%\Build.cmd"
  if errorlevel 1 (
    pause
    exit /b 1
  )
)
set "EXTRAS=-LabTray"
if /i "%~1"=="empty" set "EXTRAS="
start "" "%UE%\Binaries\Win64\UnrealEditor.exe" "%PROJECT%" /Game/Lab/L_701_Interactive -game -windowed -ResX=1600 -ResY=960 -d3d12 -sm6 -NoP4 -NoSplash -NoScreenMessages -NoLiveCoding -NoTextureStreaming -nosound %EXTRAS%
endlocal
