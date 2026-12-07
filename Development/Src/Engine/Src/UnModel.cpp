/*=============================================================================
	UnModel.cpp: Unreal model functions
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#if defined(UE3_RETAIL_RECONSTRUCTION)

#include "UnModel.h"

#include "UnArcMemory.h"

#include <stdexcept>
#include <utility>

namespace UE3::Engine
{
namespace
{
using Core::FMemoryReader;

constexpr std::size_t BoundsBytes = 28;
constexpr std::size_t VectorStride = 12;
constexpr std::size_t NodeStride = 64;
constexpr std::size_t SurfaceStride = 56;
constexpr std::size_t VertexStride = 24;
constexpr std::size_t ZoneStride = 24;
constexpr std::size_t LeafHullStride = 4;
constexpr std::size_t LeafStride = 4;
constexpr std::uint8_t PersistentNodeFlags = 0x1f;

FMemoryReader ReadBulk(FMemoryReader& Reader, std::size_t Stride)
{
    if (Reader.Read<std::uint32_t>() != Stride)
        throw std::runtime_error("Unexpected retail model bulk element size");
    FMemoryReader Data(Reader.TakeBytes(Reader.ReadArrayCount(Stride) * Stride), Reader.IsPersistent());
    Data.SetByteSwapping(Reader.ForceByteSwapping());
    return Data;
}

FBspNode ReadNode(FMemoryReader& Reader)
{
    const FBspPlane Plane{{Reader.Read<float>(), Reader.Read<float>(), Reader.Read<float>()}, Reader.Read<float>()};
    const auto iVertPool = Reader.Read<std::int32_t>(), Surface = Reader.Read<std::int32_t>();
    Reader.TakeBytes(0x24 - 0x18);
    const auto Back = Reader.Read<std::int32_t>(), Front = Reader.Read<std::int32_t>();
    const auto iPlane = Reader.Read<std::int32_t>();
    const auto iCollisionBound = Reader.Read<std::int32_t>();
    Reader.Read<std::uint16_t>();
    const auto NumVertices = Reader.Read<std::uint8_t>();
    const auto Flags = static_cast<std::uint8_t>(Reader.Read<std::uint8_t>() & PersistentNodeFlags);
    Reader.TakeBytes(8);
    return {Plane, Back, Front, iCollisionBound, NumVertices, Flags, iVertPool, Surface, iPlane};
}
}

void UModel::Serialize(FMemoryReader& Reader)
{
    Reader.TakeBytes(BoundsBytes);
    ReadBulk(Reader, VectorStride);
    auto PointReader = ReadBulk(Reader, VectorStride);
    auto NodeReader = ReadBulk(Reader, NodeStride);

    // Surface owner reference precedes the individually serialized surface array.
    Reader.Read<std::int32_t>();
    const auto SurfaceData = Reader.TakeBytes(Reader.ReadArrayCount(SurfaceStride) * SurfaceStride);
    auto VertReader = ReadBulk(Reader, VertexStride);
    Reader.Read<std::int32_t>();
    Reader.TakeBytes(Reader.ReadArrayCount(ZoneStride) * ZoneStride);
    Reader.Read<std::int32_t>();
    auto HullReader = ReadBulk(Reader, LeafHullStride);
    ReadBulk(Reader, LeafStride);

    const bool Outside = Reader.Read<std::int32_t>() != 0;
    const bool IsLinked = Reader.Read<std::int32_t>() != 0;

    std::vector<Core::Vector> LoadedPoints;
    LoadedPoints.reserve(PointReader.TotalSize() / VectorStride);
    while (PointReader.Remaining())
        LoadedPoints.push_back({PointReader.Read<float>(), PointReader.Read<float>(), PointReader.Read<float>()});

    std::vector<FVert> LoadedVerts;
    LoadedVerts.reserve(VertReader.TotalSize() / VertexStride);
    while (VertReader.Remaining())
    {
        LoadedVerts.push_back({VertReader.Read<std::int32_t>()});
        VertReader.TakeBytes(VertexStride - sizeof(std::int32_t));
    }

    FMemoryReader SurfReader(SurfaceData, Reader.IsPersistent());
    SurfReader.SetByteSwapping(Reader.ForceByteSwapping());
    std::vector<FBspSurf> LoadedSurfs;
    LoadedSurfs.reserve(SurfaceData.size() / SurfaceStride);
    while (SurfReader.Remaining())
    {
        const auto Material = SurfReader.Read<std::int32_t>();
        SurfReader.TakeBytes(0x20 - sizeof(std::int32_t));
        const FBspPlane Plane{{SurfReader.Read<float>(), SurfReader.Read<float>(), SurfReader.Read<float>()},
            SurfReader.Read<float>()};
        SurfReader.TakeBytes(SurfaceStride - 0x30);
        LoadedSurfs.push_back({Material, Plane});
    }

    std::vector<FBspNode> LoadedNodes;
    LoadedNodes.reserve(NodeReader.TotalSize() / NodeStride);
    while (NodeReader.Remaining())
        LoadedNodes.push_back(ReadNode(NodeReader));

    std::vector<std::uint32_t> LoadedHulls;
    LoadedHulls.reserve(HullReader.TotalSize() / LeafHullStride);
    while (HullReader.Remaining())
        LoadedHulls.push_back(HullReader.Read<std::uint32_t>());

    Points = std::move(LoadedPoints);
    Verts = std::move(LoadedVerts);
    Surfs = std::move(LoadedSurfs);
    Nodes = std::move(LoadedNodes);
    LeafHulls = std::move(LoadedHulls);
    RootOutside = Outside;
    Linked = IsLinked;
}

}

#else

#include "EnginePrivate.h"

static_assert(sizeof(FVector) == 12);
static_assert(sizeof(FBspNode) == 64);
static_assert(sizeof(FVert) == 24);
static_assert(sizeof(FLeaf) == 4);
static_assert(sizeof(FMeshEdge) == 16);
static_assert(sizeof(FModelVertex) == 36);

FArchive& operator<<(FArchive& Ar, FModelVertexBuffer& Buffer)
{
	Buffer.Vertices.BulkSerialize(Ar);
	return Ar;
}

void UModel::SerializeBspSurfaces(FArchive& Ar)
{
	Ar << Bounds;

	Vectors.BulkSerialize(Ar);
	Points.BulkSerialize(Ar);
	Nodes.BulkSerialize(Ar);
	if (Ar.IsLoading())
	{
		for (INT Index = 0; Index < Nodes.Num(); ++Index)
		{
			Nodes(Index).NodeFlags &= ~(NF_IsNew | NF_IsFront | NF_IsBack);
		}
	}
	Ar << Surfs;
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	Verts.BulkSerialize(Ar);
#else
	Verts.BulkSerialize(Ar, FVert::GetSizeForBulkSerialization(Ar));
#endif
	Ar << NumSharedSides << NumZones;
	if (NumZones < 0 || NumZones > ARRAY_COUNT(Zones))
	{
		appErrorf(TEXT("Invalid BSP zone count: %i"), NumZones);
		return;
	}
	for (INT Index = 0; Index < NumZones; ++Index)
	{
		Ar << Zones[Index];
	}
}

void UModel::SerializeBspHulls(FArchive& Ar)
{
	LeafHulls.BulkSerialize(Ar);
	Leaves.BulkSerialize(Ar);
	Ar << RootOutside << Linked;
	PortalNodes.BulkSerialize(Ar);
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	Edges.BulkSerialize(Ar);
#else
	if (Ar.Ver() < VER_REMOVED_SHADOW_VOLUMES)
	{
		TArray<FMeshEdge> LegacyEdges;
		LegacyEdges.BulkSerialize(Ar);
	}

#endif
}

void UModel::Serialize(FArchive& Ar)
{
	Super::Serialize(Ar);
	SerializeBspSurfaces(Ar);
	Ar << Polys;
	SerializeBspHulls(Ar);
	Ar << NumUniqueVertices << VertexBuffer;

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	if(GIsEditor)
	{
		CalculateUniqueVertCount();
	}

	// serialize the lighting guid if it's there
	if (Ar.Ver() < VER_INTEGRATED_LIGHTMASS)
	{
		LightingGuid = appCreateGuid();
	}
	else
	{
		Ar << LightingGuid;
	}

 	if (Ar.Ver() < VER_INTEGRATED_LIGHTMASS)
 	{
		FLightmassPrimitiveSettings TempSettings(EC_NativeConstructor);
		LightmassSettings.AddItem(TempSettings);
 	}
	else
	{
		Ar << LightmassSettings;
	}
#endif
}

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
void UModel::CalculateUniqueVertCount()
{
	NumUniqueVertices = Points.Num();

	if(NumUniqueVertices == 0 && Polys != NULL)
	{
		TArray<FVector> UniquePoints;

		for(INT PolyIndex(0); PolyIndex < Polys->Element.Num(); ++PolyIndex)
		{
			for(INT VertIndex(0); VertIndex < Polys->Element(PolyIndex).Vertices.Num(); ++VertIndex)
			{
				UBOOL bAlreadyAdded(FALSE);
				for(INT UniqueIndex(0); UniqueIndex < UniquePoints.Num(); ++UniqueIndex)
				{
					if(Polys->Element(PolyIndex).Vertices(VertIndex) == UniquePoints(UniqueIndex))
					{
						bAlreadyAdded = TRUE;
						break;
					}
				}

				if(!bAlreadyAdded)
				{
					UniquePoints.Push(Polys->Element(PolyIndex).Vertices(VertIndex));
				}
			}
		}

		NumUniqueVertices = UniquePoints.Num();
	}
}
#endif

#endif
