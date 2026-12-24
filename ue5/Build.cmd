@echo off
setlocal
cd /d "%~dp0"
call "%~dp0Engine.cmd"
if errorlevel 1 exit /b 1
call "%UE%\Build\BatchFiles\Build.bat" Lab701LiveEditor Win64 Development -Project="%PROJECT%" -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=5
exit /b %errorlevel%
