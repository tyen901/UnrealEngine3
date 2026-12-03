#include "ScriptScalarCast.h"

#include <array>
#include <limits>
#include <type_traits>

namespace UE3::Core
{
namespace
{
template<typename T>
constexpr ScriptPropertyType ScalarType()
{
    if constexpr (std::is_same_v<T, std::uint8_t>) return ScriptPropertyType::Byte;
    else if constexpr (std::is_same_v<T, std::int32_t>) return ScriptPropertyType::Int;
    else if constexpr (std::is_same_v<T, float>) return ScriptPropertyType::Float;
    else
    {
        static_assert(std::is_same_v<T, bool>);
        return ScriptPropertyType::Bool;
    }
}

std::int32_t TruncateToInt(float Value) noexcept
{
    constexpr float Int32Lower = -0x1p31f;
    constexpr float Int32Upper = 0x1p31f;
    if (Value >= Int32Lower && Value < Int32Upper)
        return static_cast<std::int32_t>(Value);
    return std::numeric_limits<std::int32_t>::min();
}

template<typename From, typename To>
ScriptScalarValue Convert(const ScriptScalarValue& Input)
{
    const auto Value = std::get<From>(Input);
    if constexpr (std::is_same_v<From, float> && !std::is_same_v<To, bool>)
        return static_cast<To>(TruncateToInt(Value));
    else
        return static_cast<To>(Value);
}

template<typename From, typename To>
constexpr ScriptScalarCast Cast{ScalarType<From>(), ScalarType<To>(), Convert<From, To>};

constexpr std::uint8_t FirstScalarCast = 0x3a;
constexpr std::array Casts{
    Cast<std::uint8_t, std::int32_t>, Cast<std::uint8_t, bool>, Cast<std::uint8_t, float>,
    Cast<std::int32_t, std::uint8_t>, Cast<std::int32_t, bool>, Cast<std::int32_t, float>,
    Cast<bool, std::uint8_t>, Cast<bool, std::int32_t>, Cast<bool, float>,
    Cast<float, std::uint8_t>, Cast<float, std::int32_t>, Cast<float, bool>
};
}

const ScriptScalarCast* FindScalarCast(std::uint8_t Index) noexcept
{
    if (Index < FirstScalarCast)
        return nullptr;
    const auto Slot = static_cast<std::size_t>(Index - FirstScalarCast);
    return Slot < Casts.size() ? &Casts[Slot] : nullptr;
}
}
