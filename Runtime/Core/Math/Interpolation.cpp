#include "Interpolation.h"

#include <bit>
#include <cmath>

namespace UE3::Core
{
namespace
{
float InterpolationStep(float DeltaTime, float Speed) noexcept
{
    const float Step = DeltaTime * Speed;
    return Step >= 0.0f ? (Step <= 1.0f ? Step : 1.0f) : 0.0f;
}

std::int32_t NormalizeAxis(std::uint32_t Units) noexcept
{
    constexpr std::uint32_t FullTurn = 65536;
    constexpr std::int32_t HalfTurn = FullTurn / 2;
    const auto Axis = static_cast<std::int32_t>(Units % FullTurn);
    return Axis < HalfTurn ? Axis : Axis - static_cast<std::int32_t>(FullTurn);
}

std::int32_t InterpolateAxis(std::int32_t Current, std::int32_t Target, float Step) noexcept
{
    const auto Start = std::bit_cast<std::uint32_t>(Current);
    const auto Delta = NormalizeAxis(std::bit_cast<std::uint32_t>(Target) - Start);
    const auto Offset = static_cast<std::int32_t>(static_cast<float>(Delta) * Step);
    return NormalizeAxis(Start + std::bit_cast<std::uint32_t>(Offset));
}
}

Vector VInterpTo(Vector Current, Vector Target, float DeltaTime, float Speed) noexcept
{
    if (Speed == 0.0f || Current == Target)
        return Current;

    constexpr double SnapDistanceSquared = 0.0001;
    // The x87 length comparison retains the unrounded X subtraction.
    const auto X = static_cast<long double>(Target.X) - Current.X;
    const float Y = Target.Y - Current.Y;
    const float Z = Target.Z - Current.Z;
    const auto WideY = static_cast<long double>(Y);
    const auto WideZ = static_cast<long double>(Z);
    if (X * X + WideY * WideY + WideZ * WideZ < SnapDistanceSquared)
        return Target;

    const float Step = InterpolationStep(DeltaTime, Speed);
    return {Current.X + static_cast<float>(X) * Step, Current.Y + Y * Step, Current.Z + Z * Step};
}

Rotator RInterpTo(Rotator Current, Rotator Target, float DeltaTime, float Speed) noexcept
{
    if (Speed == 0.0f || Current == Target)
        return Current;

    const float Step = InterpolationStep(DeltaTime, Speed);
    return {InterpolateAxis(Current.Pitch, Target.Pitch, Step),
        InterpolateAxis(Current.Yaw, Target.Yaw, Step),
        InterpolateAxis(Current.Roll, Target.Roll, Step)};
}

float VSize2D(Vector Value) noexcept
{
    const auto X = static_cast<long double>(Value.X);
    const auto Y = static_cast<long double>(Value.Y);
    return static_cast<float>(std::sqrt(X * X + Y * Y));
}
}
