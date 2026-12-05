@echo off
setlocal
pushd "%~dp0" || exit /b 1

git submodule sync --recursive
if errorlevel 1 goto finish
git submodule update --init --recursive
if errorlevel 1 goto finish

call "Toolchains\Win32Env.cmd"
if errorlevel 1 goto finish
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "Toolchains\InstallBuildTools.ps1"
if errorlevel 1 goto finish
"%UE3_TOOLCHAIN%\cmake\bin\cmake.exe" "-DUE3_DEPENDENCIES_DIR=%CD%/out/dependencies" -P "Development\External\SetupWin32.cmake"
if errorlevel 1 goto finish
if not exist "UnrealEdGame\Content\" mkdir "UnrealEdGame\Content"
if errorlevel 1 goto finish
if not exist "ExampleGame\Content\" mkdir "ExampleGame\Content"
if errorlevel 1 goto finish
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "Toolchains\InstallEditorContent.ps1"

:finish
set "result=%errorlevel%"
popd
exit /b %result%
