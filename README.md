# Unreal Engine 3 (10897)

## Windows

Install Visual Studio 2022 Build Tools with the MSVC 14.44 x86 C++ and C++/CLI
toolset, Windows SDK 10.0.26100 and the .NET Framework 4.8 targeting pack.
Install the [DirectX End-User Runtimes (June 2010)](https://www.microsoft.com/en-us/download/details.aspx?id=8109)
for the Direct3D 9 runtime.

```cmd
Setup.cmd
BuildUnrealEd.cmd
pushd Binaries\Win32
UnrealEd.exe make -unattended -nopause
popd
RunUnrealEd.cmd
```

Setup prepares the pinned dependencies. The build produces UnrealEd and
its shader worker. Make writes the stock material and audio packages from
source, then compiles the editor's UnrealScript packages.

## Example game

```cmd
pushd Binaries\Win32
UnrealEd.exe make -project=ExampleGame -unattended -nopause
popd
RunExampleGame.cmd
OpenExampleGame.cmd
```

The sample opens `Template_MidDay`. Project defaults and UnrealScript sources
are in `ExampleGame`; build and shader outputs are generated locally.
Use `BuildUnrealEd.cmd Debug` and append `Debug` to the launch commands for
the Debug build.

Pass `-exec=<file>` to the editor or game to run local console commands at startup.
