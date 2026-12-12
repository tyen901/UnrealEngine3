@echo off
set "UE3_TOOLCHAIN=%~dp0Dependencies"
set "UE3_VS_ROOT="
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
    echo Visual Studio 2022 Build Tools are required. 1>&2
    exit /b 1
)
for /f "usebackq delims=" %%i in (`call "%VSWHERE%" -products * -version "[17.0,18.0)" -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do (
    if not defined UE3_VS_ROOT for /d %%t in ("%%i\VC\Tools\MSVC\14.44.*") do (
        if exist "%%~t\bin\Hostx64\x86\cl.exe" if exist "%%~t\lib\x86\msvcmrt.lib" (
            set "UE3_VS_ROOT=%%i"
            set "UE3_VC_VERSION=%%~nxt"
        )
    )
)
if not defined UE3_VS_ROOT (
    echo Visual Studio 2022 with MSVC 14.44 x86 C++ and C++/CLI is required. 1>&2
    exit /b 1
)
call "%UE3_VS_ROOT%\Common7\Tools\VsDevCmd.bat" -arch=x86 -host_arch=x64 -vcvars_ver=%UE3_VC_VERSION% -winsdk=10.0.26100.0 -no_logo
if errorlevel 1 exit /b 1
if not exist "%WindowsSdkDir%Include\10.0.26100.0\um\Windows.h" (
    echo Install Windows SDK 10.0.26100.0. 1>&2
    exit /b 1
)
rem Keep modern Windows SDK headers ahead of legacy DirectX headers.
set "INCLUDE=%INCLUDE%;%~dp0..\Development\External\DirectX9\Include"
if not defined LLVM_ROOT if exist "%ProgramFiles%\LLVM\bin\clang-cl.exe" set "LLVM_ROOT=%ProgramFiles%\LLVM"
if defined LLVM_ROOT if exist "%LLVM_ROOT%\bin\clang-cl.exe" set "PATH=%LLVM_ROOT%\bin;%PATH%"
set "PATH=%UE3_TOOLCHAIN%\cmake\bin;%UE3_TOOLCHAIN%\ninja;%PATH%"
exit /b 0
