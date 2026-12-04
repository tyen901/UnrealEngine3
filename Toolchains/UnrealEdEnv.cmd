@echo off
if not defined UE3_VS_ROOT (
    for /f "usebackq delims=" %%i in (`powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0FindVisualStudio.ps1"`) do set "UE3_VS_ROOT=%%i"
)
if not defined UE3_VS_ROOT (
    echo No Visual Studio 2022 installation with MSVC 14.44 x86 and C++/CLI was found. Import UnrealEd.Win32.vsconfig or set UE3_VS_ROOT. 1>&2
    exit /b 1
)
if not exist "%UE3_VS_ROOT%\Common7\Tools\VsDevCmd.bat" (
    echo Missing Visual Studio 2022 developer tools under "%UE3_VS_ROOT%". 1>&2
    exit /b 1
)
call "%UE3_VS_ROOT%\Common7\Tools\VsDevCmd.bat" -arch=x86 -host_arch=x64 -vcvars_ver=14.44 -winsdk=10.0.26100.0 -no_logo
if errorlevel 1 exit /b 1
for %%t in (cl link nmake msbuild rc mc) do (
    where.exe /q %%t.exe
    if errorlevel 1 (
        echo Missing %%t.exe. See the Windows prerequisites in README.md. 1>&2
        exit /b 1
    )
)
if not exist "%ProgramFiles(x86)%\Reference Assemblies\Microsoft\Framework\.NETFramework\v4.8\System.Xaml.dll" (
    echo Missing the .NET Framework 4.8 targeting pack. See README.md. 1>&2
    exit /b 1
)
if not defined UE3_EDITOR_DEPS set "UE3_EDITOR_DEPS=%~dp0..\ThirdParty\UnrealEd\Dependencies"
for %%i in ("%UE3_EDITOR_DEPS%") do set "UE3_EDITOR_DEPS=%%~fi"
exit /b 0
