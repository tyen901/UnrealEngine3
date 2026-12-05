@echo off
setlocal
pushd "%~dp0" || exit /b 1

set "config=%~1"
if not defined config set "config=Release"
if /i "%config%"=="Debug" (set "config=Debug") else if /i "%config%"=="Release" (set "config=Release") else (
    echo Usage: BuildUnrealEd.cmd [Debug^|Release] 1>&2
    popd
    exit /b 1
)

call "Toolchains\Win32Env.cmd"
if errorlevel 1 goto finish
set "cmake=%UE3_TOOLCHAIN%\cmake\bin\cmake.exe"
if not exist "%cmake%" (
    echo Run Setup.cmd before building UnrealEd. 1>&2
    popd
    exit /b 1
)

set "build=%CD%\out\editor"
set "UE3_EDITOR_DEPS=%build%\native-deps-%config%"
"%cmake%" -S "Development\Src\UnrealEd" -B "%UE3_EDITOR_DEPS%" -G Ninja -DCMAKE_BUILD_TYPE=%config% -DCMAKE_C_COMPILER=cl -DCMAKE_CXX_COMPILER=cl
if errorlevel 1 goto finish
"%cmake%" --build "%UE3_EDITOR_DEPS%" --target UnrealEdDependencies
if errorlevel 1 goto finish

if not exist "%UE3_EDITOR_DEPS%\resources\" mkdir "%UE3_EDITOR_DEPS%\resources"
mc.exe -h "%UE3_EDITOR_DEPS%\resources" -r "%UE3_EDITOR_DEPS%\resources" "Development\Src\Launch\Resources\Messages.mc"
if errorlevel 1 goto finish

set "worker=%build%\shader-worker"
"%cmake%" -S "Development\Tools\ShaderCompileWorker" -B "%worker%" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=cl
if errorlevel 1 goto finish
"%cmake%" --build "%worker%" --target ShaderCompileWorker
if errorlevel 1 goto finish

rem UBT finds Development/Src relative to its executable.
set "ubt=%CD%\Development\Intermediate\UnrealBuildTool\Release"
"%UE3_VS_ROOT%\MSBuild\Current\Bin\MSBuild.exe" "Development\Src\UnrealBuildTool\UnrealBuildTool.csproj" /nologo /verbosity:minimal /p:Configuration=Release /p:TargetFrameworkVersion=v4.8 /p:TargetFrameworkProfile= "/p:OutDir=%ubt%\\" "/p:IntermediateOutputPath=%build%\ubt-obj\\"
if errorlevel 1 goto finish

set "ue3.bAllowManagedCode=True"
"%ubt%\UnrealBuildTool.exe" UnrealEd Win32 %config%
if errorlevel 1 goto finish
copy /y "%worker%\bin\UE3ShaderCompileWorker.exe" "Binaries\Win32\UE3ShaderCompileWorker.exe" >nul
if errorlevel 1 goto finish
copy /y "%worker%\bin\UE3ShaderCompileWorker.pdb" "Binaries\Win32\UE3ShaderCompileWorker.pdb" >nul

:finish
set "result=%errorlevel%"
popd
exit /b %result%
