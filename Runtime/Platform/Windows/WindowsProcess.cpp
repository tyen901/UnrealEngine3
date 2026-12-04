#include "WindowsProcess.h"
#include "WindowsStructuredException.h"

#include <array>
#include <cstdlib>
#include <system_error>
#include <utility>
#include <windows.h>
#include <dbghelp.h>

namespace UE3::Platform
{
namespace
{
void InvalidParameter(const wchar_t*, const wchar_t*, const wchar_t*, unsigned int, std::uintptr_t)
{
}

struct GuardedCall
{
    WindowsProcessHost& Host;
    Launch::EngineLoop& Loop;
    const Launch::WindowLaunchParameters& Windows;
    std::wstring_view CommandLine;
};

int InvokeGuarded(void* Context)
{
    const auto& Call = *static_cast<GuardedCall*>(Context);
    return Launch::GuardedMain(Call.Loop, Call.Host, Call.Windows, Call.CommandLine);
}

int CaptureFault(void* Context, void* Information)
{
    const auto& Call = *static_cast<GuardedCall*>(Context);
    Call.Host.CaptureStructuredCrash(*static_cast<EXCEPTION_POINTERS*>(Information));
    return EXCEPTION_EXECUTE_HANDLER;
}
}

WindowsProcessHost::WindowsProcessHost(std::wstring InMutexName)
    : MutexName(std::move(InMutexName))
{
}

WindowsProcessHost::~WindowsProcessHost()
{
    ReleaseInstance();
}

void WindowsProcessHost::InstallInvalidParameterHandler()
{
    ::_set_invalid_parameter_handler(InvalidParameter);
}

Launch::PcLaunchClock WindowsProcessHost::ReadLaunchClock()
{
    LARGE_INTEGER Frequency;
    LARGE_INTEGER Start;
    if (!::QueryPerformanceFrequency(&Frequency) || !::QueryPerformanceCounter(&Start))
        throw std::system_error(static_cast<int>(::GetLastError()), std::system_category(), "QueryPerformanceCounter");

    constexpr double TimerOrigin = 16777216.0;
    const double SecondsPerCycle = 1.0 / static_cast<double>(Frequency.QuadPart);
    return {SecondsPerCycle, static_cast<double>(Start.QuadPart) * SecondsPerCycle + TimerOrigin};
}

std::wstring_view WindowsProcessHost::ProcessCommandLine() const
{
    return ::GetCommandLineW();
}

bool WindowsProcessHost::AcquireInstance()
{
    const HANDLE Mutex = ::CreateMutexW(nullptr, TRUE, MutexName.c_str());
    const auto Error = ::GetLastError();
    if (!Mutex)
        return false;
    if (Error == ERROR_ALREADY_EXISTS)
    {
        ::CloseHandle(Mutex);
        return false;
    }
    InstanceMutex = Mutex;
    return true;
}

void WindowsProcessHost::NotifyExistingInstance()
{
    std::array<char, 1024> Message{};
    const auto Size = ::FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM, nullptr, ERROR_SERVICE_ALREADY_RUNNING, 0,
                                       Message.data(), static_cast<DWORD>(Message.size()), nullptr);
    if (Size == 0)
    {
        ShowInstanceError({});
        return;
    }

    const int Count = ::MultiByteToWideChar(CP_ACP, 0, Message.data(), static_cast<int>(Size), nullptr, 0);
    std::wstring Wide(static_cast<std::size_t>(Count), L'\0');
    if (Count)
        ::MultiByteToWideChar(CP_ACP, 0, Message.data(), static_cast<int>(Size), Wide.data(), Count);
    ShowInstanceError(Wide);
}

void WindowsProcessHost::PostQuit()
{
    ::PostQuitMessage(0);
}

bool WindowsProcessHost::DebuggerAttached() const
{
    return ::IsDebuggerPresent() != FALSE;
}

std::optional<int> WindowsProcessHost::RunStructured(Launch::EngineLoop& Loop, const Launch::WindowLaunchParameters& Windows,
                                                      std::wstring_view CommandLine)
{
    GuardedCall Call{*this, Loop, Windows, CommandLine};
    int Result;
    if (RunWin32Structured(InvokeGuarded, CaptureFault, &Call, &Result))
        return Result;
    return std::nullopt;
}

void WindowsProcessHost::CaptureStructuredCrash(EXCEPTION_POINTERS& Information)
{
    const auto Paths = CrashDumpPaths();
    const auto File = Paths.UseUnicode
        ? ::CreateFileW(Paths.Unicode.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr)
        : ::CreateFileA(Paths.Ansi.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);

    if (File != INVALID_HANDLE_VALUE)
    {
        MINIDUMP_EXCEPTION_INFORMATION Exception{::GetCurrentThreadId(), &Information, TRUE};
        ::MiniDumpWriteDump(::GetCurrentProcess(), ::GetCurrentProcessId(), File, MiniDumpNormal, &Exception,
                            nullptr, nullptr);
        ::CloseHandle(File);
    }

    RecordStructuredCrash(Information);
}

void WindowsProcessHost::ReleaseInstance() noexcept
{
    if (InstanceMutex)
    {
        ::ReleaseMutex(InstanceMutex);
        ::CloseHandle(InstanceMutex);
        InstanceMutex = nullptr;
    }
}

void RestartWindowsProcess(std::wstring_view CommandLine)
{
    STARTUPINFOW Startup;
    PROCESS_INFORMATION Child;
    ::GetStartupInfoW(&Startup);
    auto WritableLine = std::wstring(CommandLine);
    if (::CreateProcessW(nullptr, WritableLine.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &Startup, &Child))
    {
        ::CloseHandle(Child.hThread);
        ::CloseHandle(Child.hProcess);
    }
}

void WindowsProcessHost::RestartWithCommandLine(std::wstring_view CommandLine)
{
    RestartWindowsProcess(CommandLine);
}

void WindowsProcessHost::PauseBeforeExit()
{
    ::Sleep(INFINITE);
}

int RunWindowsProcess(Launch::EngineLoop& Loop, WindowsProcessHost& Host, Launch::PcProcessState& Process,
                      const Launch::WindowLaunchParameters& Windows)
{
    return Launch::RunPcProcess(Loop, Host, Process, Windows);
}
}
