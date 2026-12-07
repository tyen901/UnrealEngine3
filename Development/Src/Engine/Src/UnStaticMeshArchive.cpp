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

#if PLATFORM_32BITS
static_assert(sizeof(FStaticMeshLODElement) == 0x0c, "Retail static mesh editor element");
static_assert(sizeof(FStaticMeshLODInfo) == 0x0c, "Retail static mesh editor LOD info");
static_assert(sizeof(UStaticMesh) == 0xf8, "Retail StaticMesh allocation size");
static_assert(offsetof(UStaticMesh, LODModels) == 0x3c, "Retail StaticMesh render LODs");
static_assert(offsetof(UStaticMesh, LODInfo) == 0x48, "Retail StaticMesh property LODs");
static_assert(offsetof(UStaticMesh, LODMaxRange) == 0x58, "Retail StaticMesh maximum LOD range");
static_assert(offsetof(UStaticMesh, ThumbnailAngle) == 0x5c, "Retail StaticMesh thumbnail angle");
static_assert(offsetof(UStaticMesh, ThumbnailDistance) == 0x68, "Retail StaticMesh thumbnail distance");
static_assert(offsetof(UStaticMesh, LightMapResolution) == 0x6c, "Retail StaticMesh light map resolution");
static_assert(offsetof(UStaticMesh, LightMapCoordinateIndex) == 0x70, "Retail StaticMesh light map UV");
static_assert(offsetof(UStaticMesh, kDOPTree) == 0x74, "Retail StaticMesh collision tree");
static_assert(offsetof(UStaticMesh, BodySetup) == 0x8c, "Retail StaticMesh body setup");
static_assert(offsetof(UStaticMesh, Bounds) == 0x90, "Retail StaticMesh bounds");
static_assert(offsetof(UStaticMesh, PhysMesh) == 0xac, "Retail StaticMesh cached triangle meshes");
static_assert(offsetof(UStaticMesh, PhysMeshScale3D) == 0xb8, "Retail StaticMesh cached triangle scales");
static_assert(offsetof(UStaticMesh, UseSimpleLineCollision) == 0xc4, "Retail StaticMesh property start");
static_assert(offsetof(UStaticMesh, bNeedsCPUAccess) == 0xd8, "Retail StaticMesh CPU access property");
static_assert(offsetof(UStaticMesh, bDeferredProcessing) == 0xdc, "Retail StaticMesh deferred resource property");
static_assert(offsetof(UStaticMesh, InternalVersion) == 0xe0, "Retail StaticMesh internal archive version");
static_assert(offsetof(UStaticMesh, CachedStreamingTextureFactors) == 0xe4, "Retail StaticMesh streaming UV factors");
static_assert(offsetof(UStaticMesh, ReleaseResourcesFence) == 0xf0, "Retail StaticMesh release fence");
static_assert(offsetof(UStaticMesh, ElementToIgnoreForTexFactor) == 0xf4, "Retail StaticMesh excluded texture-factor element");
static_assert(sizeof(UStaticMesh::kDOPTreeType) == 0x18, "Retail static mesh kDOP arrays");
static_assert(sizeof(UStaticMesh::kDOPTreeType::NodeType) == 0x20, "Retail static mesh kDOP node");
static_assert(sizeof(FkDOPCollisionTriangle<WORD>) == 0x08, "Retail static mesh kDOP triangle");
#endif

static UBOOL HasStaticMeshFragments(const FArchive& Ar)
{
	return Ar.Ver() >= VER_STATICMESH_FRAGMENTINDEX && Ar.Ver() != VER_RETAIL_STATICMESH_WITHOUT_FRAGMENTS;
}
#endif

