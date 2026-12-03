/*=============================================================================
	UnStaticMeshArchive.cpp: Static mesh source archives.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"

#if UE3_RETAIL_TD
static_assert(sizeof(FStaticMeshTriangle) == 0x100, "Retail raw triangle stride");
static_assert(offsetof(FStaticMeshTriangle, FragmentIndex) == 0xf4, "Retail raw triangle fragment index");
#if PLATFORM_32BITS
static_assert(sizeof(FStaticMeshElement) == 0x3c, "Retail static mesh section stride");
static_assert(offsetof(FStaticMeshElement, Fragments) == 0x30, "Retail static mesh section fragments");
#endif

static UBOOL HasStaticMeshFragments(const FArchive& Ar)
{
	return Ar.Ver() >= VER_STATICMESH_FRAGMENTINDEX && Ar.Ver() != VER_RETAIL_STATICMESH_WITHOUT_FRAGMENTS;
}
#endif

/*-----------------------------------------------------------------------------
	FStaticMeshTriangleBulkData (FStaticMeshTriangle version of bulk data)
-----------------------------------------------------------------------------*/

/**
 * Returns size in bytes of single element.
 *
 * @return Size in bytes of single element
 */
INT FStaticMeshTriangleBulkData::GetElementSize() const
{
	return sizeof(FStaticMeshTriangle);
}

/**
 * Serializes an element at a time allowing and dealing with endian conversion and backward compatiblity.
 *
 * @warning BulkSerialize: FStaticMeshTriangle is serialized as memory dump
 * See TArray::BulkSerialize for detailed description of implied limitations.
 *
 * @param Ar			Archive to serialize with
 * @param Data			Base pointer to data
 * @param ElementIndex	Element index to serialize
 */
void FStaticMeshTriangleBulkData::SerializeElement( FArchive& Ar, void* Data, INT ElementIndex )
{
	FStaticMeshTriangle& StaticMeshTriangle = *((FStaticMeshTriangle*)Data + ElementIndex);
	Ar << StaticMeshTriangle.Vertices[0];
	Ar << StaticMeshTriangle.Vertices[1];
	Ar << StaticMeshTriangle.Vertices[2];

	for( INT VertexIndex=0; VertexIndex<3; VertexIndex++ )
	{
		for( INT UVIndex=0; UVIndex<8; UVIndex++ )
		{
			Ar << StaticMeshTriangle.UVs[VertexIndex][UVIndex];
		}
	}

	Ar << StaticMeshTriangle.Colors[0];
	Ar << StaticMeshTriangle.Colors[1];
	Ar << StaticMeshTriangle.Colors[2];
	Ar << StaticMeshTriangle.MaterialIndex;
#if UE3_RETAIL_TD
	if (!HasStaticMeshFragments(Ar))
#else
	if (Ar.Ver() < VER_STATICMESH_FRAGMENTINDEX)
#endif
	{
		StaticMeshTriangle.FragmentIndex = 0;
	}
	else
	{
		Ar << StaticMeshTriangle.FragmentIndex;
	}
	Ar << StaticMeshTriangle.SmoothingMask;
	Ar << StaticMeshTriangle.NumUVs;

#if !UE3_RETAIL_TD
	if(Ar.Ver() >= VER_STATIC_MESH_EXPLICIT_NORMALS)
	{
		// Serialization fixed up with this package version. bExplicitNormals needs to be serialized last.
		if (Ar.Ver() < VER_STATIC_MESH_SOURCE_DATA_COPY)
		{
			Ar << StaticMeshTriangle.bExplicitNormals;
		}
	}
	else
	{
		StaticMeshTriangle.bExplicitNormals = FALSE;
	}

	if(Ar.Ver() >= VER_OVERRIDETANGENTBASIS)
	{
		Ar << StaticMeshTriangle.TangentX[0];
		Ar << StaticMeshTriangle.TangentX[1];
		Ar << StaticMeshTriangle.TangentX[2];
		Ar << StaticMeshTriangle.TangentY[0];
		Ar << StaticMeshTriangle.TangentY[1];
		Ar << StaticMeshTriangle.TangentY[2];
		Ar << StaticMeshTriangle.TangentZ[0];
		Ar << StaticMeshTriangle.TangentZ[1];
		Ar << StaticMeshTriangle.TangentZ[2];

		Ar << StaticMeshTriangle.bOverrideTangentBasis;
	}
	else if(Ar.IsLoading())
	{
		for(INT VertexIndex = 0;VertexIndex < 3;VertexIndex++)
		{
			StaticMeshTriangle.TangentX[VertexIndex] = FVector(0,0,0);
			StaticMeshTriangle.TangentY[VertexIndex] = FVector(0,0,0);
			StaticMeshTriangle.TangentZ[VertexIndex] = FVector(0,0,0);
		}

		if(Ar.Ver() >= VER_STATICMESH_EXTERNAL_VERTEX_NORMALS)
		{
			Ar << StaticMeshTriangle.TangentZ[0];
			Ar << StaticMeshTriangle.TangentZ[1];
			Ar << StaticMeshTriangle.TangentZ[2];

			Ar << StaticMeshTriangle.bOverrideTangentBasis;
		}
		else
		{
			StaticMeshTriangle.bOverrideTangentBasis = FALSE;
		}
	}

	// Serialization fixed up with this package version. bExplicitNormals needs to be serialized last.
	if (Ar.Ver() >= VER_STATIC_MESH_SOURCE_DATA_COPY)
	{
		Ar << StaticMeshTriangle.bExplicitNormals;
	}
#endif
}

