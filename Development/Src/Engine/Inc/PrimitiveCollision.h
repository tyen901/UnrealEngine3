#pragma once

#include "Vector.h"

namespace UE3::Engine
{
class ActorMovement;

struct PrimitiveBounds
{
    Core::Vector Origin{};
    Core::Vector BoxExtent{};
    float SphereRadius = 0.0f;
};

class UPrimitiveComponent
{
public:
    virtual ~UPrimitiveComponent() = default;
    virtual bool IsValidComponent() const noexcept { return !PendingKill; }
    bool ShouldCollide() const noexcept;


    ActorMovement* Owner = nullptr;
    Core::Vector Origin{};
    PrimitiveBounds Bounds{};
    bool Attached = false;
    bool PendingKill = false;
    bool CollideActors = false;
    bool BlockActors = false;
    bool ExcludedFromFlaggedTraces = false;
    bool BlockZeroExtent = false;
    bool BlockNonZeroExtent = false;
};

struct CollisionHit;

class UCylinderComponent final : public UPrimitiveComponent
{
public:
    UCylinderComponent()
    {
        BlockZeroExtent = true;
        BlockNonZeroExtent = true;
    }

    void UpdateBounds() noexcept;
    bool LineCheck(CollisionHit& Hit, Core::Vector Start, Core::Vector End, Core::Vector Extent);
    bool PointCheck(CollisionHit& Hit, Core::Vector Location, Core::Vector Extent) const;

    float CollisionRadius = 22.0f;
    float CollisionHeight = 22.0f;
};
}
