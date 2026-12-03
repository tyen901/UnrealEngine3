#pragma once

namespace UE3::Core
{
struct Vector
{
    float X;
    float Y;
    float Z;

    bool operator==(const Vector&) const = default;

    friend Vector operator+(Vector A, Vector B) noexcept
    {
        return {A.X + B.X, A.Y + B.Y, A.Z + B.Z};
    }

    friend Vector operator-(Vector A, Vector B) noexcept
    {
        return {A.X - B.X, A.Y - B.Y, A.Z - B.Z};
    }
};
}
