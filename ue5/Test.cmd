@echo off
setlocal
cd /d "%~dp0"
call "%~dp0Engine.cmd"
if errorlevel 1 exit /b 1
call "%~dp0Build.cmd"
if errorlevel 1 exit /b 1
"%UE%\Binaries\Win64\UnrealEditor-Cmd.exe" "%PROJECT%" -game -RenderOffscreen -unattended -d3d12 -sm6 -ResX=1440 -ResY=864 -windowed -NoP4 -NoSplash -NoScreenMessages -NoLiveCoding -NoTextureStreaming -nosound -LabCheck -abslog="%CD%\Saved\LabTest.log"
if errorlevel 1 exit /b 1
findstr /c:"TEST COMPLETE failures 0" "%CD%\Saved\LabTest.log" >nul
if errorlevel 1 exit /b 2
"%UE%\Binaries\Win64\UnrealEditor-Cmd.exe" "%PROJECT%" -game -RenderOffscreen -unattended -d3d12 -sm6 -ResX=1440 -ResY=864 -windowed -NoP4 -NoSplash -NoScreenMessages -NoLiveCoding -NoTextureStreaming -nosound -LabCheck -LabTray -abslog="%CD%\Saved\DecorBoot.log"
if errorlevel 1 exit /b 1
findstr /c:"DECOR BOOT COMPLETE failures 0" "%CD%\Saved\DecorBoot.log" >nul
if errorlevel 1 exit /b 2
echo Lab 701 interaction tests and decor startup passed.
endlocal
