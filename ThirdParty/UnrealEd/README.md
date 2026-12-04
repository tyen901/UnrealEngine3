# UnrealEd dependencies

The editor compiles the checked-in dependency sources under `ThirdParty`.
The Win32 MSVC recipes still produce `includes.txt`, `libraries.txt` and
`dlls.txt` for UnrealBuildTool in `Dependencies`. That directory is build
output and can be recreated without Git or a network connection once the
pinned CMake and Ninja tools are installed.

The check for a source change is a fresh `UE3_EDITOR_DEPS` directory:

```cmd
SetupUnrealEd.cmd
BuildUnrealEd.cmd
BuildUnrealEd.cmd --compile-commands
```

Each source folder retains upstream notices and identifies its input release
or commit. Import source bytes before making editor compatibility edits.
Review both commits when updating a dependency. Do not add a configure-time
patch or source download. The upstream NVAPI Win32 link library is an SDK
input; locally built libraries and tool executables stay out of the repository.

Visual Studio, the Windows SDK and optional CUDA remain machine prerequisites.
This recipe does not provide the PhysX 2.8 SDK used by the separate retail
runtime.
