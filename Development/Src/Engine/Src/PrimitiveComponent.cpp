/*=============================================================================
	PrimitiveComponent.cpp: Primitive component implementation.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#if defined(UE3_RETAIL_RECONSTRUCTION)

#include "PrimitiveCollision.h"

#include "ActorMovement.h"
#include "CollisionHit.h"

#else

#include "EnginePrivate.h"

#endif

#include "VectorMath.h"

#include <algorithm>
#include <bit>
#include <cmath>

namespace
{
template <typename Vector>
Vector SafeNormal(Vector V)
{
    const float SizeSquared = (V.Z * V.Z + V.Y * V.Y) + V.X * V.X;
    if (SizeSquared == 1.0f)
        return V;
    if (SizeSquared < 1e-8f)
        return {0, 0, 0};

    const float Refined = UE3::Core::ReciprocalSquareRoot(SizeSquared);
    return {Refined * V.X, V.Y * Refined, V.Z * Refined};
}
float CylinderSphereRadius(float Radius, float Height)
{
    const long double R = Radius;
    const long double H = Height;
    return static_cast<float>(std::sqrt((H * H + R * R) + R * R));
}

template <typename HitType, typename Vector, typename Actor, typename Component>
bool CylinderLineHit(HitType& Hit, Vector Origin, float CollisionRadius, float CollisionHeight,
    Actor* Owner, Component* Cylinder, Vector Start, Vector End, Vector Extent)
{
    constexpr float Pullback = 0.001f;
    constexpr float InwardThreshold = -0.1f;
    constexpr float MinHorizontalTravelSquared = std::bit_cast<float>(0x322bcc76u);
    constexpr float MinNormalSquared = 1e-8f;

    Hit.Time = 1.0f;
    Hit.Normal = {0, 0, 1};
    if (!Owner)
        return false;

    const Vector Expanded{CollisionRadius + Extent.X, CollisionRadius + Extent.Y, CollisionHeight + Extent.Z};
    const auto Min = Origin - Expanded;
    const auto Max = Origin + Expanded;
    if ((Start.X > Max.X && End.X > Max.X) || (Start.X < Min.X && End.X < Min.X) ||
        (Start.Y > Max.Y && End.Y > Max.Y) || (Start.Y < Min.Y && End.Y < Min.Y) ||
        (Start.Z > Max.Z && End.Z > Max.Z) || (Start.Z < Min.Z && End.Z < Min.Z))
        return false;

    const Vector Travel = End - Start;
    float Entry = 0.0f, Exit = 1.0f;
    const auto ClipZ = [&](float Plane, float Direction)
    {
        const float From = (Start.Z - Plane) * Direction;
        const float To = (End.Z - Plane) * Direction;
        if (From > 0.0f && To < 0.0f)
        {
            const float At = (Plane - Start.Z) / Travel.Z;
            if (At > Entry)
            {
                Entry = At;
                Hit.Normal = {0, 0, Direction};
            }
        }
        else if (From < 0.0f && To > 0.0f)
            Exit = std::min(Exit, (Plane - Start.Z) / Travel.Z);
    };
    ClipZ(Max.Z, 1.0f);
    ClipZ(Min.Z, -1.0f);
    if (Entry >= Exit)
        return false;

    const Vector Local = Start - Origin;
    const float A = Travel.Y * Travel.Y + Travel.X * Travel.X;
    const float B = (Travel.Y * Local.Y + Travel.X * Local.X) * 2.0f;
    const float C = (Local.Y * Local.Y + Local.X * Local.X) - Expanded.X * Expanded.X;
    if (C < 1.0f && Start.Z > Min.Z && Start.Z < Max.Z)
    {
        if (!(((Travel.Z * 0.0f) * Local.Z + Travel.Y * Local.Y) +
                Travel.X * Local.X < InwardThreshold))
            return false;

        Hit.Time = 0.0f;
        Hit.Location = Start;
        Hit.Normal = SafeNormal(Vector{Local.X, Local.Y, Local.Z * 0.0f});
        Hit.Actor = Owner;
        Hit.Component = Cylinder;
        Hit.Material = nullptr;
        return true;
    }

    const float Discriminant = B * B - (C * A) * 4.0f;
    if (Discriminant < 0.0f)
        return false;
    if (A >= MinHorizontalTravelSquared)
    {
        const float Root = std::sqrt(Discriminant);
        const float Inv2A = 0.5f / A;
        Exit = std::min(Exit, (Root - B) * Inv2A);
        const float RadialEntry = 0.0f - (Root + B) * Inv2A;
        if (RadialEntry > Entry)
        {
            Entry = RadialEntry;
            Hit.Normal = {Start.X + Travel.X * Entry - Origin.X, Start.Y + Travel.Y * Entry - Origin.Y, 0};
            const float SizeSquared = Hit.Normal.X * Hit.Normal.X + Hit.Normal.Y * Hit.Normal.Y;
            if (SizeSquared > MinNormalSquared)
            {
                const float Inv = UE3::Core::ReciprocalSquareRoot(SizeSquared);
                Hit.Normal = {Hit.Normal.X * Inv, Hit.Normal.Y * Inv, Hit.Normal.Z * Inv};
            }
        }
        if (Entry >= Exit)
            return false;
    }
    else if (C > 0.0f)
        return false;

    Hit.Time = std::clamp(Entry - Pullback, 0.0f, 1.0f);
    Hit.Location = Start + Vector{Travel.X * Hit.Time, Travel.Y * Hit.Time, Travel.Z * Hit.Time};
    Hit.Actor = Owner;
    Hit.Component = Cylinder;
    return true;
}

template <typename HitType, typename Vector, typename Actor>
bool CylinderPointHit(HitType& Hit, Vector Origin, float CollisionRadius, float CollisionHeight,
    Actor* Owner, Vector Location, Vector Extent)
{
    if (!Owner)
        return false;

    const Vector Delta = Origin - Location;
    const float Height = CollisionHeight + Extent.Z;
    const float Radius = CollisionRadius + Extent.X;
    if (!(Height * Height > Delta.Z * Delta.Z) ||
        !(Radius * Radius > Delta.Y * Delta.Y + Delta.X * Delta.X))
        return false;

    Hit.Actor = Owner;
    Hit.Normal = SafeNormal(Location - Origin);
    if (Hit.Normal.Z < -0.5f || Hit.Normal.Z > 0.5f)
        Hit.Location = {Location.X, Location.Y, Origin.Z - Extent.Z};
    else
    {
        const Vector Horizontal = SafeNormal(Vector{Hit.Normal.X, Hit.Normal.Y, Hit.Normal.Z * 0.0f});
        Hit.Location = {Origin.X - Horizontal.X * Extent.X,
            Origin.Y - Horizontal.Y * Extent.X, (Origin.Z - Horizontal.Z * Extent.X) + Location.Z};
    }
    return true;
}
}

#if defined(UE3_RETAIL_RECONSTRUCTION)

namespace UE3::Engine
{
bool UPrimitiveComponent::ShouldCollide() const noexcept
{
    return CollideActors && (!Owner || Owner->CollideActors);
}

void UCylinderComponent::UpdateBounds() noexcept
{
    Bounds = {Origin, {CollisionRadius, CollisionRadius, CollisionHeight},
        CylinderSphereRadius(CollisionRadius, CollisionHeight)};
}

bool UCylinderComponent::LineCheck(CollisionHit& Hit, Core::Vector Start, Core::Vector End, Core::Vector Extent)
{
    return CylinderLineHit(Hit, Origin, CollisionRadius, CollisionHeight, Owner, this, Start, End, Extent);
}

bool UCylinderComponent::PointCheck(CollisionHit& Hit, Core::Vector Location, Core::Vector Extent) const
{
    return CylinderPointHit(Hit, Origin, CollisionRadius, CollisionHeight, Owner, Location, Extent);
}
}

#else

UBOOL UPrimitiveComponent::ShouldCollide() const
{
    return CollideActors && (!Owner || Owner->bCollideActors);
}

void UCylinderComponent::UpdateBounds()
{
    Bounds = FBoxSphereBounds(GetOrigin(), FVector(CollisionRadius, CollisionRadius, CollisionHeight),
        CylinderSphereRadius(CollisionRadius, CollisionHeight));
}

UBOOL UCylinderComponent::LineCheck(FCheckResult& Hit, const FVector& End, const FVector& Start,
    const FVector& Extent, DWORD)
{
    return !CylinderLineHit(Hit, GetOrigin(), CollisionRadius, CollisionHeight, Owner, this, Start, End, Extent);
}

UBOOL UCylinderComponent::PointCheck(FCheckResult& Hit, const FVector& Location, const FVector& Extent, DWORD)
{
    return !CylinderPointHit(Hit, GetOrigin(), CollisionRadius, CollisionHeight, Owner, Location, Extent);
}

#endif
