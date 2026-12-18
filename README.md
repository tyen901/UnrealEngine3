# Unreal Engine 3 (10897)

## Build the Win32 editor

This branch builds the original **ExampleGame Win32 Release** target (CL 1532151).
The editor is a mode of `ExampleGame.exe`, not a separate executable.

Install VS 2022 Build Tools (MSVC 14.44 x86/x64 and matching C++/CLI), Windows SDK
10.0.26100.0, .NET Framework 4.8 targeting pack, Git and the June 2010 DirectX runtime.
From a Windows command prompt at the checkout root:

```cmd
Setup.cmd "C:\path\to\Unreal Engine [v3.0] [07-22-2013].7z"
BuildEditor.cmd
pushd Binaries\Win32
ExampleGame.exe editor ExampleEntry.umap
popd
```

Use an authorized local copy of the July 2013 ZIP (despite its `.7z` extension),
or pass its extracted root containing `Engine` and `ExampleGame`. Setup imports
only the four missing uncooked packages listed in `Toolchains/RestoreEditorContent.ps1`.
It verifies new files by SHA-256 and leaves existing content alone. Once present,
run `Setup.cmd` without an argument. Setup downloads pinned dependencies and initializes
wxWidgets and FCollada. The archive's binaries, caches and SDKs are not installed.

For Visual Studio 2022, run `Setup.cmd` as above, open `Development\Src\UE3.sln`,
select **Release | Win32** and set **ExampleGame Win32** as the startup project.
Build Solution calls `BuildEditor.cmd`. F5 starts the editor from `Binaries\Win32`.

`BuildEditor.cmd` builds the dependencies, shader worker, UnrealBuildTool and editor,
then runs `make -full`. The first editor launch compiles shaders. Omit the map argument
for normal editor startup. Logs are under `ExampleGame\Logs`.

## Stage a local editor installation

```cmd
powershell -NoProfile -ExecutionPolicy Bypass -File DeployEditor.ps1
pushd out\ExampleEditor\Binaries\Win32
ExampleGame.exe editor ExampleEntry.umap
popd
```

Pass `-Destination` to stage into a different **new** directory. Keep the staged tree
intact and writable. Use Windows with the x86 Visual C++ runtime, .NET Framework 4.8
and DirectX runtime installed. This is a local editor deployment, not a redistributable
SDK or a cooked game. It does not include Lightmass or Swarm build services.

The Win32 configuration omits unavailable PhysX/APEX, FBX, FaceFX, Bink, Scaleform,
Perforce, Recast and speech middleware. Asset journaling uses the project's offline
settings. Editor startup does not imply those tools or simulations are available.

## Upstream references

