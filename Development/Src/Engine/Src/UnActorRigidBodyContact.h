#pragma once

struct FRetailRigidBodyContactMotion
{
	URB_BodyInstance* Body;
	FVector Velocity;
};

FRetailRigidBodyContactMotion ReadRetailRigidBodyContactMotion(const FRigidBodyCollisionInfo& Side, const FVector& ContactVelocity);
