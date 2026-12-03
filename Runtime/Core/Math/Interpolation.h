#pragma once

#include "Rotator.h"
#include "Vector.h"

namespace UE3::Core
{
Vector VInterpTo(Vector Current, Vector Target, float DeltaTime, float Speed) noexcept;
Rotator RInterpTo(Rotator Current, Rotator Target, float DeltaTime, float Speed) noexcept;
float VSize2D(Vector Value) noexcept;
}
