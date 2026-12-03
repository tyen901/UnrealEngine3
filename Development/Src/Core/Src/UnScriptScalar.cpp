#include "UnScriptScalar.h"
#include "UnScriptScalarOps.h"

#include <array>

namespace UE3::Core
{
namespace
{
template<auto Operation>
NativeIntBinaryResult IntResult(std::int32_t A, std::int32_t B) { return Operation(A, B); }

template<auto Operation>
NativeFloatBinaryResult FloatResult(float A, float B) { return Operation(A, B); }

constexpr std::uint16_t FirstIntBinaryOperator = 144;
constexpr std::array<NativeIntBinaryOperator, 15> IntBinaryOperators{
	IntResult<Scalar::MultiplyInt>, nullptr, IntResult<Scalar::AddInt>, IntResult<Scalar::SubtractInt>,
	IntResult<Scalar::LeftShiftInt>, IntResult<Scalar::RightShiftInt>,
	IntResult<Scalar::LessInt>, IntResult<Scalar::GreaterInt>,
	IntResult<Scalar::LessEqualInt>, IntResult<Scalar::GreaterEqualInt>,
	IntResult<Scalar::EqualInt>, IntResult<Scalar::NotEqualInt>,
	IntResult<Scalar::AndInt>, IntResult<Scalar::XorInt>, IntResult<Scalar::OrInt>
};

constexpr NativeFloatBinaryOperator Multiply{FloatResult<Scalar::MultiplyFloat>, false};
constexpr NativeFloatBinaryOperator Add{FloatResult<Scalar::AddFloat>, false};
constexpr NativeFloatBinaryOperator Subtract{FloatResult<Scalar::SubtractFloat>, false};
constexpr NativeFloatBinaryOperator FloatComparisons[]{
	{FloatResult<Scalar::LessFloat>, true}, {FloatResult<Scalar::GreaterFloat>, true},
	{FloatResult<Scalar::LessEqualFloat>, true}, {FloatResult<Scalar::GreaterEqualFloat>, true},
	{FloatResult<Scalar::EqualFloat>, true}, {FloatResult<Scalar::NotEqualFloat>, true}
};
constexpr std::uint16_t FirstFloatComparison = 176;
}

NativeBoolUnaryOperator FindNativeBoolUnaryOperator(std::uint16_t Index) noexcept
{
	return Index == static_cast<std::uint16_t>(NativeBoolOperator::Not) ? Scalar::NotBool : nullptr;
}

NativeBoolBinaryOperator FindNativeBoolBinaryOperator(std::uint16_t Index) noexcept
{
	switch (static_cast<NativeBoolOperator>(Index))
	{
	case NativeBoolOperator::Equal: return Scalar::EqualBool;
	case NativeBoolOperator::Xor:
	case NativeBoolOperator::NotEqual: return Scalar::NotEqualBool;
	default: return nullptr;
	}
}

NativeIntBinaryOperator FindNativeIntBinaryOperator(std::uint16_t Index) noexcept
{
	constexpr std::uint16_t UnsignedRightShift = 196;
	if (Index == UnsignedRightShift)
		return IntResult<Scalar::UnsignedRightShiftInt>;
	if (Index < FirstIntBinaryOperator)
		return nullptr;
	const auto At = static_cast<std::size_t>(Index - FirstIntBinaryOperator);
	return At < IntBinaryOperators.size() ? IntBinaryOperators[At] : nullptr;
}

NativeFloatUnaryOperator FindNativeFloatUnaryOperator(std::uint16_t Index) noexcept
{
	switch (Index)
	{
	case 169: return Scalar::NegateFloat;
	case 186: return Scalar::AbsoluteFloat;
	default: return nullptr;
	}
}

const NativeFloatBinaryOperator* FindNativeFloatBinaryOperator(std::uint16_t Index) noexcept
{
	switch (Index)
	{
	case 171: return &Multiply;
	case 174: return &Add;
	case 175: return &Subtract;
	default:
		return Index >= FirstFloatComparison && Index < FirstFloatComparison + std::size(FloatComparisons)
			? &FloatComparisons[Index - FirstFloatComparison] : nullptr;
	}
}
}
