#pragma once

#include "Rotator.h"
#include "Vector.h"
#include "WorldPlacement.h"

#include <cstdint>
#include <vector>

namespace UE3::Engine
{
class ActorMovement;

struct FarMoveOptions
{
    bool Test = false;
    bool NoCheck = false;
    bool AttachedMove = false;

    bool operator==(const FarMoveOptions&) const = default;
};

enum class MoveActorFlags : std::uint32_t
{
    None = 0,
    IgnoreBases = 1,
    NoFail = 2,
    TraceHitMaterial = 4
};

class ActorMoveRequests
{
public:
    virtual ~ActorMoveRequests() = default;

    virtual bool FarMoveActor(ActorMovement& Actor, Core::Vector Destination, FarMoveOptions Options) = 0;
    virtual bool MoveActor(ActorMovement& Actor, Core::Vector Delta, Core::Rotator Rotation,
        MoveActorFlags Flags) = 0;

protected:
    static void WriteLocation(ActorMovement& Actor, Core::Vector Location) noexcept;
    static void WriteRotation(ActorMovement& Actor, Core::Rotator Rotation) noexcept;
};

class WorldActorMovement : public ActorMoveRequests, public WorldPlacement
{
public:
    bool FarMoveActor(ActorMovement& Actor, Core::Vector Destination, FarMoveOptions Options) final;
    bool AssociatingLevel = false;
    bool MoveActor(ActorMovement& Actor, Core::Vector Delta, Core::Rotator Rotation,
        MoveActorFlags Flags) final;
    bool MoveActor(ActorMovement& Actor, Core::Vector Delta, Core::Rotator Rotation,
        MoveActorFlags Flags, CollisionHit& Hit);

protected:
    virtual bool HasBegunPlay() const = 0;
    bool HasBegunPlayAndNotAssociatingLevel() const override { return HasBegunPlay() && !AssociatingLevel; }
    virtual bool IsNetClient() const = 0;
    virtual bool ActiveWorldInTick() const = 0;
    virtual bool ActiveWorldInAsyncWork() const = 0;
    virtual Core::Vector GetCylinderExtent(ActorMovement& Actor) = 0;
    bool CheckEncroachment(ActorMovement& Actor, Core::Vector Location, Core::Rotator Rotation, bool TouchNotify);

    struct EncroachmentMatrix
    {
        Core::Vector X, Y, Z, Origin;
    };

    struct BoundingCylinder
    {
        float Radius;
        float Height;
    };
    virtual EncroachmentMatrix EncroachmentWorldToLocal(const ActorMovement& Actor) const = 0;
    virtual EncroachmentMatrix EncroachmentLocalToWorld(const ActorMovement& Actor) const = 0;
    virtual BoundingCylinder GetBoundingCylinder(const ActorMovement& Actor) const = 0;
    std::vector<CollisionHit> ActorEncroachmentCheck(ActorMovement& Actor,
        Core::Vector Location, Core::Rotator Rotation, std::uint32_t TraceFlags);
    virtual void MoveSmooth(ActorMovement& Actor, Core::Vector Delta) = 0;
    virtual std::optional<float> PawnCylinderRadius(ActorMovement& Actor) = 0;
    virtual void ActorLineCheck(CollisionHit& Hit, ActorMovement& Actor, Core::Vector Start,
        Core::Vector End, Core::Vector Extent, std::uint32_t TraceFlags) = 0;
    virtual void PushedBy(ActorMovement& Actor, ActorMovement& Encroacher) = 0;
    virtual void RanInto(ActorMovement& Actor, ActorMovement& Other) = 0;
    virtual void EncroachedBy(ActorMovement& Actor, ActorMovement& Encroacher) = 0;
    virtual void ClearBase(ActorMovement& Actor, Core::Vector FloorNormal, bool NotifyActor) = 0;
    virtual void UpdateComponentsForMove(ActorMovement& Actor, bool CollisionUpdate, bool TransformOnly) = 0;
    bool IsOverlapping(ActorMovement& Actor, ActorMovement& Other, CollisionHit* Hit,
        UPrimitiveComponent* OtherPrimitive = nullptr, Core::Vector OverlapAdjust = {});
    virtual void EndTouch(ActorMovement& Actor, ActorMovement* Other, bool NoNotifySelf) = 0;
    virtual void FindTouchingActors(ActorMovement& Actor) = 0;
    virtual void SetZone(ActorMovement& Actor, bool Test, bool ForceRefresh) = 0;

    virtual Core::Vector CollisionSweepOrigin(const ActorMovement& Actor,
        const UPrimitiveComponent& Component) const = 0;
    virtual bool IsPawnForPenetrationRecovery(ActorMovement& Actor) = 0;
    virtual void NotifyBumpLevel(ActorMovement& Actor, Core::Vector Location, Core::Vector Normal) = 0;
    virtual void NotifyBump(ActorMovement& Actor, ActorMovement& Other, UPrimitiveComponent* HitComponent,
        Core::Vector Normal) = 0;
    virtual void BeginTouch(ActorMovement& Actor, ActorMovement& Other, UPrimitiveComponent* HitComponent,
        Core::Vector Location, Core::Vector Normal) = 0;
    virtual void UpdatePushBody(ActorMovement& Actor) = 0;

    virtual void UpdateBasedRotation(ActorMovement& Child, Core::Rotator& Rotation,
        Core::Rotator ReducedDelta) = 0;
    virtual void ReverseBasedRotation(ActorMovement& Child) = 0;
    virtual bool EncroachingOn(ActorMovement& Actor, ActorMovement& Other) = 0;

private:
    friend class FPrimitiveOctree;
    static Core::Vector NormalizeContactNormal(Core::Vector Normal);
    bool TryPushEncroachedActor(ActorMovement& Actor, ActorMovement& Other, Core::Vector Delta);
    void UntouchNonOverlappingActors(ActorMovement& Actor);
    bool MoveAttachedActors(ActorMovement& Actor, Core::Vector FinalDelta, Core::Rotator OldRotation,
        Core::Rotator RequestedRotation, bool NoFail);
};
}
