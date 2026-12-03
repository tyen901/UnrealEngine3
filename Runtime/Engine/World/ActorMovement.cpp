#include "ActorMovement.h"

#include "WorldActorMovement.h"
#include "Transform.h"

namespace UE3::Engine
{
ActorMovement::ActorMovement(ActorMoveRequests& World, Core::Vector Location, Core::Rotator Rotation) noexcept
    : World(World), Position(Location), Facing(Rotation)
{
}

PawnMovement::PawnMovement(ActorMoveRequests& World, Core::Vector Location, Core::Rotator Rotation) noexcept
    : ActorMovement(World, Location, Rotation)
{
    BlockActors = true;
    CollideActors = true;
    CollideWorld = true;
}

void ActorMovement::UpdateRelativeRotation()
{
    if (Base && !Base->WorldGeometry && BaseBoneName == Core::FName{})
        RelativeRotation = Core::FindRelativeRotation(Rotation(), Base->Rotation());
}

bool ActorMovement::IsEncroacher() const noexcept
{
    return CollideActors && (Physics == ActorPhysics::RigidBody || Physics == ActorPhysics::Interpolating);
}

bool ActorMovement::IsBasedOn(const ActorMovement* Other) const noexcept
{
    for (auto* Current = this; Current; Current = Current->Base)
        if (Current == Other)
            return true;
    return false;
}

bool ActorMovement::SetLocation(Core::Vector Location)
{
    return World.FarMoveActor(*this, Location, {});
}

bool ActorMovement::SetRotation(Core::Rotator Rotation)
{
    return World.MoveActor(*this, {}, Rotation, MoveActorFlags::None);
}

void ActorMoveRequests::WriteLocation(ActorMovement& Actor, Core::Vector Location) noexcept
{
    Actor.Position = Location;
}

void ActorMoveRequests::WriteRotation(ActorMovement& Actor, Core::Rotator Rotation) noexcept
{
    Actor.Facing = Rotation;
}
}