void UStaticMesh::Serialize(FArchive& Ar)
{
	Super::Serialize(Ar);
	Ar << Bounds << BodySetup;
#if UE3_RETAIL_TD
	Ar << kDOPTree;
#else
	if (!Ar.IsLoading() || Ar.Ver() >= VER_COMPACTKDOPSTATICMESH)
	{
		Ar << kDOPTree;
	}
	else
	{
		LegacykDOPTree = new LegacykDOPTreeType();
		Ar << *LegacykDOPTree;
	}
#endif

	if (Ar.IsLoading())
	{
		Ar << InternalVersion;
	}
	else if (Ar.IsSaving())
	{
		InternalVersion = STATICMESH_VERSION;
		Ar << InternalVersion;
	}

#if UE3_RETAIL_TD
	LODModels.Serialize(Ar, this);
	Ar << LODInfo << ThumbnailAngle << ThumbnailDistance;

	if (Ar.IsCountingMemory())
	{
		Ar << LODMaxRange << PhysMeshScale3D;
	}
	if (Ar.IsLoading() && GIsClient && !GIsEditor && !GIsUCC)
	{
		StripData(UE3::EPlatformType(UE3::PLATFORM_Xbox360 | UE3::PLATFORM_PS3), TRUE);
	}
#else
	// NOTE: The following can be removed after we resave everything and deprecate backwards compatibility
	const INT STATICMESH_VERSION_CONTENT_TAGS = 17;	// Content tags were introduced in SM version 17
	if( InternalVersion >= STATICMESH_VERSION_CONTENT_TAGS &&
		Ar.Ver() < VER_REMOVED_LEGACY_CONTENT_TAGS )
	{
		TArray<FName> IgnoredLegacyContentTags;
		Ar << IgnoredLegacyContentTags;
	}

	if ( Ar.Ver() >= VER_STATIC_MESH_SOURCE_DATA_COPY )
	{
		Ar << SourceData;
		if ( Ar.Ver() >= VER_STORE_MESH_OPTIMIZATION_SETTINGS )
		{
			Ar << OptimizationSettings;
		}
		else if ( Ar.IsLoading() )
		{
			TArray<FLOAT> MaxDeviations;
			Ar << MaxDeviations;
			for ( INT LODIndex = 0; LODIndex < MaxDeviations.Num(); ++LODIndex )
			{
				check( OptimizationSettings.Num() == LODIndex );
				FStaticMeshOptimizationSettings Settings;
				const FLOAT MaxDeviation = MaxDeviations( LODIndex );
				Settings.MaxDeviationPercentage = MaxDeviation / Bounds.SphereRadius;
				OptimizationSettings.AddItem( Settings );
			}
		}
		Ar << bHasBeenSimplified;
	}
	else
	{
		check( Ar.IsLoading() );
		OptimizationSettings.Empty();
		bHasBeenSimplified = FALSE;
	}

	if (Ar.Ver() >= VER_TAG_MESH_PROXIES)
	{
		Ar << bIsMeshProxy;
	}
	else
	{
		check(Ar.IsLoading());
		bIsMeshProxy = FALSE;
	}

	LODModels.Serialize( Ar, this );
	
	Ar << LODInfo;
	
	Ar << ThumbnailAngle;

	Ar << ThumbnailDistance;
	
	if( Ar.IsCountingMemory() )
	{
#if UE3_GENERIC_EDITOR
		EditorCollisionMeshes.CountBytes(Ar);
#else
		Ar << PhysMeshScale3D;
#endif

		// Include collision as part of memory used
		if ( BodySetup )
		{
			BodySetup->Serialize( Ar );
		}

		//TODO: Count these members when calculating memory used
		//Ar << kDOPTreeType;
		//Ar << PhysMesh;
		//Ar << ReleaseResourcesFence;
	}

	if( !Ar.IsLoading() || Ar.Ver() >= VER_STATICMESH_VERSION_18 )
	{
		Ar << HighResSourceMeshName;
		Ar << HighResSourceMeshCRC;
	}

	// serialize the lighting guid if it's there
	if (Ar.Ver() < VER_INTEGRATED_LIGHTMASS)
	{
		SetLightingGuid();
	}
	else
	{
		Ar << LightingGuid;
	}

	// Serialize the vertex position version number if it's there
	if ( Ar.Ver() >= VER_PRESERVE_SMC_VERT_COLORS )
	{
		Ar << VertexPositionVersionNumber;
	}
	else
	{
		VertexPositionVersionNumber = 0;
	}

	if ( Ar.Ver() >= VER_DYNAMICTEXTUREINSTANCES )
	{
		Ar << CachedStreamingTextureFactors;
	}
	
	if( Ar.Ver() >= VER_KEEP_STATIC_MESH_DEGENERATES )
	{
		Ar << bRemoveDegenerates;
	}
	else
	{
		bRemoveDegenerates = TRUE;
	}

	if( Ar.Ver() >= VER_INSTANCED_STATIC_MESH_PER_LOD_STATIC_LIGHTING )
	{
		Ar << bPerLODStaticLightingForInstancing;
		Ar << ConsolePreallocateInstanceCount;
	}
	else
	{
		bPerLODStaticLightingForInstancing = FALSE;
		ConsolePreallocateInstanceCount = 0;
}
#endif
}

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

