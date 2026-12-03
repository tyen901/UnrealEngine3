#pragma once

#include "EngineLaunch.h"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace UE3::Launch
{
struct LaunchState
{
    std::wstring CommandLine;
    std::int32_t EngineVersion;
    bool IsEditor = false;
    bool IsGame = false;
    bool IsCommandlet = false;
    bool IsUnattended = false;
    bool Benchmarking = false;
    bool SeekFree = false;
    bool ExitRequested = false;
    bool UseWxWindows = false;
    bool PauseBeforeExit = false;
};

class EngineLoopServices
{
public:
    virtual ~EngineLoopServices() = default;
    virtual int PreInit(std::wstring_view Arguments, LaunchState& State) = 0;
    virtual bool HasFeedbackConsole() const = 0;
    virtual void VerifyShaderSources() = 0;
    virtual void LoadStartupPackages() = 0;
    virtual void LoadLocalShaderCache() = 0;
    virtual void PrepareNativeClasses() = 0;
    virtual EngineClassObjects& EngineObjects() = 0;
    virtual void FinishEngineInit(EngineInstance& Engine) = 0;
    virtual void Tick() = 0;
    virtual void Exit() noexcept = 0;
};

class EngineLoop
{
public:
    EngineLoop(LaunchState& State, EngineInstances& Globals, EngineLoopServices& Services) noexcept;

    int PreInit(std::wstring_view Arguments);
    int Init();
    void Tick() { Services.Tick(); }
    void Exit() noexcept { Services.Exit(); }

    LaunchState& ProcessState() noexcept { return State; }

private:
    LaunchState& State;
    EngineInstances& Globals;
    EngineLoopServices& Services;
};

struct WindowLaunchParameters
{
    void* Instance;
    void* PreviousInstance;
    int Show;
};

struct LaunchCalendarTime
{
    unsigned Year;
    unsigned Month;
    unsigned Day;
    unsigned Hour;
    unsigned Minute;
    unsigned Second;
};

class LaunchPlatform
{
public:
    virtual ~LaunchPlatform() = default;
    virtual LaunchCalendarTime LocalLaunchTime() const = 0;
    virtual void SetInitialCrashDumpNames(std::wstring_view Name) = 0;
    virtual void StartOpenAutomate(std::wstring_view Specification) = 0;
    virtual void FinishOpenAutomate() = 0;
    [[noreturn]] virtual void RequestForcedExit() = 0;
    virtual int EnterWx(EngineLoop& Loop, const WindowLaunchParameters& Windows) = 0;
    virtual std::optional<std::wstring> ResolveSplashBitmap(std::wstring_view Name) = 0;
    virtual void ShowSplash(std::wstring_view Filename) = 0;
    virtual void HideSplash() = 0;
};

std::wstring InitialCrashDumpName(std::int32_t EngineVersion, const LaunchCalendarTime& Local);
int GuardedMain(EngineLoop& Loop, LaunchPlatform& Platform, const WindowLaunchParameters& Windows,
                std::wstring_view ProcessCommandLine);
}
