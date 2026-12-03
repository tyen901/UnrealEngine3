#include "WorldActorMovement.h"

#include "ActorMovement.h"
#include "PrimitiveCollision.h"

namespace UE3::Engine
{
namespace
{
constexpr std::uint32_t TraceOtherActors = 0x10;
constexpr std::uint32_t TraceOnlyProjectileActors = 0x20;
constexpr std::uint32_t TraceBlocking = 0x40;
constexpr std::uint32_t TraceLevelGeometry = 0x80;
constexpr std::uint32_t TraceSkipFlaggedObjects = 0x80000;
}

void WorldPlacement::AttachCollisionPrimitive(UPrimitiveComponent& Primitive)
{
    Primitive.Attached = true;
    if (Primitive.ShouldCollide())
        CollisionHash.AddPrimitive(Primitive, HasBegunPlayAndNotAssociatingLevel());
}

void WorldPlacement::DetachCollisionPrimitive(UPrimitiveComponent& Primitive)
{
    CollisionHash.RemovePrimitive(Primitive);
    Primitive.Attached = false;
}

void WorldPlacement::UpdateCollisionPrimitive(UPrimitiveComponent& Primitive)
{
    if (Primitive.Attached && Primitive.ShouldCollide())
        CollisionHash.AddPrimitive(Primitive, HasBegunPlayAndNotAssociatingLevel());
}

bool WorldPlacement::ComponentPointCheck(UPrimitiveComponent& Primitive, CollisionHit& Hit,
    Core::Vector Location, Core::Vector Extent, std::uint32_t TraceFlags)
{
    if (auto* Cylinder = dynamic_cast<UCylinderComponent*>(&Primitive))
        return Cylinder->PointCheck(Hit, Location, Extent);
    return PrimitivePointCheck(Primitive, Hit, Location, Extent, TraceFlags);
}

bool WorldPlacement::ComponentLineCheck(UPrimitiveComponent& Primitive, CollisionHit& Hit, Core::Vector Start,
    Core::Vector End, Core::Vector Extent, std::uint32_t TraceFlags)
{
    if (auto* Cylinder = dynamic_cast<UCylinderComponent*>(&Primitive))
        return Cylinder->LineCheck(Hit, Start, End, Extent);
    return PrimitiveLineCheck(Primitive, Hit, Start, End, Extent, TraceFlags);
}

bool WorldPlacement::ShouldTrace(ActorMovement& Candidate, UPrimitiveComponent& Primitive,
    ActorMovement* Source, std::uint32_t TraceFlags)
{
    if ((TraceFlags & TraceSkipFlaggedObjects) &&
        (Candidate.ExcludedFromFlaggedTraces || Primitive.ExcludedFromFlaggedTraces))
        return false;
    if (Candidate.WorldGeometry)
        return (TraceFlags & TraceLevelGeometry) != 0;
    if (!(TraceFlags & TraceOtherActors))
        return false;
    if (TraceFlags & TraceOnlyProjectileActors)
        return Candidate.ProjectileTarget || (Candidate.BlockActors && Primitive.BlockActors);
    return !(TraceFlags & TraceBlocking) || (Source && IsBlockedBy(*Source, Candidate, &Primitive));
}

std::vector<CollisionHit> WorldActorMovement::ActorEncroachmentCheck(ActorMovement& Actor,
    Core::Vector Location, Core::Rotator Rotation, std::uint32_t TraceFlags)
{
    auto* Collision = Actor.CollisionComponent;
    if (!Collision || !Collision->IsValidComponent() || !Collision->Attached)
        return {};

    const auto OldLocation = Actor.Location();
    const auto OldRotation = Actor.Rotation();
    WriteLocation(Actor, Location);
    WriteRotation(Actor, Rotation);
    const auto Restore = [&]
    {
        WriteLocation(Actor, OldLocation);
        WriteRotation(Actor, OldRotation);
    };
    try
    {
        auto Hits = CollisionHash.ActorEncroachmentCheck(*this, Actor, Location - OldLocation, TraceFlags);
        Restore();
        return Hits;
    }
    catch (...)
    {
        Restore();
        throw;
    }
}
}
