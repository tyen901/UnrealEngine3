#include "WorldPlacement.h"

#include "UnLevel.h"
#include "UnModel.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace UE3::Engine
{
namespace
{
using Core::Vector;

constexpr std::uint32_t TraceLevel = 0x4;
constexpr std::uint32_t TraceActorMask = 0x209b;
constexpr std::uint32_t TraceStopAtAnyHit = 0x200;
constexpr std::uint32_t TraceSingleResult = 0x400;
constexpr std::uint32_t TraceMaterial = 0x800;
constexpr float TraceOverlap = 5.0f;
constexpr float TraceScaleEpsilon = 0.0001f;
constexpr double MinActorTraceScale = 1e-8;
constexpr std::size_t MaxLineHits = 64;

Vector Scale(Vector V, float S)
{
    return {V.X * S, V.Y * S, V.Z * S};
}

float ActorTraceEndScale(Vector Start, const CollisionHit& LevelHit)
{
    const float X = LevelHit.Location.X - Start.X;
    const long double Y = static_cast<long double>(LevelHit.Location.Y) - Start.Y;
    const long double Z = static_cast<long double>(LevelHit.Location.Z) - Start.Z;
    const long double WideX = X;
    const float Length = static_cast<float>(std::sqrt((Y * Y + Z * Z) + WideX * WideX));
    return std::min(((Length + TraceOverlap) * LevelHit.Time) / (Length + TraceScaleEpsilon), 1.0f);
}

int CompareHitTimes(const void* Left, const void* Right)
{
    const float A = static_cast<const CollisionHit*>(Left)->Time;
    const float B = static_cast<const CollisionHit*>(Right)->Time;
    return A < B ? -1 : A > B ? 1 : 0;
}
}

std::vector<CollisionHit> WorldPlacement::MultiLineCheck(ActorMovement* Source, Vector Start,
    Vector End, Vector Extent, std::uint32_t TraceFlags)
{
    CollisionHit Closest;
    if (TraceFlags & TraceLevel)
    {
        for (std::size_t Index = 0; Index < CollisionLevels.size(); ++Index)
        {
            auto& Level = *CollisionLevels[Index];
            CollisionHit Hit;
            Level.Model->LineCheck(Hit, Start, End, Extent, TraceFlags);
            if (Hit.Time < Closest.Time)
            {
                Hit.HitLevel = &Level;
                Hit.LevelIndex = static_cast<std::int32_t>(Index);
                Closest = Hit;
            }
        }
    }

    std::vector<CollisionHit> Results;
    float ScaleToOriginal = 1.0f;
    if (Closest.HitLevel)
    {
        Closest.Actor = &WorldInfo();
        if ((TraceFlags & TraceMaterial) && Extent == Vector{} && Closest.Item != -1)
        {
            auto& Level = *Closest.HitLevel;
            const auto Material = Level.Model->Surfs.at(Level.Model->Nodes.at(Closest.Item).iSurf).MaterialIndex;
            if (Material)
                Closest.Material = ResolveBspMaterial(Level, Material);
        }
        Results.push_back(Closest);
        ScaleToOriginal = ActorTraceEndScale(Start, Closest);
        End = Start + Scale(End - Start, ScaleToOriginal);
    }

    if (ScaleToOriginal > MinActorTraceScale && (TraceFlags & TraceActorMask) &&
        (Results.empty() || !(TraceFlags & TraceStopAtAnyHit)))
    {
        const auto ActorHits = CollisionHash.ActorLineCheck(*this, Source, Start, End, Extent, TraceFlags);
        for (auto Hit : ActorHits)
        {
            if (Results.size() == MaxLineHits)
                break;
            Hit.Time *= ScaleToOriginal;
            Results.push_back(Hit);
        }
    }
    if (Results.size() > 1)
        std::qsort(Results.data(), Results.size(), sizeof(CollisionHit), CompareHitTimes);
    return Results;
}

void WorldPlacement::SingleLineCheck(CollisionHit& Hit, Vector Start, Vector End,
    Vector Extent, std::uint32_t TraceFlags)
{
    const auto Hits = MultiLineCheck(nullptr, Start, End, Extent, TraceFlags | TraceSingleResult);
    if (Hits.empty())
    {
        Hit.Time = 1.0f;
        Hit.Actor = nullptr;
        return;
    }
    Hit = Hits.front();
    ResolveSingleLineMaterials(Hit);
}
}
