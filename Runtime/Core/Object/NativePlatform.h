#pragma once

#include <cstdint>

namespace UE3::Core
{
constexpr bool AllowsRetailPcNative(std::uint8_t PlatformMask) noexcept
{
    constexpr std::uint8_t PcBit = 1;
    return PlatformMask == 0 || (PlatformMask & PcBit) != 0;
}
}
