@echo off
rem Installs the pinned Win32 tools beside their setup script and puts them first on PATH.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Setup.ps1" %*
if errorlevel 1 exit /b 1
set "UE3_TOOLCHAIN=%~dp0Dependencies"
set "PATH=%UE3_TOOLCHAIN%\cmake\bin;%UE3_TOOLCHAIN%\ninja;%UE3_TOOLCHAIN%\zig;%PATH%"
exit /b 0
