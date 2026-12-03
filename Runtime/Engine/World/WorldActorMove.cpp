#include "WorldActorMovement.h"

#include "ActorMovement.h"
#include "Transform.h"
#include "VectorMath.h"

#include <cmath>

namespace UE3::Engine
{
namespace
{
using Core::Rotator;
using Core::Vector;

constexpr std::uint32_t TraceActorMovement = 0x0019;
constexpr std::uint32_t TraceWorldMovement = 0x2086;
constexpr std::uint32_t TraceHitMaterial = 0x0800;
constexpr std::uint32_t TraceComplex = 0x20000;
constexpr float PenetrationLift = 2.0f;
constexpr float NormalToleranceSquared = 1e-8f;
constexpr std::int32_t ReducedAngleMask = 0xfffc;

bool HasFlag(MoveActorFlags Flags, MoveActorFlags Flag)
{
    return (static_cast<std::uint32_t>(Flags) & static_cast<std::uint32_t>(Flag)) != 0;
}

Vector Scale(Vector V, float S)
{
    return {V.X * S, V.Y * S, V.Z * S};
}

float MoveLength(Vector Delta)
{
    const long double X = Delta.X, Y = Delta.Y, Z = Delta.Z;
    return static_cast<float>(std::sqrt(X * X + (Y * Y + Z * Z)));
}

}

Vector WorldActorMovement::NormalizeContactNormal(Vector V)
{
    const float LengthSquared = (V.X * V.X + V.Y * V.Y) + V.Z * V.Z;
    if (!(LengthSquared > NormalToleranceSquared))
        return V;
    return Scale(V, Core::ReciprocalSquareRoot(LengthSquared));
}

namespace
{
Rotator ReducedDelta(Rotator Before, Rotator After)
{
    return {(After.Pitch & ReducedAngleMask) - (Before.Pitch & ReducedAngleMask),
        (After.Yaw & ReducedAngleMask) - (Before.Yaw & ReducedAngleMask),
        (After.Roll & ReducedAngleMask) - (Before.Roll & ReducedAngleMask)};
}
}

bool WorldActorMovement::MoveActor(ActorMovement& Actor, Vector Delta, Rotator Rotation, MoveActorFlags Flags)
{
    CollisionHit Hit;
    return MoveActor(Actor, Delta, Rotation, Flags, Hit);
}

bool WorldActorMovement::MoveActor(ActorMovement& Actor, Vector Delta, Rotator Rotation,
    MoveActorFlags Flags, CollisionHit& Hit)
{
    if (Actor.DeleteMe || ((Actor.Static || !Actor.Movable) && HasBegunPlay()))
        return false;

    Hit.Actor = nullptr;
    Hit.Time = 1.0f;
    const bool NoTranslation = Delta == Vector{};
    const Rotator OldRotation = Actor.Rotation();
    if (NoTranslation && Rotation == OldRotation && !Actor.AlwaysEncroachCheck)
        return true;

    const bool NoFail = HasFlag(Flags, MoveActorFlags::NoFail);
    const bool IgnoreBases = HasFlag(Flags, MoveActorFlags::IgnoreBases);
    bool MaybeTouched = false;
    Vector FinalDelta = Delta;
    std::vector<CollisionHit> Contacts;
    const auto ApplyTransform = [&](bool SkipCollisionInAsyncWork)
    {
        WriteLocation(Actor, FinalDelta + Actor.Location());
        WriteRotation(Actor, Rotation);
        UpdateComponentsForMove(Actor, ActiveWorldInTick() &&
            (!SkipCollisionInAsyncWork || !ActiveWorldInAsyncWork()), true);
    };

    if (Actor.IsEncroacher())
    {
        if (!Actor.NoEncroachCheck && !NoFail)
        {
            if (CheckEncroachment(Actor, Actor.Location() + FinalDelta, Rotation, true))
                return false;
        }
        else
            ApplyTransform(false);
    }
    else
    {
        if ((Actor.CollideActors || Actor.CollideWorld) && Actor.CollisionComponent &&
            !NoTranslation && MoveLength(Delta) != 0.0f)
        {
            std::uint32_t TraceFlags = HasFlag(Flags, MoveActorFlags::TraceHitMaterial) ? TraceHitMaterial : 0;
            if (Actor.CollideActors)
                TraceFlags |= TraceActorMovement;
            if (Actor.CollideWorld)
                TraceFlags |= TraceWorldMovement;
            if (Actor.CollideComplex)
                TraceFlags |= TraceComplex;

            const Vector Start = CollisionSweepOrigin(Actor, *Actor.CollisionComponent);
            Contacts = MultiLineCheck(&Actor, Start, Start + Delta, GetCylinderExtent(Actor), TraceFlags);
            if (Actor.CollideWorld || Actor.BlockActors)
            {
                Hit = CollisionHit{};
                for (const auto& Contact : Contacts)
                {
                    if ((IgnoreBases && Actor.IsBasedOn(Contact.Actor)) || Contact.Actor->IsBasedOn(&Actor))
                        continue;
                    MaybeTouched = true;
                    if (IsBlockedBy(Actor, *Contact.Actor, Contact.Component))
                    {
                        Hit = Contact;
                        break;
                    }
                }
                if (Hit.StartPenetrating && IsPawnForPenetrationRecovery(Actor))
                {
                    Vector Normal = Hit.Normal;
                    Normal.Z += PenetrationLift;
                    Actor.SetLocation(NormalizeContactNormal(Normal) + Actor.Location());
                }
                FinalDelta = Scale(Delta, Hit.Time);
            }
        }
        ApplyTransform(true);
    }

    if (!MoveAttachedActors(Actor, FinalDelta, OldRotation, Rotation, NoFail))
        return false;

    if (Actor.Base && !Actor.HardAttach && Actor.Physics != ActorPhysics::Interpolating && !Actor.BaseSkelComponent)
    {
        Actor.RelativeLocation = Actor.Location() - Actor.Base->Location();
        if (!Actor.Base->WorldGeometry && OldRotation != Actor.Rotation())
            Actor.UpdateRelativeRotation();
    }

    if (Hit.Actor)
    {
        if (Hit.Actor->WorldGeometry)
            NotifyBumpLevel(Actor, Hit.Location, Hit.Normal);
        else if (!Actor.IsBasedOn(Hit.Actor))
        {
            NotifyBump(*Hit.Actor, Actor, Actor.CollisionComponent, Hit.Normal);
            NotifyBump(Actor, *Hit.Actor, Hit.Component, Hit.Normal);
        }
    }
    if (MaybeTouched || (!Actor.BlockActors && !Actor.CollideWorld && Actor.CollideActors))
    {
        for (const auto& Contact : Contacts)
        {
            if (!(Contact.Time < Hit.Time))
                break;
            if ((IgnoreBases && Actor.IsBasedOn(Contact.Actor)) ||
                IsBlockedBy(Actor, *Contact.Actor, Contact.Component) || Contact.Actor == &Actor)
                continue;
            BeginTouch(Actor, *Contact.Actor, Contact.Component, Contact.Location, Contact.Normal);
        }
    }
    UntouchNonOverlappingActors(Actor);
    SetZone(Actor, false, false);
    UpdatePushBody(Actor);
    return Hit.Time > 0.0f;
}

bool WorldActorMovement::MoveAttachedActors(ActorMovement& Actor, Vector FinalDelta, Rotator OldRotation,
    Rotator RequestedRotation, bool NoFail)
{
    if (Actor.Attached.empty())
        return true;

    struct SavedPosition
    {
        ActorMovement* Actor;
        Core::Vector Location;
        Core::Rotator Rotation;
    };
    std::vector<SavedPosition> Saved;
    const Rotator AppliedRotation = Actor.Rotation();
    const bool Rotated = OldRotation != AppliedRotation;
    const Rotator Reduced = Rotated ? ReducedDelta(OldRotation, AppliedRotation) : Rotator{};
    const Core::RigidTransform Parent{Actor.Location(), AppliedRotation};

    for (std::size_t Index = 0; Index < Actor.Attached.size(); ++Index)
    {
        auto* Child = Actor.Attached[Index];
        if (!Child || Child->BaseSkelComponent)
            continue;

        Saved.push_back({Child, Child->Location(), Child->Rotation()});
        CollisionHit ChildHit;
        bool MoveFailed = false;
        if (Child->Physics == ActorPhysics::Interpolating || (Child->HardAttach && !Child->BlockActors))
        {
            const auto Target = Core::ComposeRigidTransform({Child->RelativeLocation, Child->RelativeRotation}, Parent);
            MoveActor(*Child, Target.Location - Child->Location(), Target.Rotation, MoveActorFlags::IgnoreBases, ChildHit);
            MoveFailed = ChildHit.Time < 1.0f || Target.Rotation != Child->Rotation();
        }
        else if (Child->IgnoreBaseRotation)
            MoveActor(*Child, {}, Child->Rotation(), MoveActorFlags::IgnoreBases, ChildHit);
        else
        {
            Rotator Target = Child->Rotation() + Reduced;
            Vector RotationDelta{};
            if (Rotated)
            {
                UpdateBasedRotation(*Child, Target, Reduced);
                const Vector Offset = Child->RelativeLocation;
                RotationDelta = Core::RotateOffsetBetweenFrames(Offset, OldRotation, RequestedRotation) - Offset;
            }
            MoveActor(*Child, RotationDelta + FinalDelta, Target, MoveActorFlags::IgnoreBases, ChildHit);
        }

        if (!NoFail && !MoveFailed && (!Actor.NoEncroachCheck || !Child->NoEncroachCheck) &&
            IsBlockedBy(*Child, Actor, Actor.CollisionComponent))
        {
            const bool BasedHere = Child->Base == &Actor;
            if (BasedHere)
                Child->Base = nullptr;
            const bool Overlaps = IsOverlapping(*Child, Actor, nullptr);
            if (BasedHere)
                Child->Base = &Actor;
            MoveFailed = Overlaps && EncroachingOn(Actor, *Child);
        }
        if (!MoveFailed)
            continue;

        WriteLocation(Actor, Actor.Location() - FinalDelta);
        WriteRotation(Actor, OldRotation);
        UpdateComponentsForMove(Actor, ActiveWorldInTick(), true);
        for (auto It = Saved.rbegin(); It != Saved.rend(); ++It)
        {
            if (It->Actor->DeleteMe)
                continue;
            MoveActor(*It->Actor, It->Location - It->Actor->Location(), It->Rotation, MoveActorFlags::IgnoreBases, ChildHit);
            if (Rotated)
                ReverseBasedRotation(*It->Actor);
        }
        return false;
    }
    return true;
}
}
