@echo off
setlocal
if /i "%~1"=="--preflight" (
    call "%~dp0SetupUnrealEd.cmd" --preflight
    exit /b
)
call "%~dp0Toolchains\UnrealEdEnv.cmd"
if errorlevel 1 exit /b 1
for %%f in (includes.txt libraries.txt dlls.txt) do (
    if not exist "%UE3_EDITOR_DEPS%\%%f" (
        echo UnrealEd dependencies are incomplete in "%UE3_EDITOR_DEPS%". Run SetupUnrealEd.cmd first. 1>&2
        exit /b 1
    )
)
for %%f in (libraries.txt dlls.txt) do (
    for /f "usebackq delims=" %%d in ("%UE3_EDITOR_DEPS%\%%f") do (
        if not exist "%%~d" (
            echo Missing UnrealEd dependency "%%~d". Run SetupUnrealEd.cmd first. 1>&2
            exit /b 1
        )
    )
)
set "ue3dev=%~dp0Development"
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