#if UE3_RETAIL_TD
static UBOOL RestoreRetailRawTriangles(FStaticMeshRenderData& LOD)
{
	const INT IndexCount = LOD.IndexBuffer.Indices.Num();
	const INT TriangleCount = IndexCount / 3;
	const UINT UVCount = LOD.VertexBuffer.GetNumTexCoords();
	if (IndexCount % 3 || TriangleCount > MAXINT / INT(sizeof(FStaticMeshTriangle)) ||
		(IndexCount && (!UVCount || UVCount > MAX_TEXCOORDS ||
		 LOD.VertexBuffer.GetNumVertices() < LOD.NumVertices || LOD.PositionVertexBuffer.GetNumVertices() < LOD.NumVertices)))
	{
		return FALSE;
	}

	struct FTriangleOwner
	{
		INT Section; // one-based to detect overlapping or missing ranges
		INT Fragment;
	};
	TArray<FTriangleOwner> Owners;
	Owners.AddZeroed(TriangleCount);

	for (INT Section = 0; Section < LOD.Elements.Num(); ++Section)
	{
		const FStaticMeshElement& Element = LOD.Elements(Section);
		if (!Element.NumTriangles && !Element.Fragments.Num())
		{
			continue;
		}
		if (Element.FirstIndex > UINT(IndexCount) || Element.FirstIndex % 3 ||
			Element.NumTriangles > (UINT(IndexCount) - Element.FirstIndex) / 3)
		{
			return FALSE;
		}
		const INT First = Element.FirstIndex / 3;
		const INT End = First + INT(Element.NumTriangles);
		for (INT Triangle = First; Triangle < End; ++Triangle)
		{
			if (Owners(Triangle).Section)
			{
				return FALSE;
			}
			Owners(Triangle).Section = Section + 1;
			Owners(Triangle).Fragment = Element.Fragments.Num() ? 0 : 1;
		}
		for (INT Fragment = 0; Fragment < Element.Fragments.Num(); ++Fragment)
		{
			const FFragmentRange& Range = Element.Fragments(Fragment);
			if (!Range.NumPrimitives)
			{
				continue;
			}
			if (Range.NumPrimitives < 0 || Range.BaseIndex < INT(Element.FirstIndex) || Range.BaseIndex % 3)
			{
				return FALSE;
			}
			const INT FragmentFirst = Range.BaseIndex / 3;
			if (FragmentFirst > End || Range.NumPrimitives > End - FragmentFirst)
			{
				return FALSE;
			}
			for (INT Triangle = FragmentFirst; Triangle < FragmentFirst + Range.NumPrimitives; ++Triangle)
			{
				if (Owners(Triangle).Fragment)
				{
					return FALSE;
				}
				Owners(Triangle).Fragment = Fragment + 1;
			}
		}
	}
	for (INT Triangle = 0; Triangle < TriangleCount; ++Triangle)
	{
		if (!Owners(Triangle).Section || !Owners(Triangle).Fragment)
		{
			return FALSE;
		}
		for (INT Corner = 0; Corner < 3; ++Corner)
		{
			if (LOD.IndexBuffer.Indices(Triangle * 3 + Corner) >= LOD.NumVertices)
			{
				return FALSE;
			}
		}
	}

	if (!TriangleCount)
	{
		return TRUE;
	}
	LOD.RawTriangles.RemoveBulkData();
	LOD.RawTriangles.ClearBulkDataFlags(BULKDATA_Unused | BULKDATA_SingleUse | BULKDATA_StoreInSeparateFile | BULKDATA_StoreOnlyPayload);
	LOD.RawTriangles.Lock(LOCK_READ_WRITE);
	FStaticMeshTriangle* Triangles = (FStaticMeshTriangle*)LOD.RawTriangles.Realloc(TriangleCount);
	appMemzero(Triangles, LOD.RawTriangles.GetBulkDataSize());

	// Retail raw triangles cannot store a packed tangent basis or recover the artist's
	// smoothing groups. Keep the loaded draw data, and hence tangents and vertex order,
	// unchanged for the first authoring save rather than rebuilding from these triangles.
	for (INT TriangleIndex = 0; TriangleIndex < TriangleCount; ++TriangleIndex)
	{
		FStaticMeshTriangle& Triangle = Triangles[TriangleIndex];
		Triangle.MaterialIndex = Owners(TriangleIndex).Section - 1;
		Triangle.FragmentIndex = Owners(TriangleIndex).Fragment - 1;
		Triangle.NumUVs = INT(UVCount);
		for (INT Corner = 0; Corner < 3; ++Corner)
		{
			const UINT Vertex = LOD.IndexBuffer.Indices(TriangleIndex * 3 + Corner);
			Triangle.Vertices[Corner] = LOD.PositionVertexBuffer.VertexPosition(Vertex);
			Triangle.Colors[Corner] = LOD.VertexBuffer.VertexColor(Vertex);
			for (UINT UV = 0; UV < UVCount; ++UV)
			{
				Triangle.UVs[Corner][UV] = LOD.VertexBuffer.GetVertexUV(Vertex, UV);
			}
		}
	}
	LOD.RawTriangles.Unlock();
	return TRUE;
}

