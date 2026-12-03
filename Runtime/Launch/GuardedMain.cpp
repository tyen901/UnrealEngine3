#include "GuardedMain.h"
#include "LaunchCommandLine.h"

#include <array>
#include <cwchar>
#include <stdexcept>

namespace UE3::Launch
{
EngineLoop::EngineLoop(LaunchState& State, EngineInstances& Globals, EngineLoopServices& Services) noexcept
    : State(State), Globals(Globals), Services(Services)
{
}

int EngineLoop::PreInit(std::wstring_view Arguments)
{
    const auto Result = Services.PreInit(Arguments, State);
    if (State.IsCommandlet)
    {
        State.PauseBeforeExit = !Services.HasFeedbackConsole() && !State.IsUnattended &&
                                !HasCommandLineSwitch(State.CommandLine, L"NOPAUSE");
        if (Result == 0 && HasCommandLineSwitch(State.CommandLine, L"NOPAUSEONSUCCESS"))
            State.PauseBeforeExit = false;
    }
    return Result;
}

int EngineLoop::Init()
{
    Services.VerifyShaderSources();
    Services.LoadStartupPackages();
    if (!State.SeekFree)
        Services.LoadLocalShaderCache();
    Services.PrepareNativeClasses();
    ConstructLaunchEngine(Globals, Services.EngineObjects(), State.CommandLine, State.IsEditor, State.Benchmarking);
    Services.FinishEngineInit(*Globals.Engine);
    return 0;
}

std::wstring InitialCrashDumpName(std::int32_t EngineVersion, const LaunchCalendarTime& Local)
{
    std::array<wchar_t, 128> Buffer;
    const auto Count = std::swprintf(Buffer.data(), Buffer.size(), L"unreal-v%lld-%u.%02u.%02u-%02u.%02u.%02u.dmp",
        static_cast<long long>(EngineVersion), Local.Year, Local.Month, Local.Day, Local.Hour, Local.Minute, Local.Second);
    if (Count < 0)
        throw std::runtime_error("Cannot format initial crash-dump name");
    return std::wstring(Buffer.data(), static_cast<std::size_t>(Count));
}

namespace
{
struct EngineLoopCleanup
{
    EngineLoop& Loop;
    ~EngineLoopCleanup() { Loop.Exit(); }
};

bool StartAutomation(std::wstring_view Arguments, LaunchPlatform& Platform)
{
    bool Started = false;
    for (auto Token = ConsumeCommandLineToken(Arguments); !Token.empty(); Token = ConsumeCommandLineToken(Arguments))
    {
        constexpr std::wstring_view Switch = L"-openautomate";
        if (Token.size() != Switch.size())
            continue;
#ifdef _WIN32
        const auto Match = ::_wcsnicmp(Token.data(), Switch.data(), Switch.size()) == 0;
#else
        const auto Match = ::wcsncasecmp(Token.data(), Switch.data(), Switch.size()) == 0;
#endif
        if (Match)
        {
            const auto Specification = ConsumeCommandLineToken(Arguments);
            if (Specification.empty())
                Platform.RequestForcedExit();
            else
            {
                Platform.StartOpenAutomate(Specification);
                Started = true;
            }
        }
    }
    return Started;
}
}

int GuardedMain(EngineLoop& Loop, LaunchPlatform& Platform, const WindowLaunchParameters& Windows,
                std::wstring_view ProcessCommandLine)
{
    EngineLoopCleanup Cleanup{Loop};
    auto& State = Loop.ProcessState();
    Platform.SetInitialCrashDumpNames(InitialCrashDumpName(State.EngineVersion, Platform.LocalLaunchTime()));

    const auto Arguments = RemoveExecutableName(ProcessCommandLine);
    const auto PreInitResult = Loop.PreInit(Arguments);
    State.UseWxWindows = UsesWxWindows(State.CommandLine, State.IsEditor);
    if (PreInitResult != 0 || State.ExitRequested)
        return PreInitResult;

    const auto Automation = StartAutomation(Arguments, Platform);
    if (State.UseWxWindows)
        return Platform.EnterWx(Loop, Windows);

    const auto Splash = GetSplashBitmap(State.CommandLine, State.IsEditor);
    if (!Splash.empty())
    {
        if (const auto Filename = Platform.ResolveSplashBitmap(Splash))
            Platform.ShowSplash(*Filename);
    }

    const auto InitResult = Loop.Init();
    if (!State.IsGame)
        Platform.HideSplash();

    if (Automation)
        Platform.FinishOpenAutomate();
    else
    {
        while (!State.ExitRequested)
            Loop.Tick();
    }
    return InitResult;
}
}
