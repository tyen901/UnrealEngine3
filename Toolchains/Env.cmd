@echo off
rem Installs the pinned Win32 toolchain under scratch\toolchain and puts it first on PATH.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Setup.ps1" %*
if errorlevel 1 exit /b 1
for %%I in ("%~dp0..\scratch\toolchain") do set "UE3_TOOLCHAIN=%%~fI"
set "PATH=%UE3_TOOLCHAIN%\cmake\bin;%UE3_TOOLCHAIN%\ninja;%UE3_TOOLCHAIN%\zig;%PATH%"
exit /b 0