## Variables
- GNames
  - [UnrealEngine3/Development/Src/Core/Inc/UnName.h#L572](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Core/Inc/UnName.h#L572)
- GObjects
  - [UnrealEngine3/Development/Src/Core/Inc/UnObjBas.h#L1178](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Core/Inc/UnObjBas.h#L1178)
- GMalloc
  - [UnrealEngine3/Development/Src/Core/Src/Core.cpp#L390](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Core/Src/Core.cpp#L390)
  - [UnrealEngine3/Development/LightmassCore/Inc/LMMemory.h#L109](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Tools/UnrealLightmass/LightmassCore/Inc/LMMemory.h#L109)
  - [UnrealEngine3/Development/LightmassCore/Src/LMMemory.cpp#L14](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Tools/UnrealLightmass/LightmassCore/Src/LMMemory.cpp#L14)
  - [UnrealEngine3/Development/LightmassCore/Src/LMMemory.cpp#L49](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Tools/UnrealLightmass/LightmassCore/Inc/LMMemory.h#L49)

 ## Files
- AES Encryption & Decryption
  - [UnrealEngine3/Development/Src/Core/Src/AES.cpp](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Core/Src/AES.cpp)
- FColorList RGB Values
  - [UnrealEngine3/Runtime/Core/Private/Math/ColorList.cpp#L212](https://github.com/EpicGames/UnrealEngine/blob/release/Engine/Source/Runtime/Core/Private/Math/ColorList.cpp#L212)

## Functions
- ProcessEvent
  - [UnrealEngine3/Development/Src/Core/Src/UnCorSc.cpp#L6270](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Core/Src/UnCorSc.cpp#L6270)
- ProcessInternal
  - [UnrealEngine3/Development/Src/Core/Src/UnCorSc.cpp#L6191](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Core/Src/UnCorSc.cpp#L6191)
- ProcessDelegate
  - [UnrealEngine3/Development/Src/Core/Src/UnCorSc.cpp#L6408](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Core/Src/UnCorSc.cpp#L6408)
- CallFunction
  - [UnrealEngine3/Development/Src/Core/Src/UnCorSc.cpp#L5933](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Core/Src/UnCorSc.cpp#L5933)
- GCreateMalloc
  - [UnrealEngine3/Development/Src/Launch/Src/LaunchEngineLoop.cpp#L248](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Launch/Src/LaunchEngineLoop.cpp#L248)
- LoadFileAndDecrypt
  - [UnrealEngine3/Development/Src/Engine/Src/ScriptPlatformInterface.cpp#L31](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Engine/Src/ScriptPlatformInterface.cpp#L31)
- appLoadFileToArray
  - [UnrealEngine3/Development/Src/Core/Src/UnMisc.cpp#L3222](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Core/Src/UnMisc.cpp#L3222)

## Classes
- UObject
  - [UnrealEngine3/Development/Src/Core/Inc/UnObjBas.h#L1070](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Core/Inc/UnObjBas.h#L1070)
- UPackage
  - [UnrealEngine3/Development/Src/Core/Inc/UnCorObj.h#L133](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Core/Inc/UnCorObj.h#L133)
- UField
  - [UnrealEngine3/Development/Src/Core/Inc/UnClass.h#L79](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Core/Inc/UnClass.h#L79)
- UEnum
  - [UnrealEngine3/Development/Src/Core/Inc/UnClass.h#L519](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Core/Inc/UnClass.h#L519)
- UConst
  - [UnrealEngine3/Development/Src/Core/Inc/UnClass.h#L983](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Core/Inc/UnClass.h#L983)
- UProperty
  - [UnrealEngine3/Development/Src/Core/Inc/UnType.h#L135](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Core/Inc/UnType.h#L135)
- UStruct
  - [UnrealEngine3/Development/Src/Core/Inc/UnClass.h#L171](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Core/Inc/UnClass.h#L171)
- UFunction
  - [UnrealEngine3/Development/Src/Core/Inc/UnClass.h#L377](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Core/Inc/UnClass.h#L377)
- UScriptStruct
  - [UnrealEngine3/Development/Src/Core/Inc/UnClass.h#L320](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Core/Inc/UnClass.h#L320)
- UState
  - [UnrealEngine3/Development/Src/Core/Inc/UnClass.h#L468](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Core/Inc/UnClass.h#L468)
- UClass
  - [UnrealEngine3/Development/Src/Core/Inc/UnClass.h#L632](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Core/Inc/UnClass.h#L632)
- UStructProperty
  - [UnrealEngine3/Development/Src/Core/Inc/UnType.h#L1353](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Core/Inc/UnType.h#L1353)
- UStrProperty
  - [UnrealEngine3/Development/Src/Core/Inc/UnType.h#L1089](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Core/Inc/UnType.h#L1089)
- UObjectProperty
  - [UnrealEngine3/Development/Src/Core/Inc/UnType.h#L784](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Core/Inc/UnType.h#L784)
- UClassProperty
  - [UnrealEngine3/Development/Src/Core/Inc/UnType.h#L933](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Core/Inc/UnType.h#L933)
- UComponentProperty
  - [UnrealEngine3/Development/Src/Core/Inc/UnType.h#L896](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Core/Inc/UnType.h#L896)
- UNameProperty
  - [UnrealEngine3/Development/Src/Core/Inc/UnType.h#L1053](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Core/Inc/UnType.h#L1053)
- UMapProperty
  - [UnrealEngine3/Development/Src/Core/Inc/UnType.h#L1233](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Core/Inc/UnType.h#L1233)
- UIntProperty
  - [UnrealEngine3/Development/Src/Core/Inc/UnType.h#L658](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Core/Inc/UnType.h#L658)
- UInterfaceProperty
  - [UnrealEngine3/Development/Src/Core/Inc/UnType.h#L980](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Core/Inc/UnType.h#L980)
- UFloatProperty
  - [UnrealEngine3/Development/Src/Core/Inc/UnType.h#L747](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Core/Inc/UnType.h#L747)
- UDelegateProperty
  - [UnrealEngine3/Development/Src/Core/Inc/UnType.h#L1461](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Core/Inc/UnType.h#L1461)
- UByteProperty
  - [UnrealEngine3/Development/Src/Core/Inc/UnType.h#L607](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Core/Inc/UnType.h#L607)
- UBoolProperty
  - [UnrealEngine3/Development/Src/Core/Inc/UnType.h#L695](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Core/Inc/UnType.h#L695)
- UArrayProperty
  - [UnrealEngine3/Development/Src/Core/Inc/UnType.h#L1129](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Core/Inc/UnType.h#L1129)

## Structs
- FMalloc
  - [UnrealEngine3/Development/Tools/UnrealLightmass/LightmassCore/Inc/LMMemory.h#L49](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Tools/UnrealLightmass/LightmassCore/Inc/LMMemory.h#L49)
- FGuid
  - [UnrealEngine3/Engine/Source/Runtime/Core/Public/Misc/Guid.h#L108](https://github.com/EpicGames/UnrealEngine/blob/release/Engine/Source/Runtime/Core/Public/Misc/Guid.h#L108)
- FNameEntry
  - [UnrealEngine3/Development/Src/Core/Inc/UnName.h#L74](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Core/Inc/UnName.h#L74)
- FName
  - [UnrealEngine3/Development/Src/Core/Inc/UnName.h#L262](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Core/Inc/UnName.h#L262)
- FScriptDelegate
  - [UnrealEngine3/Development/Src/Core/Inc/UnObjBas.h#L3454](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Core/Inc/UnObjBas.h#L3454)
- FOutputDevice
  - [UnrealEngine3/Development/Src/Core/Inc/Core.h #L702](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Core/Inc/Core.h#L702)
- FFrame
  - [UnrealEngine3/Development/Src/Core/Inc/UnStack.h#L283](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Core/Inc/UnStack.h#L283)
- FResource
  - [UnrealEngine3/Development/Src/Engine/Inc/RenderResource.h](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Engine/Inc/RenderResource.h)
- FTextureResource
  - [UnrealEngine3/Development/Src/Engine/Inc/RenderResource.h#L47](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/Engine/Inc/UnTex.h#L47)
- FD3D11Texture
  - [UnrealEngine3/Development/Src/D3D11Drv/Inc/D3D11Resources.h#L72](https://github.com/CodeRedModding/UnrealEngine3/blob/main/Development/Src/D3D11Drv/Inc/D3D11Resources.h#L72)
