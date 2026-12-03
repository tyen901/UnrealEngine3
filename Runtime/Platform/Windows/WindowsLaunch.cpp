#include "WindowsLaunch.h"

#include <windows.h>

namespace UE3::Platform
{
Launch::LaunchCalendarTime WindowsLaunchPlatform::LocalLaunchTime() const
{
    SYSTEMTIME Time;
    ::GetLocalTime(&Time);
    return {Time.wYear, Time.wMonth, Time.wDay, Time.wHour, Time.wMinute, Time.wSecond};
}

void WindowsLaunchPlatform::RequestForcedExit()
{
    ::ExitProcess(1);
}
}
