/*=============================================================================
	UnOctree.h: Octree implementation header
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#pragma once

#if defined(UE3_RETAIL_RECONSTRUCTION)

#include "CollisionHit.h"

#include <memory>
#include <vector>

namespace UE3::Engine
{
class UPrimitiveComponent;
class WorldPlacement;
class WorldActorMovement;

class FPrimitiveOctree
{
public:
    FPrimitiveOctree();
    ~FPrimitiveOctree();
    FPrimitiveOctree(const FPrimitiveOctree&) = delete;
    FPrimitiveOctree& operator=(const FPrimitiveOctree&) = delete;

    void AddPrimitive(UPrimitiveComponent& Primitive, bool BegunPlayAndNotAssociatingLevel);
    void RemovePrimitive(UPrimitiveComponent& Primitive);

    std::vector<CollisionHit> ActorLineCheck(WorldPlacement& World, ActorMovement* Source, Core::Vector Start,
        Core::Vector End, Core::Vector Extent, std::uint32_t TraceFlags);
    std::vector<CollisionHit> ActorPointCheck(WorldPlacement& World, Core::Vector Location,
        Core::Vector Extent, std::uint32_t TraceFlags);
    std::vector<CollisionHit> ActorEncroachmentCheck(WorldActorMovement& World, ActorMovement& Actor,
        Core::Vector Adjust, std::uint32_t TraceFlags);

private:
    struct FStorage;
    std::unique_ptr<FStorage> Storage;
};
}

#else

#define USE_SIMD_LINE_BOX (1)

#if USE_SIMD_LINE_BOX
#define USE_SIMD_ZELINE (1)
#else
#define USE_SIMD_ZELINE (0)  // must stay zero
#endif

enum
{
	CHILDXMAX = 0x004,
	CHILDYMAX = 0x002,
	CHILDZMAX = 0x001
};

//
//	FOctreeNodeBounds - An octree node bounding cube.
//
#if USE_SIMD_LINE_BOX
MS_ALIGN(16)
#endif
struct FOctreeNodeBounds
{
	FVector	Center;
	FLOAT	Extent;

	FOctreeNodeBounds(const FVector& InCenter,FLOAT InExtent):
		Center(InCenter),
		Extent(InExtent)
	{}
#if USE_SIMD_LINE_BOX
	FOctreeNodeBounds()
	{
	}
#endif
	FOctreeNodeBounds(const FOctreeNodeBounds& InParentBounds, INT InChildIndex)
	{
		Extent = InParentBounds.Extent * 0.5f;
		Center.X = InParentBounds.Center.X + (((InChildIndex & CHILDXMAX) >> 1) - 1) * Extent;
		Center.Y = InParentBounds.Center.Y + (((InChildIndex & CHILDYMAX)     ) - 1) * Extent;
		Center.Z = InParentBounds.Center.Z + (((InChildIndex & CHILDZMAX) << 1) - 1) * Extent;
	}

	// GetBox - Returns a FBox representing the cube.
	FORCEINLINE FBox GetBox() const
	{
		return FBox(Center - FVector(Extent,Extent,Extent),Center + FVector(Extent,Extent,Extent));	}

	// IsInsideBox - Returns whether this cube is inside the given box.
	FORCEINLINE UBOOL IsInsideBox(const FBox& InBox) const
	{
		if(Center.X - Extent < InBox.Min.X || Center.X + Extent > InBox.Max.X)
			return 0;
		else if(Center.Y - Extent < InBox.Min.Y || Center.Y + Extent > InBox.Max.Y)
			return 0;
		else if(Center.Z - Extent < InBox.Min.Z || Center.Z + Extent > InBox.Max.Z )
			return 0;
		else
			return 1;
	}
}
#if USE_SIMD_LINE_BOX
GCC_ALIGN(16)
#endif
;

class FOctreeNodeBase
{
public:
	/** Create array of children node indices that this box overlaps. */
	inline INT FindChildren(const FOctreeNodeBounds& ParentBounds, const FBox& testBox, INT* childIXs)
	{
		INT childCount = 0;

		if(testBox.Max.X > ParentBounds.Center.X) // XMAX
		{
			if(testBox.Max.Y > ParentBounds.Center.Y) // YMAX
			{
				if(testBox.Max.Z > ParentBounds.Center.Z) // ZMAX
					childIXs[childCount++] = CHILDXMAX+CHILDYMAX+CHILDZMAX;
				if(testBox.Min.Z <= ParentBounds.Center.Z) // ZMIN
					childIXs[childCount++] = CHILDXMAX+CHILDYMAX          ;
			}

			if(testBox.Min.Y <= ParentBounds.Center.Y) // YMIN
			{
				if(testBox.Max.Z > ParentBounds.Center.Z) // ZMAX
					childIXs[childCount++] = CHILDXMAX+          CHILDZMAX;
				if(testBox.Min.Z <= ParentBounds.Center.Z) // ZMIN
					childIXs[childCount++] = CHILDXMAX                    ;
			}
		}

		if(testBox.Min.X <= ParentBounds.Center.X) // XMIN
		{
			if(testBox.Max.Y > ParentBounds.Center.Y) // YMAX
			{
				if(testBox.Max.Z > ParentBounds.Center.Z) // ZMAX
					childIXs[childCount++] =           CHILDYMAX+CHILDZMAX;
				if(testBox.Min.Z <= ParentBounds.Center.Z) // ZMIN
					childIXs[childCount++] =           CHILDYMAX          ;
			}

			if(testBox.Min.Y <= ParentBounds.Center.Y) // YMIN
			{
				if(testBox.Max.Z > ParentBounds.Center.Z) // ZMAX
					childIXs[childCount++] =                     CHILDZMAX;
				if(testBox.Min.Z <= ParentBounds.Center.Z) // ZMIN
					childIXs[childCount++] = 0                            ;
			}
		}

		return childCount;
	}

	/** Returns which child node 'testBox' would fit into.
	 * Returns -1 if box overlaps any planes, and therefore wont fit into a child.
	 * Assumes testBox would fit into this (parent) node.
	 */
	inline INT FindChild(const FOctreeNodeBounds& ParentBounds, const FBox& testBox)
	{
		INT result = 0;

		if(testBox.Min.X > ParentBounds.Center.X)
			result |= CHILDXMAX;
		else if(testBox.Max.X > ParentBounds.Center.X)
			return -1;

		if(testBox.Min.Y > ParentBounds.Center.Y)
			result |= CHILDYMAX;
		else if(testBox.Max.Y > ParentBounds.Center.Y)
			return -1;

		if(testBox.Min.Z > ParentBounds.Center.Z)
			result |= CHILDZMAX;
		else if(testBox.Max.Z > ParentBounds.Center.Z)
			return -1;

		return result;

	}
};

#endif
