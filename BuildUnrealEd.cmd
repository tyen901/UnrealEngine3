@echo off
setlocal
set "ue3dev=%~dp0Development"
set "vswhere=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`"%vswhere%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "ue3vs=%%i"
if not defined ue3vs exit /b 1
call "%ue3vs%\Common7\Tools\VsDevCmd.bat" -arch=x86 -host_arch=x64 -no_logo
if errorlevel 1 exit /b 1
for %%i in ("%~dp0scratch\ubt-win32-deps") do set "UE3_EDITOR_DEPS=%%~fi"
cmake -S "%~dp0ThirdParty\UnrealEd" -B "%UE3_EDITOR_DEPS%" -G Ninja -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 exit /b 1
cmake --build "%UE3_EDITOR_DEPS%" --target UnrealEdDependencies --parallel 6
if errorlevel 1 exit /b 1
msbuild "%ue3dev%\Tools\ShaderCompileWorker\ShaderCompileWorker.vcxproj" /nologo /v:minimal /p:Configuration=Release /p:Platform=Win32 /p:PlatformToolset=v143
if errorlevel 1 exit /b 1
if not exist "%UE3_EDITOR_DEPS%\resources" mkdir "%UE3_EDITOR_DEPS%\resources"
mc -h "%UE3_EDITOR_DEPS%\resources" -r "%UE3_EDITOR_DEPS%\resources" "%ue3dev%\Src\Launch\Resources\Messages.mc"
if errorlevel 1 exit /b 1
msbuild "%ue3dev%\Tools\Mobile\RPCUtility\RPCUtility.csproj" /nologo /v:minimal /p:Configuration=Release /p:TargetFrameworkVersion=v4.8 /p:TargetFrameworkProfile= /p:GenerateManifests=false /p:SignManifests=false /p:BaseIntermediateOutputPath="%ue3dev%\Intermediate\RPCUtility\obj\\"
if errorlevel 1 exit /b 1
msbuild "%ue3dev%\Tools\UnrealSwarm\AgentInterface\AgentInterface.vcxproj" /nologo /v:minimal /p:Configuration=Release /p:Platform=Win32 /p:PlatformToolset=v143 /p:TargetFrameworkVersion=v4.8 /p:CLRSupport=true /p:WholeProgramOptimization=false /p:PostBuildEventUseInBuild=false /p:IntDir="%ue3dev%\Intermediate\AgentInterface\\"
if errorlevel 1 exit /b 1
msbuild "%ue3dev%\Src\UnrealBuildTool\UnrealBuildTool.csproj" /nologo /v:minimal /p:Configuration=Release /p:TargetFrameworkVersion=v4.8 /p:TargetFrameworkProfile= /p:BaseIntermediateOutputPath="%ue3dev%\Intermediate\UnrealBuildTool\obj\\"
if errorlevel 1 exit /b 1
set "ue3.bAllowManagedCode=True"
"%ue3dev%\Intermediate\UnrealBuildTool\Release\UnrealBuildTool.exe" UnrealEd Win32 Release %*
if errorlevel 1 exit /b 1
for /f "usebackq delims=" %%d in ("%UE3_EDITOR_DEPS%\dlls.txt") do (
    copy /y "%%~fd" "%ue3dev%\..\Binaries\Win32\" >nul
    if errorlevel 1 exit /b 1
)
exit /b 0
