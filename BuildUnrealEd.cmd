@echo off
setlocal
call "%~dp0Toolchains\Env.cmd" -SkipZig
if errorlevel 1 exit /b 1
set "ue3dev=%~dp0Development"
if not defined UE3_VS_ROOT (
    for /f "usebackq delims=" %%i in (`powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Toolchains\FindVisualStudio.ps1"`) do set "UE3_VS_ROOT=%%i"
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
for %%t in (git cmake ninja cl link nmake msbuild rc mc) do (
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
if not defined UE3_EDITOR_DEPS set "UE3_EDITOR_DEPS=%~dp0scratch\ubt-win32-deps"
for %%i in ("%UE3_EDITOR_DEPS%") do set "UE3_EDITOR_DEPS=%%~fi"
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
msbuild "%ue3dev%\Tools\ShaderCompileWorker\ShaderCompileWorker.vcxproj" /nologo /v:minimal /p:Configuration=Release /p:Platform=Win32 /p:PlatformToolset=v143 /p:VCToolsVersion=%VCToolsVersion% /p:WindowsTargetPlatformVersion=10.0.26100.0
if errorlevel 1 exit /b 1
if not exist "%UE3_EDITOR_DEPS%\resources" mkdir "%UE3_EDITOR_DEPS%\resources"
mc -h "%UE3_EDITOR_DEPS%\resources" -r "%UE3_EDITOR_DEPS%\resources" "%ue3dev%\Src\Launch\Resources\Messages.mc"
if errorlevel 1 exit /b 1
msbuild "%ue3dev%\Tools\Mobile\RPCUtility\RPCUtility.csproj" /nologo /v:minimal /p:Configuration=Release /p:TargetFrameworkVersion=v4.8 /p:TargetFrameworkProfile= /p:GenerateManifests=false /p:SignManifests=false /p:BaseIntermediateOutputPath="%ue3dev%\Intermediate\RPCUtility\obj\\"
if errorlevel 1 exit /b 1
msbuild "%ue3dev%\Tools\UnrealSwarm\AgentInterface\AgentInterface.vcxproj" /nologo /v:minimal /p:Configuration=Release /p:Platform=Win32 /p:PlatformToolset=v143 /p:VCToolsVersion=%VCToolsVersion% /p:WindowsTargetPlatformVersion=10.0.26100.0 /p:TargetFrameworkVersion=v4.8 /p:CLRSupport=true /p:WholeProgramOptimization=false /p:PostBuildEventUseInBuild=false /p:IntDir="%ue3dev%\Intermediate\AgentInterface\\"
if errorlevel 1 exit /b 1
msbuild "%ue3dev%\Src\UnrealBuildTool\UnrealBuildTool.csproj" /nologo /v:minimal /p:Configuration=Release /p:TargetFrameworkVersion=v4.8 /p:TargetFrameworkProfile= /p:BaseIntermediateOutputPath="%ue3dev%\Intermediate\UnrealBuildTool\obj\\"
if errorlevel 1 exit /b 1
set "ue3.bAllowManagedCode=True"
set "ubt=%ue3dev%\Intermediate\UnrealBuildTool\Release\UnrealBuildTool.exe"
if /i "%~1"=="--compile-commands" (
    "%ubt%" UnrealEd Win32 Release -compdb
    exit /b
)
"%ubt%" UnrealEd Win32 Release %*
if errorlevel 1 exit /b 1
copy /y "%ue3dev%\Src\Launch\Resources\UnrealEd.exe.config" "%ue3dev%\..\Binaries\Win32\" >nul
if errorlevel 1 exit /b 1
for /f "usebackq delims=" %%d in ("%UE3_EDITOR_DEPS%\dlls.txt") do (
    copy /y "%%~fd" "%ue3dev%\..\Binaries\Win32\" >nul
    if errorlevel 1 exit /b 1
)
exit /b 0
