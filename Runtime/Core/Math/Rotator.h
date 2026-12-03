#pragma once

#include <bit>
#include <cstdint>

namespace UE3::Core
{
struct Rotator
{
    std::int32_t Pitch;
    std::int32_t Yaw;
    std::int32_t Roll;

    bool operator==(const Rotator&) const = default;

    friend Rotator operator+(Rotator A, Rotator B) noexcept
    {
        const auto Add = [](std::int32_t Left, std::int32_t Right)
        {
            return std::bit_cast<std::int32_t>(
                std::bit_cast<std::uint32_t>(Left) + std::bit_cast<std::uint32_t>(Right));
        };
        return {Add(A.Pitch, B.Pitch), Add(A.Yaw, B.Yaw), Add(A.Roll, B.Roll)};
    }
};
}
