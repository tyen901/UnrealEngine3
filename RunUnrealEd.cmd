@echo off
setlocal
set "bin=%~dp0Binaries\Win32"
set "config=%~1"
if not defined config set "config=Release"
if /i "%config%"=="Debug" (set "exe=UnrealEd-Win32-Debug.exe") else if /i "%config%"=="Release" (set "exe=UnrealEd.exe") else (
    echo Usage: RunUnrealEd.cmd [Debug^|Release] [editor arguments] 1>&2
    exit /b 1
)
if not exist "%bin%\%exe%" (
    echo %exe% not found. Run BuildUnrealEd.cmd %config% first. 1>&2
    exit /b 1
)
set "args="
:collect
shift
if "%~1"=="" goto launch
set "args=%args% %1"
goto collect
:launch
start "" /D "%bin%" "%bin%\%exe%" editor%args%
