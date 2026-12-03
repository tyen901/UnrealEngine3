#pragma once

#include "GuardedMain.h"

namespace UE3::Launch
{
struct PcLaunchClock
{
    double SecondsPerCycle;
    double StartTime;
};

struct PcProcessState
{
    PcLaunchClock Clock{};
    void* Instance = nullptr;
    bool Started = false;
    bool Guarded = false;
    bool RestartRequested = false;
};

class PcProcessHost
{
public:
    virtual ~PcProcessHost() = default;
    virtual void InstallInvalidParameterHandler() = 0;
    virtual PcLaunchClock ReadLaunchClock() = 0;
    virtual void SetInitialGameName(std::wstring_view Name) = 0;
    virtual std::wstring_view ProcessCommandLine() const = 0;
    virtual bool AcquireInstance() = 0;
    virtual void NotifyExistingInstance() = 0;
    virtual void PostQuit() = 0;
    virtual bool DebuggerAttached() const = 0;
    virtual std::optional<int> RunStructured(EngineLoop& Loop, const WindowLaunchParameters& Windows,
                                             std::wstring_view ProcessCommandLine) = 0;
    virtual LaunchPlatform& Frontend() noexcept = 0;
    virtual void ReleaseInstance() noexcept = 0;
    virtual void HandleCriticalError() = 0;
    virtual void ShutdownAfterCriticalError() = 0;
    virtual void ExitCore() = 0;
    virtual void RestartWithCommandLine(std::wstring_view CommandLine) = 0;
    virtual void PauseBeforeExit() = 0;
};

std::wstring MakeRestartCommandLine(std::wstring_view FullCommandLine);
int RunPcProcess(EngineLoop& Loop, PcProcessHost& Host, PcProcessState& Process,
                 const WindowLaunchParameters& Windows);
}
