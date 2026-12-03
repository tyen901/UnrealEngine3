#include "WorldActorMovement.h"

#include "ActorMovement.h"
#include "PrimitiveCollision.h"

namespace UE3::Engine
{
namespace
{
constexpr std::uint32_t TraceComplex = 0x20000;

bool OverlapCylinders(const UCylinderComponent& A, const UCylinderComponent& B, Core::Vector Adjust)
{
    const auto D = (A.Origin + Adjust) - B.Origin;
    const float Height = A.CollisionHeight + B.CollisionHeight;
    if (!(Height * Height > D.Z * D.Z))
        return false;

    const float Radius = A.CollisionRadius + B.CollisionRadius;
    return Radius * Radius > D.Y * D.Y + D.X * D.X;
}
}

bool WorldActorMovement::IsOverlapping(ActorMovement& Actor, ActorMovement& Other,
    CollisionHit* Hit, UPrimitiveComponent* OtherPrimitive, Core::Vector OverlapAdjust)
{
    if ((Actor.IsBrush() && Other.IsBrush()) || &Other == &WorldInfo() || &Actor == &Other ||
        (Actor.IsEncroacher() && Other.IsEncroacher()) || Actor.IsBasedOn(&Other) ||
        Other.IsBasedOn(&Actor) || !Actor.CollideActors || !Other.CollideActors)
        return false;

    ActorMovement* PrimitiveActor;
    ActorMovement* BoxActor;
    bool ForceSimple = false;
    if (Actor.IsVolume())
    {
        PrimitiveActor = &Actor;
        BoxActor = &Other;
        ForceSimple = true;
    }
    else if (Other.IsVolume())
    {
        PrimitiveActor = &Other;
        BoxActor = &Actor;
        ForceSimple = true;
    }
    else if (Actor.IsEncroacher())
    {
        PrimitiveActor = &Actor;
        BoxActor = &Other;
    }
    else if (Other.IsEncroacher())
    {
        PrimitiveActor = &Other;
        BoxActor = &Actor;
    }
    else
    {
        auto* A = dynamic_cast<UCylinderComponent*>(Actor.CollisionComponent);
        auto* B = dynamic_cast<UCylinderComponent*>(Other.CollisionComponent);
        if (A && B)
        {
            if (!OverlapCylinders(*A, *B, OverlapAdjust))
                return false;
            if (Hit)
                Hit->Component = B;
            return true;
        }

        if (A)
        {
            PrimitiveActor = &Other;
            BoxActor = &Actor;
        }
        else if (B)
        {
            PrimitiveActor = &Actor;
            BoxActor = &Other;
        }
        else
            return false;
    }

    if (!BoxActor->CollisionComponent)
        return false;

    const auto Bounds = BoxActor->CollisionComponent->Bounds;
    Core::Vector Min = Bounds.Origin - Bounds.BoxExtent;
    Core::Vector Max = Bounds.Origin + Bounds.BoxExtent;
    if (BoxActor == &Actor)
    {
        Min = Min + OverlapAdjust;
        Max = Max + OverlapAdjust;
    }
    else
    {
        Min = Min - OverlapAdjust;
        Max = Max - OverlapAdjust;
    }
    const auto Span = Max - Min;
    const Core::Vector Extent{Span.X * 0.5f, Span.Y * 0.5f, Span.Z * 0.5f};
    const Core::Vector Center = Extent + Min;
    const auto TraceFlags = BoxActor->CollideComplex && !ForceSimple ? TraceComplex : 0;

    CollisionHit Scratch{.Time = 0.0f};
    auto& Result = Hit ? *Hit : Scratch;
    const auto Query = [&](UPrimitiveComponent* Part)
    {
        if (!Part || !Part->CollideActors || !Part->BlockNonZeroExtent)
            return false;
        return ComponentPointCheck(*Part, Result, Center, Extent, TraceFlags);
    };

    UPrimitiveComponent* Contact = nullptr;
    if (OtherPrimitive && PrimitiveActor == &Other)
    {
        if (Query(OtherPrimitive))
            Contact = OtherPrimitive;
    }
    else
    {
        for (std::size_t Index = 0; Index < PrimitiveActor->Components.size(); ++Index)
        {
            auto* Part = PrimitiveActor->Components[Index];
            if (Query(Part))
            {
                Contact = Part;
                break;
            }
        }
    }
    Result.Component = Contact;
    return Contact != nullptr;
}
}
