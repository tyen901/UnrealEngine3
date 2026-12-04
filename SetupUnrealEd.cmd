@echo off
setlocal
call "%~dp0Toolchains\UnrealEdEnv.cmd"
if errorlevel 1 exit /b 1
where.exe /q git.exe
if errorlevel 1 (
    echo Git must be on PATH to prepare the UnrealEd dependencies. 1>&2
    exit /b 1
)
call "%~dp0Toolchains\Env.cmd" -SkipZig
if errorlevel 1 exit /b 1
if /i "%~1"=="--preflight" (
    echo Visual Studio: "%UE3_VS_ROOT%"
    echo MSVC: %VCToolsVersion%
    echo Windows SDK: %WindowsSDKVersion%
    echo Editor dependencies: "%UE3_EDITOR_DEPS%"
    exit /b 0
)
cmake -S "%~dp0ThirdParty\UnrealEd" -B "%UE3_EDITOR_DEPS%" -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_MAKE_PROGRAM=%UE3_TOOLCHAIN%\ninja\ninja.exe"
if errorlevel 1 exit /b 1
cmake --build "%UE3_EDITOR_DEPS%" --target UnrealEdDependencies --parallel 6
if errorlevel 1 exit /b 1
echo Prepared UnrealEd dependencies in "%UE3_EDITOR_DEPS%".
exit /b 0
