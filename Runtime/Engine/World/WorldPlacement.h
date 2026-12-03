#pragma once

#include "UnOctree.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace UE3::Engine
{
class WorldPlacement
{
public:
    bool FindSpot(Core::Vector Extent, Core::Vector& Location, bool TraceComplex);
    std::vector<ULevel*> CollisionLevels;
    void AttachCollisionPrimitive(UPrimitiveComponent& Primitive);
    void DetachCollisionPrimitive(UPrimitiveComponent& Primitive);
    void UpdateCollisionPrimitive(UPrimitiveComponent& Primitive);

protected:
    friend class FPrimitiveOctree;
    FPrimitiveOctree CollisionHash;
    virtual bool HasBegunPlayAndNotAssociatingLevel() const = 0;
    virtual bool ShouldTrace(ActorMovement& Candidate, UPrimitiveComponent& Primitive,
        ActorMovement* Source, std::uint32_t TraceFlags);
    virtual bool IsBlockedBy(ActorMovement& Actor, ActorMovement& Other, UPrimitiveComponent* Component) = 0;
    bool ComponentPointCheck(UPrimitiveComponent& Primitive, CollisionHit& Hit, Core::Vector Location,
        Core::Vector Extent, std::uint32_t TraceFlags);
    virtual bool PrimitivePointCheck(UPrimitiveComponent& Primitive, CollisionHit& Hit, Core::Vector Location,
        Core::Vector Extent, std::uint32_t TraceFlags) = 0;

    virtual ~WorldPlacement() = default;
    std::optional<CollisionHit> FirstPointHit(Core::Vector Location, Core::Vector Extent,
        std::uint32_t TraceFlags);
    virtual ActorMovement& WorldInfo() = 0;
    std::vector<CollisionHit> MultiLineCheck(ActorMovement* Source, Core::Vector Start,
        Core::Vector End, Core::Vector Extent, std::uint32_t TraceFlags);
    void SingleLineCheck(CollisionHit& Hit, Core::Vector Start, Core::Vector End,
        Core::Vector Extent, std::uint32_t TraceFlags);
    bool ComponentLineCheck(UPrimitiveComponent& Primitive, CollisionHit& Hit, Core::Vector Start,
        Core::Vector End, Core::Vector Extent, std::uint32_t TraceFlags);
    virtual bool PrimitiveLineCheck(UPrimitiveComponent& Primitive, CollisionHit& Hit, Core::Vector Start,
        Core::Vector End, Core::Vector Extent, std::uint32_t TraceFlags) = 0;
    virtual MaterialInterface* ResolveBspMaterial(ULevel& Level, std::int32_t PackageIndex) = 0;
    virtual void ResolveSingleLineMaterials(CollisionHit& Hit) = 0;

private:
    bool EncroachingWorldGeometry(CollisionHit& Hit, Core::Vector Location, Core::Vector Extent,
        bool TraceComplex);
    bool CheckSlice(Core::Vector& Location, Core::Vector Extent, bool& TryCorners);
};
}
