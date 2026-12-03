#include "PcLaunch.h"

namespace UE3::Launch
{
std::wstring MakeRestartCommandLine(std::wstring_view FullCommandLine)
{
    constexpr std::wstring_view Switch = L" -nostartupmovies";
    constexpr std::size_t BufferCapacity = 256;
    auto Line = std::wstring(FullCommandLine.substr(0, BufferCapacity - 1));
    Line.append(Switch.substr(0, BufferCapacity - 1 - Line.size()));
    return Line;
}

int RunPcProcess(EngineLoop& Loop, PcProcessHost& Host, PcProcessState& Process,
                 const WindowLaunchParameters& Windows)
{
    Host.InstallInvalidParameterHandler();
    Process.Clock = Host.ReadLaunchClock();
    Host.SetInitialGameName(L"None");
    Process.Started = true;
    Process.Instance = Windows.Instance;
    const auto CommandLine = Host.ProcessCommandLine();

    if (!Host.AcquireInstance())
    {
        Host.NotifyExistingInstance();
        Host.PostQuit();
        Loop.ProcessState().ExitRequested = true;
    }

    int Result;
    if (Host.DebuggerAttached())
    {
        Result = GuardedMain(Loop, Host.Frontend(), Windows, CommandLine);
    }
    else
    {
        Process.Guarded = true;
        if (const auto Guarded = Host.RunStructured(Loop, Windows, CommandLine))
        {
            Result = *Guarded;
            Process.Guarded = false;
        }
        else
        {
            Host.ReleaseInstance();
            Result = 1;
            Host.HandleCriticalError();
            Host.ShutdownAfterCriticalError();
        }
    }

    Host.ExitCore();
    Host.ReleaseInstance();

    if (Process.RestartRequested)
        Host.RestartWithCommandLine(MakeRestartCommandLine(Host.ProcessCommandLine()));
    if (Loop.ProcessState().PauseBeforeExit)
        Host.PauseBeforeExit();

    Process.Started = false;
    return Result;
}
}
