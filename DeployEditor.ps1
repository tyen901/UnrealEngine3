param([string]$Destination = (Join-Path $PSScriptRoot 'out\ExampleEditor'))
$ErrorActionPreference = 'Stop'
$Destination = [IO.Path]::GetFullPath($ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Destination))
if (Test-Path -LiteralPath $Destination) { throw 'Use a new destination to avoid overwriting editor content or settings.' }
$files = @(
    'Binaries/Win32/ExampleGame.exe', 'Binaries/Win32/ExampleGame.exe.config',
    'Binaries/Win32/UE3ShaderCompileWorker.exe', 'Binaries/Win32/AgentInterface.dll',
    'Binaries/Win32/UnrealEdCSharp.dll', 'ExampleGame/Script/Manifest.txt',
    'ExampleGame/Content/Maps/ExampleEntry.umap', 'ExampleGame/Content/Maps/JoshContent.upk',
    'ExampleGame/Content/Sounds/SoundClassesAndModes.upk'
)
$manifest = Join-Path $PSScriptRoot 'out/editor/native-deps-Release/dlls.txt'
foreach ($dll in Get-Content -LiteralPath $manifest) {
    if ($dll) { $files += 'Binaries/Win32/' + [IO.Path]::GetFileName($dll) }
}
foreach ($relative in $files + @('ExampleGame/Script/ExampleGame.u','Engine/Content/Engine_MI_Shaders.upk')) {
    if (!(Test-Path -LiteralPath (Join-Path $PSScriptRoot $relative) -PathType Leaf)) {
        throw "Missing $relative. Run Setup.cmd and BuildEditor.cmd first."
    }
}
foreach ($relative in $files) {
    $target = Join-Path $Destination $relative
    $null = [IO.Directory]::CreateDirectory((Split-Path $target))
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot $relative) -Destination $target
}
foreach ($relative in 'Engine/Config','Engine/Content','Engine/EditorResources','Engine/Localization','Engine/Shaders','Engine/Splash','ExampleGame/Localization') {
    $target = Join-Path $Destination $relative
    $null = [IO.Directory]::CreateDirectory((Split-Path $target))
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot $relative) -Destination $target -Recurse -Exclude WorkingDirectory
}
$null = [IO.Directory]::CreateDirectory((Join-Path $Destination 'ExampleGame/Config'))
Copy-Item -Path "$PSScriptRoot/ExampleGame/Config/Default*.ini" -Destination "$Destination/ExampleGame/Config"
Copy-Item -Path "$PSScriptRoot/ExampleGame/Script/*.u" -Destination "$Destination/ExampleGame/Script"
Write-Host "Staged editor in $Destination"