/**
 * Returns whether single element serialization is required given an archive. This e.g.
 * can be the case if the serialization for an element changes and the single element
 * serialization code handles backward compatibility.
 */
UBOOL FStaticMeshTriangleBulkData::RequiresSingleElementSerialization( FArchive& Ar )
{
#if UE3_RETAIL_TD
	return !HasStaticMeshFragments(Ar);
#else
	return Ar.Ver() < VER_STATIC_MESH_SOURCE_DATA_COPY;
#endif
}

FArchive& operator<<(FArchive& Ar,FStaticMeshElement& E)
{
	Ar	<< E.Material
		<< E.EnableCollision
		<< E.OldEnableCollision
		<< E.bEnableShadowCasting
		<< E.FirstIndex
		<< E.NumTriangles
		<< E.MinVertexIndex
		<< E.MaxVertexIndex
		<< E.MaterialIndex;

#if UE3_RETAIL_TD
	if (HasStaticMeshFragments(Ar))
#else
	if (Ar.Ver() >= VER_STATICMESH_FRAGMENTINDEX)
#endif
	{
		Ar << E.Fragments;
	}

#if !UE3_RETAIL_TD
	if (Ar.Ver() >= VER_ADDED_PLATFORMMESHDATA)
	{
		if (Ar.IsLoading())
		{
			// Load a flag to indicate whether the platform-specific data should be allocated.
			BYTE LoadPlatformData = 0;
			Ar << LoadPlatformData;
			if (LoadPlatformData)
			{
				// this should only exist in cooked packages, since the cooker creates the mesh data object
				FPS3StaticMeshData *PlatformMeshData = new FPS3StaticMeshData;
				Ar << *PlatformMeshData;
				E.PlatformData = PlatformMeshData;
			}
		}
		else
		{
			BYTE LoadPlatformData = (E.PlatformData != NULL);
			Ar << LoadPlatformData;
			if (LoadPlatformData)
			{
				FPS3StaticMeshData *PlatformMeshData = (FPS3StaticMeshData*)E.PlatformData;
				Ar << *PlatformMeshData;
			}
		}
	}

#endif

	return Ar;
}

void FStaticMeshRenderData::SerializeSource(FArchive& Ar, UObject* Owner)
{
	RawTriangles.Serialize(Ar, Owner);
	Ar << Elements;
}

INT FStaticMeshRenderData::GetTriangleCount() const
{
	INT NumTriangles = 0;
	for(INT ElementIndex = 0;ElementIndex < Elements.Num();ElementIndex++)
	{
		NumTriangles += Elements(ElementIndex).NumTriangles;
	}
	return NumTriangles;
}
