/*=============================================================================
	UnModel.h: Unreal UModel definition.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#pragma once

#if defined(UE3_RETAIL_RECONSTRUCTION)

#include <Core/Object/UnObj.h>
#include "Vector.h"

#include <cstdint>
#include <vector>

namespace UE3::Core { class FMemoryReader; }

namespace UE3::Engine
{
struct CollisionHit;
struct FBspPlane
{
    Core::Vector Normal;
    float Distance;
};

struct FBspNode
{
    FBspPlane Plane;
    std::int32_t iBack;
    std::int32_t iFront;
    std::int32_t iCollisionBound;
    std::uint8_t NumVertices;
    std::uint8_t NodeFlags;
    std::int32_t iVertPool;
    std::int32_t iSurf;
    std::int32_t iPlane;
};

struct FBspSurf
{
    std::int32_t MaterialIndex;
    FBspPlane Plane;
};

struct FVert
{
    std::int32_t pVertex;
};

struct UModel : public Core::UObject
{
    using Core::UObject::UObject;

    bool RootOutside = false;
    bool Linked = false;
    std::vector<FBspNode> Nodes;
    std::vector<std::uint32_t> LeafHulls;
    std::vector<Core::Vector> Points;
    std::vector<FVert> Verts;
    std::vector<FBspSurf> Surfs;

    void Serialize(Core::FMemoryReader& Reader);
    bool LineCheck(CollisionHit& Hit, Core::Vector Start, Core::Vector End,
        Core::Vector Extent, std::uint32_t TraceFlags) const;
    bool PointCheck(CollisionHit& Hit, Core::Vector Location, Core::Vector Extent) const;
};

}

#else

#include "UnModelResources.h"

#endif
