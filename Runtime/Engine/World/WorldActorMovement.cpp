#include "WorldActorMovement.h"

#include "ActorMovement.h"

namespace UE3::Engine
{
bool WorldActorMovement::FarMoveActor(ActorMovement& Actor, Core::Vector Destination, FarMoveOptions Options)
{
    if ((Actor.Static || !Actor.Movable) && HasBegunPlay())
        return false;

    const Core::Vector Previous = Actor.Location();
    if (Options.Test && Previous == Destination)
        return true;

    bool Accepted = true;
    if (!Options.NoCheck)
    {
        if (Actor.CollideWorld || (Actor.CollideWhenPlacing && !IsNetClient()))
        {
            const bool TraceComplex = Actor.CollideComplex;
            Accepted = FindSpot(GetCylinderExtent(Actor), Destination, TraceComplex);
        }
        if (Accepted && !Options.Test)
            Accepted = !CheckEncroachment(Actor, Destination, Actor.Rotation(), false);
    }

    if (Previous != Actor.Location() && !Options.Test && !Actor.IsEncroacher())
        return Accepted;

    if (Accepted)
    {
        if (!Options.Test)
        {
            Actor.JustTeleported = true;
            if (!Options.AttachedMove)
                ClearBase(Actor, {0.0f, 0.0f, 1.0f}, true);

            for (std::size_t Index = 0; Index < Actor.Attached.size(); ++Index)
            {
                if (auto* Child = Actor.Attached[Index])
                    FarMoveActor(*Child, (Child->Location() + Destination) - Actor.Location(),
                        {false, Options.NoCheck, true});
            }
        }
        WriteLocation(Actor, Destination);
    }

    if (!Options.Test)
    {
        UpdateComponentsForMove(Actor, ActiveWorldInTick(), true);
        if (Actor.CollideActors)
        {
            UntouchNonOverlappingActors(Actor);
            FindTouchingActors(Actor);
        }
    }
    if (Accepted)
        SetZone(Actor, Options.Test, false);
    return Accepted;
}

void WorldActorMovement::UntouchNonOverlappingActors(ActorMovement& Actor)
{
    for (std::size_t Index = 0; Index < Actor.Touching.size();)
    {
        auto* Other = Actor.Touching[Index];
        if (Other && !IsOverlapping(Actor, *Other, nullptr))
            EndTouch(Actor, Actor.Touching[Index], false);
        else
            ++Index;
    }
}
}
