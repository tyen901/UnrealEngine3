#include "Transform.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <xmmintrin.h>

#if !((defined(__GNUC__) || defined(__clang__)) && (defined(__i386__) || defined(__x86_64__)))
#error The retail transform implementation requires x86 GNU-style x87 support.
#endif

namespace UE3::Core
{
namespace
{
constexpr std::uint32_t AngleBitsPerEntry = 2;
constexpr std::uint32_t SineTableSize = 1u << (16 - AngleBitsPerEntry);
constexpr std::uint32_t QuarterTurn = 1u << 14;
constexpr double HalfTableStep = 0x1.921fb54442d18p-13;
constexpr double InversePi = 0x1.45f306dc9c883p-2;

long double Sine(long double Angle)
{
    long double Result;
    asm("fsin" : "=t"(Result) : "0"(Angle));
    return Result;
}

long double ArcTangent(long double Y, long double X)
{
    long double Result;
    asm("fpatan" : "=t"(Result) : "0"(X), "u"(Y) : "st(1)");
    return Result;
}

float SinUnits(std::uint32_t Angle)
{
    static const auto Table = []
    {
        std::array<float, SineTableSize> Result{};
        for (std::uint32_t I = 0; I < SineTableSize; ++I)
            Result[I] = static_cast<float>(Sine((static_cast<long double>(I) * 2.0L) * HalfTableStep));
        return Result;
    }();

    return Table[(Angle >> AngleBitsPerEntry) & (SineTableSize - 1)];
}

struct Basis
{
    Vector X;
    Vector Y;
    Vector Z;
};

Basis MakeBasis(Rotator R)
{
    const auto P = static_cast<std::uint32_t>(R.Pitch);
    const auto Y = static_cast<std::uint32_t>(R.Yaw);
    const auto Rl = static_cast<std::uint32_t>(R.Roll);
    const float SP = SinUnits(P), CP = SinUnits(P + QuarterTurn);
    const float SY = SinUnits(Y), CY = SinUnits(Y + QuarterTurn);
    const float SR = SinUnits(Rl), CR = SinUnits(Rl + QuarterTurn);
    return {
        {CY * CP, CP * SY, SP},
        {(CY * SP) * SR - CR * SY, (SY * SP) * SR + CY * CR, 0.0f - CP * SR},
        {0.0f - (SY * SR + (CY * CR) * SP), CY * SR - (CR * SY) * SP, CP * CR}};
}

std::int32_t ArcUnits(long double Y, long double X)
{
    const float Units = static_cast<float>((ArcTangent(Y, X) * 32768.0L) * InversePi);
    return _mm_cvtss_si32(_mm_set_ss(Units));
}

long double RollDot(Vector A, Vector B)
{
    return (static_cast<long double>(A.Z) * B.Z + static_cast<long double>(A.Y) * B.Y) +
        static_cast<long double>(A.X) * B.X;
}

Rotator RotationOf(Basis M)
{
    const int Yaw = ArcUnits(M.X.Y, M.X.X);
    const long double ForwardX = M.X.X, ForwardY = M.X.Y;
    const int Pitch = ArcUnits(M.X.Z, std::sqrt(ForwardY * ForwardY + ForwardX * ForwardX));
    const Vector IdealY = MakeBasis({Pitch, Yaw, 0}).Y;
    return {Pitch, Yaw, ArcUnits(RollDot(IdealY, M.Z), RollDot(IdealY, M.Y))};
}

Basis Transpose(Basis M)
{
    return {{M.X.X, M.Y.X, M.Z.X}, {M.X.Y, M.Y.Y, M.Z.Y}, {M.X.Z, M.Y.Z, M.Z.Z}};
}

Vector TransformXYZ(Basis M, Vector V)
{
    return {
        (V.X * M.X.X + V.Y * M.Y.X) + V.Z * M.Z.X,
        (V.X * M.X.Y + V.Y * M.Y.Y) + V.Z * M.Z.Y,
        (V.X * M.X.Z + V.Y * M.Y.Z) + V.Z * M.Z.Z};
}

Vector TransformXZY(Basis M, Vector V)
{
    return {
        (V.X * M.X.X + V.Z * M.Z.X) + V.Y * M.Y.X,
        (V.X * M.X.Y + V.Z * M.Z.Y) + V.Y * M.Y.Y,
        (V.X * M.X.Z + V.Z * M.Z.Z) + V.Y * M.Y.Z};
}
}

RigidTransform ComposeRigidTransform(RigidTransform Local, RigidTransform Parent)
{
    const auto L = MakeBasis(Local.Rotation);
    const auto P = MakeBasis(Parent.Rotation);
    return {TransformXYZ(P, Local.Location) + Parent.Location,
        RotationOf({TransformXYZ(P, L.X), TransformXYZ(P, L.Y), TransformXYZ(P, L.Z)})};
}

Rotator FindRelativeRotation(Rotator Rotation, Rotator BaseRotation)
{
    const auto R = MakeBasis(Rotation);
    const auto InvBase = Transpose(MakeBasis(BaseRotation));
    return RotationOf({TransformXYZ(InvBase, R.X), TransformXYZ(InvBase, R.Y), TransformXYZ(InvBase, R.Z)});
}

Vector RotateOffsetBetweenFrames(Vector Offset, Rotator OldRotation, Rotator NewRotation)
{
    return TransformXZY(MakeBasis(NewRotation), TransformXZY(Transpose(MakeBasis(OldRotation)), Offset));
}
}
