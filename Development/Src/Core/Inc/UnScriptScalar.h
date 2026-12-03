#pragma once

#include <cstdint>
#include <variant>

namespace UE3::Core
{
enum class NativeBoolOperator : std::uint16_t
{
	Not = 129,
	And = 130,
	Xor = 131,
	Or = 132,
	Equal = 242,
	NotEqual = 243
};

using NativeBoolUnaryOperator = bool (*)(bool);
using NativeBoolBinaryOperator = bool (*)(bool, bool);
NativeBoolUnaryOperator FindNativeBoolUnaryOperator(std::uint16_t Index) noexcept;
NativeBoolBinaryOperator FindNativeBoolBinaryOperator(std::uint16_t Index) noexcept;

using NativeIntBinaryResult = std::variant<std::int32_t, bool>;
using NativeIntBinaryOperator = NativeIntBinaryResult (*)(std::int32_t Left, std::int32_t Right);
NativeIntBinaryOperator FindNativeIntBinaryOperator(std::uint16_t NativeIndex) noexcept;

using NativeFloatUnaryOperator = float (*)(float);
using NativeFloatBinaryResult = std::variant<float, bool>;

struct NativeFloatBinaryOperator
{
	NativeFloatBinaryResult (*Evaluate)(float, float);
	bool ReturnsBoolean;
};

NativeFloatUnaryOperator FindNativeFloatUnaryOperator(std::uint16_t Index) noexcept;
const NativeFloatBinaryOperator* FindNativeFloatBinaryOperator(std::uint16_t Index) noexcept;
}
