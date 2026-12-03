#pragma once

#include "../../Launch/GuardedMain.h"

namespace UE3::Platform
{
class WindowsLaunchPlatform : public Launch::LaunchPlatform
{
public:
    Launch::LaunchCalendarTime LocalLaunchTime() const final;
    [[noreturn]] void RequestForcedExit() final;
};
}
