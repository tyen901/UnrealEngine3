#include "WorldPlacement.h"

#include "UnLevel.h"
#include "UnModel.h"

#include <initializer_list>

namespace UE3::Engine
{
namespace
{
using Core::Vector;
constexpr std::uint32_t TraceWorld = 0x2086;
constexpr std::uint32_t TracePlacementPoint = 0x22c6;
constexpr std::uint32_t TraceLevel = 0x4;
constexpr std::uint32_t TraceStopAtAnyHit = 0x200;
constexpr std::uint32_t TraceComplexCollision = 0x20000;
constexpr float SliceHeight = 1.0f;
constexpr float CornerOffset = 0.55f;
constexpr float CornerAdjustment = 1.1f;
constexpr float Overshoot = 0.2f;

Vector Scale(Vector V, float S)
{
    return {V.X * S, V.Y * S, V.Z * S};
}
}

std::optional<CollisionHit> WorldPlacement::FirstPointHit(Vector Location, Vector Extent, std::uint32_t TraceFlags)
{
    if (TraceFlags & TraceLevel)
    {
        CollisionHit Hit;
        for (std::size_t Index = 0; Index < CollisionLevels.size(); ++Index)
        {
            auto& Level = *CollisionLevels[Index];
            if (Level.Model->PointCheck(Hit, Location, Extent))
            {
                Hit.Actor = &WorldInfo();
                Hit.HitLevel = &Level;
                Hit.LevelIndex = static_cast<std::int32_t>(Index);
                if ((TraceFlags & TraceStopAtAnyHit) == 0)
                    CollisionHash.ActorPointCheck(*this, Location, Extent, TraceFlags);
                return Hit;
            }
        }
    }

    const auto Hits = CollisionHash.ActorPointCheck(*this, Location, Extent, TraceFlags);
    return Hits.empty() ? std::nullopt : std::optional{Hits.front()};
}

bool WorldPlacement::EncroachingWorldGeometry(CollisionHit& Hit, Vector Location, Vector Extent,
    bool TraceComplex)
{
    const auto First = FirstPointHit(Location, Extent,
        TracePlacementPoint | (TraceComplex ? TraceComplexCollision : 0u));
    if (!First)
        return false;
    Hit = *First;
    return true;
}

bool WorldPlacement::CheckSlice(Vector& Location, Vector Extent, bool& TryCorners)
{
    CollisionHit Hit;
    TryCorners = false;
    const Vector Slice{Extent.X, Extent.Y, SliceHeight};
    if (EncroachingWorldGeometry(Hit, Location, Slice, false))
    {
        TryCorners = true;
        return false;
    }

    const Vector Down{0, 0, Extent.Z};
    SingleLineCheck(Hit, Location, {Location.X, Location.Y, Location.Z - 2.0f * Down.Z}, Slice, TraceWorld);
    const Vector FloorNormal = Hit.Normal;
    const bool SweepBackUp = !Hit.Actor || Hit.Time > 0.5f;
    if (!Hit.Actor)
        Location.Z -= Down.Z;
    else if (SweepBackUp)
    {
        Location = Location - Scale(Down, 2.0f * Hit.Time - 1.0f);
        Location.Z += SliceHeight;
    }
    else
    {
        Location = Location + Scale(Down, (0.5f - Hit.Time) * 2.0f);
        Location.Z += SliceHeight;
    }

    if (EncroachingWorldGeometry(Hit, Location, Extent, false))
    {
        Location = Location + Scale({FloorNormal.X, FloorNormal.Y, 0}, Extent.X);
        return !EncroachingWorldGeometry(Hit, Location, Extent, false);
    }

    if (SweepBackUp)
    {
        SingleLineCheck(Hit, Location, {Location.X, Location.Y, Location.Z + Down.Z}, Extent, TraceWorld);
        if (Hit.Actor)
            Location = Hit.Location;
    }
    return true;
}

bool WorldPlacement::FindSpot(Vector Extent, Vector& Location, bool TraceComplex)
{
    CollisionHit Hit;
    if (!EncroachingWorldGeometry(Hit, Location, Extent, TraceComplex))
        return true;
    if (Extent == Vector{})
        return false;

    const Vector Start = Location;
    bool TryCorners;
    if (CheckSlice(Location, Extent, TryCorners))
        return true;
    if (!TryCorners)
        return false;

    Location = Start;
    const Vector Slice{Extent.X * 0.5f, Extent.Y * 0.5f, SliceHeight};
    int ClearCount = 0;
    for (int X : {-1, 1})
        for (int Y : {-1, 1})
        {
            if (ClearCount == 2)
                break;
            const float DX = (static_cast<float>(X) * Extent.X) * CornerOffset;
            const float DY = (static_cast<float>(Y) * Extent.Y) * CornerOffset;
            if (!EncroachingWorldGeometry(Hit, {Start.X + DX, Start.Y + DY, Start.Z}, Slice, TraceComplex))
            {
                Location.X += DX * CornerAdjustment;
                Location.Y += DY * CornerAdjustment;
                ++ClearCount;
            }
        }

    if (!ClearCount)
        return false;
    if (ClearCount == 1)
        Location = Scale(Location, 2.0f) - Start;

    SingleLineCheck(Hit, Start, Location, {}, TraceWorld);
    if (Hit.Actor)
        return false;
    if (EncroachingWorldGeometry(Hit, Location, Extent, TraceComplex) &&
        !CheckSlice(Location, Extent, TryCorners))
        return false;

    SingleLineCheck(Hit, Location, Start + Scale(Start - Location, Overshoot), Extent, TraceWorld);
    if (Hit.Actor)
        Location = Hit.Location;
    return true;
}
}
