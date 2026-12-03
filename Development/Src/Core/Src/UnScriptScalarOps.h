#pragma once

#include <bit>
#include <cmath>
#include <cstdint>

namespace UE3::Core::Scalar
{
constexpr std::uint32_t Bits(std::int32_t Value) { return std::bit_cast<std::uint32_t>(Value); }
constexpr std::int32_t Signed(std::uint32_t Value) { return std::bit_cast<std::int32_t>(Value); }
constexpr std::uint32_t ShiftCount(std::int32_t Right) { return Bits(Right) & 31u; }

constexpr bool NotBool(bool A) { return !A; }
constexpr bool EqualBool(bool A, bool B) { return A == B; }
constexpr bool NotEqualBool(bool A, bool B) { return A != B; }

constexpr std::int32_t MultiplyInt(std::int32_t A, std::int32_t B) { return Signed(Bits(A) * Bits(B)); }
constexpr std::int32_t AddInt(std::int32_t A, std::int32_t B) { return Signed(Bits(A) + Bits(B)); }
constexpr std::int32_t SubtractInt(std::int32_t A, std::int32_t B) { return Signed(Bits(A) - Bits(B)); }
constexpr std::int32_t LeftShiftInt(std::int32_t A, std::int32_t B) { return Signed(Bits(A) << ShiftCount(B)); }
constexpr std::int32_t RightShiftInt(std::int32_t A, std::int32_t B) { return A >> ShiftCount(B); }
constexpr std::int32_t UnsignedRightShiftInt(std::int32_t A, std::int32_t B) { return Signed(Bits(A) >> ShiftCount(B)); }
constexpr bool LessInt(std::int32_t A, std::int32_t B) { return A < B; }
constexpr bool GreaterInt(std::int32_t A, std::int32_t B) { return A > B; }
constexpr bool LessEqualInt(std::int32_t A, std::int32_t B) { return A <= B; }
constexpr bool GreaterEqualInt(std::int32_t A, std::int32_t B) { return A >= B; }
constexpr bool EqualInt(std::int32_t A, std::int32_t B) { return A == B; }
constexpr bool NotEqualInt(std::int32_t A, std::int32_t B) { return A != B; }
constexpr std::int32_t AndInt(std::int32_t A, std::int32_t B) { return A & B; }
constexpr std::int32_t XorInt(std::int32_t A, std::int32_t B) { return A ^ B; }
constexpr std::int32_t OrInt(std::int32_t A, std::int32_t B) { return A | B; }

inline float NegateFloat(float A) { return -0.0f - A; }
inline float AbsoluteFloat(float A) { return std::fabs(A); }
inline float MultiplyFloat(float A, float B) { return B * A; }
inline float AddFloat(float A, float B) { return B + A; }
inline float SubtractFloat(float A, float B) { return A - B; }
inline bool LessFloat(float A, float B) { return A < B; }
inline bool GreaterFloat(float A, float B) { return A > B; }
inline bool LessEqualFloat(float A, float B) { return A <= B; }
inline bool GreaterEqualFloat(float A, float B) { return A >= B; }
inline bool EqualFloat(float A, float B) { return A == B; }
inline bool NotEqualFloat(float A, float B) { return A != B; }
}
