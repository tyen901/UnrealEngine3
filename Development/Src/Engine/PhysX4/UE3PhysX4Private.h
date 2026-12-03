#pragma once

#include "UE3PhysX4Constraints.h"
#include <PxConfig.h>
#include <PxPhysicsAPI.h>
#include <deque>
#include <set>
#include <functional>
#include <vector>

using namespace physx;

inline PxVec3 ToPxVector(UE3PhysicsPoint Point)
{
    return PxVec3(Point.X, Point.Y, Point.Z);
}

inline PxTransform ToPxTransform(const UE3RigidPose& Pose)
{
    return PxTransform(ToPxVector(Pose.Position), PxQuat(Pose.QX, Pose.QY, Pose.QZ, Pose.QW));
}

struct UE3Physics : PxErrorCallback
{
    explicit UE3Physics(UE3PhysicsReport InReport) : Report(InReport) {}

    void reportError(PxErrorCode::Enum Code, const char* Message, const char* File, int Line) override
    {
        Report(static_cast<int>(Code), Message, File, Line);
    }

    UE3PhysicsReport Report;
    PxDefaultAllocator Allocator;
    PxFoundation* Foundation = nullptr;
    PxPhysics* SDK = nullptr;
    PxCooking* Cooking = nullptr;
    PxDefaultCpuDispatcher* Dispatcher = nullptr;
    bool Extensions = false;
    UE3CollisionGeometry* RetiredGeometry = nullptr;
    unsigned int LiveGeometry = 0;
};

struct UE3ActorPair
{
    const PxActor* First;
    const PxActor* Second;

    UE3ActorPair(const PxActor* A, const PxActor* B) : First(A), Second(B)
    {
        if (std::less<const PxActor*>()(B, A))
        {
            First = B;
            Second = A;
        }
    }

    bool operator<(const UE3ActorPair& Other) const
    {
        const std::less<const PxActor*> Less;
        return First != Other.First ? Less(First, Other.First) : Less(Second, Other.Second);
    }
};

struct UE3PhysicsScene : PxSimulationEventCallback, PxSimulationFilterCallback, PxContactModifyCallback
{
    void onContact(const PxContactPairHeader& Header, const PxContactPair* Pairs, PxU32 Count) override;
    void onContactModify(PxContactModifyPair* Pairs, PxU32 Count) override;
    void onConstraintBreak(PxConstraintInfo*, PxU32) override;
    void onWake(PxActor**, PxU32) override {}
    void onSleep(PxActor**, PxU32) override {}
    void onTrigger(PxTriggerPair*, PxU32) override {}
    void onAdvance(const PxRigidBody* const*, const PxTransform*, PxU32) override {}

    PxFilterFlags pairFound(PxU32, PxFilterObjectAttributes, PxFilterData, const PxActor*, const PxShape*,
        PxFilterObjectAttributes, PxFilterData, const PxActor*, const PxShape*, PxPairFlags&) override;
    void pairLost(PxU32, PxFilterObjectAttributes, PxFilterData, PxFilterObjectAttributes, PxFilterData, bool) override {}
    bool statusChange(PxU32&, PxPairFlags&, PxFilterFlags&) override { return false; }

    std::set<UE3ActorPair> IgnoredPairs;
    std::vector<UE3Joint*> Joints;
    std::deque<UE3Joint*> BrokenJoints;
    UE3ContactSink ContactSink;
    void* ContactUser;
    float LastStep;
    UE3Physics* Owner;
    PxScene* Scene;
    UE3RigidBody* RetiredActors;
    unsigned int ActiveBodies;
    unsigned int DebugFlags;
    bool Pending;
    bool HasDebugFrame;
};

struct UE3CollisionGeometry
{
    explicit UE3CollisionGeometry(UE3Physics* InOwner) : Owner(InOwner) { ++Owner->LiveGeometry; }
    ~UE3CollisionGeometry() { --Owner->LiveGeometry; }

    UE3Physics* Owner;
    PxTriangleMesh* TriangleMesh = nullptr;
    PxHeightField* HeightField = nullptr;
    std::vector<PxMaterial*> HeightFieldMaterials;
    UE3TerrainScales TerrainScales = {};
    PxVec3 TerrainOffset = PxVec3(PxZero);
    std::vector<PxConvexMesh*> Hulls;
    UE3CollisionGeometry* Next = nullptr;
    std::vector<UE3RigidBody*> AttachedBodies;
};

struct UE3RigidBody
{
    UE3PhysicsScene* Owner;
    PxRigidActor* Actor;
    void* User = nullptr;
    unsigned int Flags = UE3_BODY_STATIC | UE3_BODY_COLLISION | UE3_BODY_RESPONSE;
    UE3RigidBody* Next = nullptr;
    std::vector<UE3Joint*> AttachedJoints;
    UE3CollisionGeometry* Geometry = nullptr;
};

bool DifferentPose(const PxTransform& A, const PxTransform& B, float MatrixTolerance);
void UpdateKinematicPose(PxRigidDynamic& Body, const PxTransform& Pose, bool Teleport, float MatrixTolerance);
void RefreshJointDominance(const UE3RigidBody& Body);
void RetireJointEndpoints(UE3RigidBody& Body);
