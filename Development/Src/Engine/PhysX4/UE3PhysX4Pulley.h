#pragma once

#include "UE3PhysX4Private.h"

PxConstraint* CreateNativePulley(PxPhysics& SDK, PxRigidActor* First, PxRigidActor* Second, const UE3PulleyDesc& Desc);
PxVec3 GetNativePulleyAnchor(PxConstraint& Constraint);
void SetNativePulleyDominance(PxConstraint& Constraint, const PxDominanceGroupPair& Scale);
