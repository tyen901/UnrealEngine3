#include "WorldActorMovement.h"

#include "ActorMovement.h"
#include "PrimitiveCollision.h"

namespace UE3::Engine
{
namespace
{
using Core::Vector;
using Core::Rotator;

constexpr std::uint32_t TraceActorEncroachment = 0x201f;
constexpr std::uint32_t TraceAllColliding = 0x209f;
constexpr float RotationPushScale = 1.5f;
constexpr float PawnPushOutLift = 0.1f;

Vector Scale(Vector V, float S)
{
    return {V.X * S, V.Y * S, V.Z * S};
}

bool BlocksExtent(const UPrimitiveComponent* Component, bool ZeroExtent)
{
    return !Component || (ZeroExtent ? Component->BlockZeroExtent : Component->BlockNonZeroExtent);
}
}

bool WorldActorMovement::CheckEncroachment(ActorMovement& Actor, Vector Location, Rotator Rotation,
    bool TouchNotify)
{
    if (!Actor.CollideActors)
        return false;

    const Vector OldLocation = Actor.Location();
    const Rotator OldRotation = Actor.Rotation();
    EncroachmentMatrix WorldToOld{}, NewToWorld{};
    if (Actor.IsEncroacher())
    {
        WorldToOld = EncroachmentWorldToLocal(Actor);
        if (Actor.Location() != Location || Actor.Rotation() != Rotation)
        {
            WriteLocation(Actor, Location);
            WriteRotation(Actor, Rotation);
            UpdateComponentsForMove(Actor, ActiveWorldInTick(), true);
        }
        NewToWorld = EncroachmentLocalToWorld(Actor);
    }

    const auto [Radius, Height] = GetBoundingCylinder(Actor);
    const bool ZeroExtent = Radius == 0.0f && Height == 0.0f;
    const auto Contacts = ActorEncroachmentCheck(Actor, Location, Rotation, TraceActorEncroachment);
    const auto PassesExtentFilter = [&](const CollisionHit& Contact)
    {
        return !Contact.Actor->WorldGeometry && !Contact.Actor->IsBasedOn(&Actor) &&
            BlocksExtent(Contact.Component, ZeroExtent);
    };

    for (const auto& Contact : Contacts)
    {
        if (!PassesExtentFilter(Contact) || !IsBlockedBy(Actor, *Contact.Actor, Contact.Component))
            continue;

        auto& Other = *Contact.Actor;
        bool StillEncroaching = true;
        if (Actor.IsEncroacher() && !Other.IsEncroacher() && Other.PushedByEncroachers)
        {
            Vector Delta = Location - OldLocation;
            if (Rotation != OldRotation)
            {
                // The two native matrix applications use different accumulation orders per axis.
                const auto Apply = [](const EncroachmentMatrix& M, Vector P) -> Vector
                {
                    return {
                        ((M.X.X * P.X + M.Z.X * P.Z) + M.Y.X * P.Y) + M.Origin.X,
                        ((M.Z.Y * P.Z + M.Y.Y * P.Y) + M.X.Y * P.X) + M.Origin.Y,
                        ((M.Z.Z * P.Z + M.Y.Z * P.Y) + M.X.Z * P.X) + M.Origin.Z};
                };
                const Vector P = Other.Location();
                const Vector R = Apply(NewToWorld, Apply(WorldToOld, P));
                Delta = Scale(R - P, RotationPushScale) + Delta;
            }
            StillEncroaching = TryPushEncroachedActor(Actor, Other, Delta);
        }
        if (StillEncroaching && EncroachingOn(Actor, Other))
        {
            WriteLocation(Actor, OldLocation);
            WriteRotation(Actor, OldRotation);
            UpdateComponentsForMove(Actor, ActiveWorldInTick(), true);
            return true;
        }
        RanInto(Actor, Other);
    }

    if (TouchNotify)
        UntouchNonOverlappingActors(Actor);

    for (const auto& Contact : Contacts)
    {
        if (Contact.Actor->WorldGeometry || Contact.Actor->IsBasedOn(&Actor) || Contact.Actor == &WorldInfo() ||
            !BlocksExtent(Contact.Component, ZeroExtent))
            continue;

        auto& Other = *Contact.Actor;
        if (IsBlockedBy(Actor, Other, Contact.Component))
            EncroachedBy(Other, Actor);
        else if (TouchNotify)
        {
            const Vector HitLocation = Contact.Location == Vector{} ? Location : Contact.Location;
            Vector Normal = Contact.Normal == Vector{} ? Location - Actor.Location() : Contact.Normal;
            if (Normal == Vector{})
                Normal = Location - Other.Location();
            BeginTouch(Actor, Other, Contact.Component, HitLocation, NormalizeContactNormal(Normal));
        }
    }
    return false;
}

bool WorldActorMovement::TryPushEncroachedActor(ActorMovement& Actor, ActorMovement& Other, Vector Delta)
{
    const bool WasBlocking = Actor.BlockActors;
    Actor.BlockActors = false;
    MoveSmooth(Other, Delta);
    CollisionHit Overlap;
    bool StillEncroaching = IsOverlapping(Other, Actor, &Overlap);
    if (StillEncroaching)
    {
        if (const auto Radius = PawnCylinderRadius(Other))
        {
            CollisionHit RayHit;
            ActorLineCheck(RayHit, Actor, Other.Location(), Actor.Location(), {}, TraceAllColliding);
            if (RayHit.Time < 1.0f)
            {
                RayHit.Normal.Z += PawnPushOutLift;
                const Vector PushOut = Scale(RayHit.Normal, *Radius);
                MoveSmooth(Other, PushOut);
                Delta = Delta + PushOut;
                StillEncroaching = IsOverlapping(Other, Actor, &Overlap);
            }
        }
    }
    Actor.BlockActors = WasBlocking;

    if (!StillEncroaching)
    {
        CollisionHit Hit;
        MoveActor(Other, Scale(Delta, -1.0f), Other.Rotation(), MoveActorFlags::None, Hit);
    }
    PushedBy(Other, Actor);
    return StillEncroaching;
}
}