UBOOL UE3::RetailEditor::HydrateRetailStaticMesh(UStaticMesh& Mesh)
{
	for (INT LODIndex = 0; LODIndex < Mesh.LODModels.Num(); ++LODIndex)
	{
		FStaticMeshRenderData& LOD = Mesh.LODModels(LODIndex);
		if (LOD.RawTriangles.GetElementCount() && LOD.RawTriangles.IsAvailableForUse())
		{
			if (LOD.RawTriangles.IsStoredInSeparateFile() && !LOD.RawTriangles.IsBulkDataLoaded())
			{
				warnf(NAME_Error, TEXT("Unavailable retail static mesh source: %s LOD %d"), *Mesh.GetPathName(), LODIndex);
				return FALSE;
			}
			LOD.RawTriangles.ClearBulkDataFlags(BULKDATA_SingleUse | BULKDATA_StoreInSeparateFile | BULKDATA_StoreOnlyPayload);
			LOD.RawTriangles.ForceBulkDataResident();
		}
		else if (!RestoreRetailRawTriangles(LOD))
		{
			warnf(NAME_Error, TEXT("Invalid retail static mesh geometry: %s LOD %d"), *Mesh.GetPathName(), LODIndex);
			return FALSE;
		}
	}

	// The editor's section settings mirror the cooked sections, not the material
	// override indices. Do not trigger a collision rebuild when first opening them.
	Mesh.LODInfo.Empty(Mesh.LODModels.Num());
	for (INT LODIndex = 0; LODIndex < Mesh.LODModels.Num(); ++LODIndex)
	{
		FStaticMeshRenderData& LOD = Mesh.LODModels(LODIndex);
		FStaticMeshLODInfo& Info = *new(Mesh.LODInfo) FStaticMeshLODInfo();
		Info.Elements.AddZeroed(LOD.Elements.Num());
		for (INT Section = 0; Section < LOD.Elements.Num(); ++Section)
		{
			FStaticMeshElement& Element = LOD.Elements(Section);
			FStaticMeshLODElement& Settings = Info.Elements(Section);
			Settings.Material = Element.Material;
			Settings.bEnableShadowCasting = Element.bEnableShadowCasting;
			Settings.bEnableCollision = Element.EnableCollision != FALSE;
			Element.OldEnableCollision = Element.EnableCollision;
		}
	}
	return TRUE;
}
#endif

INT FStaticMeshRenderData::GetTriangleCount() const
{
	INT NumTriangles = 0;
	for(INT ElementIndex = 0;ElementIndex < Elements.Num();ElementIndex++)
	{
		NumTriangles += Elements(ElementIndex).NumTriangles;
	}
	return NumTriangles;
}
