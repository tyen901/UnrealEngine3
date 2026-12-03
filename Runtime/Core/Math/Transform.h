#pragma once

#include "Rotator.h"
#include "Vector.h"

namespace UE3::Core
{
struct RigidTransform
{
    Vector Location;
    Rotator Rotation;
};

RigidTransform ComposeRigidTransform(RigidTransform Local, RigidTransform Parent);
Rotator FindRelativeRotation(Rotator Rotation, Rotator BaseRotation);
Vector RotateOffsetBetweenFrames(Vector Offset, Rotator OldRotation, Rotator NewRotation);
}
