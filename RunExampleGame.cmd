@echo off
setlocal
set "bin=%~dp0Binaries\Win32"
set "config=%~1"
if not defined config set "config=Release"
if /i "%config%"=="Debug" (set "exe=UnrealEd-Win32-Debug.exe") else if /i "%config%"=="Release" (set "exe=UnrealEd.exe") else (
    echo Usage: RunExampleGame.cmd [Debug^|Release] 1>&2
    exit /b 1
)
if not exist "%bin%\%exe%" (
    echo %exe% not found. Build UnrealEd first. 1>&2
    exit /b 1
)
start "" /D "%bin%" "%bin%\%exe%" Template_MidDay?game=ExampleGame.ExampleGameInfo -windowed
