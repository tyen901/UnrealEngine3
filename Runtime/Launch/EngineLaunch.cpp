#include "EngineLaunch.h"
#include "LaunchCommandLine.h"

namespace UE3::Launch
{
void ConstructLaunchEngine(EngineInstances& Globals, EngineClassObjects& Objects, std::wstring_view Arguments,
                           bool IsEditor, bool Benchmarking)
{
    const auto Kind = IsEditor ? EngineClassKind::UnrealEdEngine : EngineClassKind::GameEngine;
    auto& Engine = Objects.ConstructConfiguredEngine(Kind);
    if (IsEditor)
    {
        Globals.UnrealEd = &Engine;
        Globals.Editor = &Engine;
    }
    Globals.Engine = &Engine;
    if (Benchmarking || HasCommandLineSwitch(Arguments, L"NOSOUND"))
        Engine.DisableSound();
    Engine.Init(Arguments);
}
}
