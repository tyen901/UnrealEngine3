@echo off
set "UE3_TOOLCHAIN=%~dp0Dependencies"
set "UE3_VS_ROOT="
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
    echo Visual Studio 2022 Build Tools are required. 1>&2
    exit /b 1
)
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "UE3_VS_ROOT=%%i"
if not defined UE3_VS_ROOT (
    echo Visual Studio 2022 x86 C++ tools not found. 1>&2
    exit /b 1
)
call "%UE3_VS_ROOT%\Common7\Tools\VsDevCmd.bat" -arch=x86 -host_arch=x64 -vcvars_ver=14.44 -winsdk=10.0.26100.0 -no_logo
if errorlevel 1 exit /b 1
rem Keep modern Windows SDK headers ahead of legacy DirectX headers.
set "INCLUDE=%INCLUDE%;%~dp0..\Development\External\DirectX9\Include"
if not defined LLVM_ROOT if exist "%ProgramFiles%\LLVM\bin\clang-cl.exe" set "LLVM_ROOT=%ProgramFiles%\LLVM"
if defined LLVM_ROOT set "PATH=%LLVM_ROOT%\bin;%PATH%"
where.exe /q clang-cl.exe
if errorlevel 1 (
    echo Install clang-cl or point LLVM_ROOT at its installation. 1>&2
    exit /b 1
)
clang-cl.exe --version | findstr.exe /r /c:"^clang version 22[.]1[.]8$" /c:"^clang version 22[.]1[.]8 " >nul
if errorlevel 1 (
    echo LLVM 22.1.8 is required. Point LLVM_ROOT at that installation. 1>&2
    exit /b 1
)
set "PATH=%UE3_TOOLCHAIN%\cmake\bin;%UE3_TOOLCHAIN%\ninja;%PATH%"
exit /b 0
