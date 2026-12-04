#pragma once

#include "../../Launch/PcLaunch.h"
#include "WindowsLaunch.h"

struct _EXCEPTION_POINTERS;

namespace UE3::Platform
{
void RestartWindowsProcess(std::wstring_view CommandLine);

#if UE3_RETAIL_TD
void RequestRetailRelaunch();
#endif

struct WindowsCrashDumpPaths
{
    std::wstring Unicode;
    std::string Ansi;
    bool UseUnicode;
};
class WindowsProcessHost : public Launch::PcProcessHost, public WindowsLaunchPlatform
{
public:
    explicit WindowsProcessHost(std::wstring InMutexName);
    ~WindowsProcessHost() override;
    void InstallInvalidParameterHandler() final;
    Launch::PcLaunchClock ReadLaunchClock() final;
    std::wstring_view ProcessCommandLine() const final;
    bool AcquireInstance() final;
    void NotifyExistingInstance() final;
    void PostQuit() final;
    bool DebuggerAttached() const final;
    std::optional<int> RunStructured(Launch::EngineLoop& Loop, const Launch::WindowLaunchParameters& Windows,
                                     std::wstring_view ProcessCommandLine) final;
    Launch::LaunchPlatform& Frontend() noexcept final { return *this; }
    void ReleaseInstance() noexcept final;
    void RestartWithCommandLine(std::wstring_view CommandLine) final;
    void PauseBeforeExit() final;

    virtual void ShowInstanceError(std::wstring_view Text) = 0;
    virtual WindowsCrashDumpPaths CrashDumpPaths() const = 0;
    virtual void RecordStructuredCrash(_EXCEPTION_POINTERS& Information) = 0;

    void CaptureStructuredCrash(_EXCEPTION_POINTERS& Information);

private:
    std::wstring MutexName;
    void* InstanceMutex = nullptr;
};

int RunWindowsProcess(Launch::EngineLoop& Loop, WindowsProcessHost& Host, Launch::PcProcessState& Process,
                      const Launch::WindowLaunchParameters& Windows);
}
