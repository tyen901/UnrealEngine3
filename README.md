# Unreal Engine 3 (10897)

## Build UnrealEd on Windows

Use Visual Studio 2022 Build Tools with MSVC 14.44 (x86 C++ and C++/CLI),
Windows SDK 10.0.26100, the .NET Framework 4.8 targeting pack, and LLVM 22.1.8.
Set `LLVM_ROOT` if LLVM is installed outside the default location.

```cmd
Setup.cmd
BuildUnrealEd.cmd
```

Setup fetches the pinned dependencies and two stock editor packages (15 MB total).
The build produces
`Binaries/Win32/UnrealEd.exe` and its shader worker. For build-only checks, stop
there; building does not launch the editor.

Compile the editor's UnrealScript packages before the first launch:

```cmd
pushd Binaries\Win32
UnrealEd.exe make -unattended -nopause
UnrealEd.exe editor
popd
```

After changing native UnrealScript declarations, run `UnrealEd.exe make -auto -unattended -nopause` to update the generated headers, then rebuild UnrealEd.

`BuildUnrealEd.cmd Debug` builds `Binaries/Win32/UnrealEd-Win32-Debug.exe`.
`RunUnrealEd.cmd [Debug|Release]` launches the editor.

## Example game

`ExampleGame` is a project folder next to `Engine`. `-project=ExampleGame`
points UnrealEd at it. The folder holds:

- `Config/Default*.ini`: the project settings.
- `Src/ExampleGame/Classes`: the UnrealScript classes `ExampleGameInfo` and
  `ExamplePawn`.
- `Content`: project packages and maps. `Setup.cmd` creates the empty folder.

The game runs on the engine's `Template_MidDay` map. Compiled script, shader
caches and the downloaded sound package go to `out/ExampleGame`.

Compile the project script after building UnrealEd:

```cmd
pushd Binaries\Win32
UnrealEd.exe make -project=ExampleGame -unattended -nopause
popd
```

`RunExampleGame.cmd [Debug|Release]` starts the game in a window.
`OpenExampleGame.cmd [Debug|Release]` opens `Template_MidDay` in the editor.
The first launch compiles shader caches for about a minute.

The engine still writes three generated locations inside tracked folders, and
`.gitignore` excludes them: `ExampleGame/Config/Example*.ini`,
`ExampleGame/Cloud` and `Engine/Shaders/WorkingDirectory/Example`.

To start a new game from the example, for a game named `Foo`:

1. Copy `ExampleGame` to `FooGame`.
2. Rename `FooGame/Src/ExampleGame` to `FooGame/Src/FooGame` and rename the
   classes inside it.
3. In `FooGame/Config`, replace `ExampleGame` in `DefaultGame.ini` and in the
   `ModPackages` entry of `DefaultEditor.ini`.
4. Copy `out/ExampleGame/Content/SoundClassesAndModes.upk` to
   `out/FooGame/Content`.
5. Pass `-project=FooGame` to `UnrealEd.exe make`, to the game and to the editor.

A list of useful references that people may need.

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
