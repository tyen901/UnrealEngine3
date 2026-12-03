#pragma once

#include "UE3PhysX4.h"

struct UE3Joint;
enum UE3D6Motion { UE3_D6_FREE, UE3_D6_LIMITED, UE3_D6_LOCKED };

struct UE3D6Limit
{
    float Extent, Stiffness, Damping;
    bool Soft;
};
struct UE3D6AngularLimits
{
    UE3D6Motion Twist, SwingY, SwingZ;
    UE3D6Limit TwistLimit, SwingYLimit, SwingZLimit;
};

struct UE3D6Desc
{
    UE3RigidPose Frame[2];
    UE3D6Motion Translation[3];
    UE3D6Limit LinearLimit;
    UE3D6AngularLimits Angular;
    float BreakForce, BreakTorque;
    float ProjectionDistance, ProjectionAngle;
    bool Project, MakeKinematicFirst, Visualize;
    void* User;
};

struct UE3PulleyDesc
{
    UE3RigidPose Frame[2];
    UE3PhysicsPoint Pivot[2];
    float Ratio;
    float BreakForce, BreakTorque;
    bool MaintainMinDistance, MakeKinematicFirst, Visualize;
    void* User;
};

struct UE3D6Drive
{
    float Spring, Damping, Limit;
    bool Position, Velocity;
};
struct UE3D6Drives
{
    UE3D6Drive Linear[3], Swing, Twist, Slerp;
    UE3RigidPose Target;
    UE3PhysicsPoint LinearVelocity, AngularVelocity;
    bool UseSlerp;
};

typedef void (__cdecl *UE3JointBreakSink)(void* User);

struct UE3GrabDesc
{
    UE3PhysicsPoint LinearStiffness, LinearDamping;
    float AngularStiffness, AngularDamping;
    bool ConstrainRotation;
    void* User;
    UE3JointBreakSink OnInvalidated;
};

struct UE3BoneSpringDriveParams
{
    float LinearSpring, LinearDamping, AngularSpring, AngularDamping;
};

extern "C"
{
    UE3_PHYSX4_API UE3Joint* UE3D6Create(UE3RigidBody* First, UE3RigidBody* Second, const UE3D6Desc& Desc);
    UE3_PHYSX4_API UE3Joint* UE3PulleyCreate(UE3RigidBody* First, UE3RigidBody* Second, const UE3PulleyDesc& Desc);
    UE3_PHYSX4_API UE3Joint* UE3GrabCreate(UE3RigidBody* Body, UE3PhysicsPoint Anchor,
        const UE3GrabDesc& Desc, UE3PhysicsPoint& BodyOrigin);
    UE3_PHYSX4_API bool UE3GrabSetPosition(UE3Joint* Joint, UE3PhysicsPoint Position, float MoveTolerance);
    UE3_PHYSX4_API bool UE3GrabSetRotation(UE3Joint* Joint, UE3PhysicsRotation Rotation, float DotTolerance);
    UE3_PHYSX4_API bool UE3GrabGetRotation(UE3Joint* Joint, UE3PhysicsRotation& Rotation);
    UE3_PHYSX4_API UE3Joint* UE3BoneSpringCreate(UE3RigidBody* Body, UE3RigidBody* Base,
        const UE3RigidPose* ProxyStart, void* User, UE3JointBreakSink OnInvalidated);
    UE3_PHYSX4_API bool UE3BoneSpringEnableDrives(UE3Joint* Joint, bool Linear, bool Angular);
    UE3_PHYSX4_API bool UE3BoneSpringSetParams(UE3Joint* Joint, const UE3BoneSpringDriveParams& Params);
    UE3_PHYSX4_API bool UE3BoneSpringSetTarget(UE3Joint* Joint, const UE3RigidPose& Target,
        bool Teleport, float MatrixTolerance);
    UE3_PHYSX4_API bool UE3JointHasProxy(const UE3Joint* Joint);
    UE3_PHYSX4_API bool UE3JointIsD6(const UE3Joint* Joint);
    UE3_PHYSX4_API bool UE3JointBelongsToScene(const UE3Joint* Joint, const UE3PhysicsScene* Scene);
    UE3_PHYSX4_API bool UE3JointDestroy(UE3Joint* Joint);
    UE3_PHYSX4_API bool UE3JointSetCollision(UE3Joint* Joint, bool Enabled);
    UE3_PHYSX4_API bool UE3D6SetDrives(UE3Joint* Joint, const UE3D6Drives& Drives);
    UE3_PHYSX4_API bool UE3D6SetAngularLimits(UE3Joint* Joint, const UE3D6AngularLimits& Limits);
    UE3_PHYSX4_API bool UE3D6SetDistanceLimit(UE3Joint* Joint, float Limit);
    UE3_PHYSX4_API bool UE3JointMoveProxy(UE3Joint* Joint, const UE3RigidPose& Pose);
    UE3_PHYSX4_API bool UE3JointGetAnchor(UE3Joint* Joint, UE3PhysicsPoint& Anchor);
    UE3_PHYSX4_API void UE3SceneDispatchJointBreaks(UE3PhysicsScene* Scene, UE3JointBreakSink Sink);
}
