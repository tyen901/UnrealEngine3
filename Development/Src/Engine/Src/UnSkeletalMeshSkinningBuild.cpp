/*=============================================================================
	UnSkeletalMeshSkinningBuild.cpp: Authoring the mesh LOD skinning streams.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "UnMeshBuild.h"

#if WITH_EDITOR && WITH_D3D11_TESSELLATION
#include "TessellationRendering.h"
#endif

/**
 * Creates a new index buffer
 */
void FMultiSizeIndexContainer::CreateIndexBuffer(BYTE DataTypeSize)
{
	check( IndexBuffer == NULL );

	this->DataTypeSize = DataTypeSize;

	if (DataTypeSize == sizeof(WORD))
	{
		IndexBuffer = new FRawStaticIndexBuffer16or32<WORD>(NeedsCPUAccess);
	}
	else
	{
#if !DISALLOW_32BIT_INDICES
		IndexBuffer = new FRawStaticIndexBuffer16or32<DWORD>(NeedsCPUAccess);
#else
		appErrorf( TEXT("When DISALLOW_32BIT_INDICES is defined, 32 bit indices should not be used") );
#endif
	}
}

/**
* Calculate max # of bone influences used by this skel mesh chunk
*/
void FSkelMeshChunk::CalcMaxBoneInfluences()
{
	// if we only have rigid verts then there is only one bone
	MaxBoneInfluences = 1;
	// iterate over all the soft vertices for this chunk and find max # of bones used
	for( INT VertIdx=0; VertIdx < SoftVertices.Num(); VertIdx++ )
	{
		FSoftSkinVertex& SoftVert = SoftVertices(VertIdx);

		// calc # of bones used by this soft skinned vertex
		INT BonesUsed=0;
		for( INT InfluenceIdx=0; InfluenceIdx < MAX_INFLUENCES; InfluenceIdx++ )
		{
			if( SoftVert.InfluenceWeights[InfluenceIdx] > 0 )
			{
				BonesUsed++;
			}
		}
		// reorder bones so that there aren't any unused influence entries within the [0,BonesUsed] range
		for( INT InfluenceIdx=0; InfluenceIdx < BonesUsed; InfluenceIdx++ )
		{
			if( SoftVert.InfluenceWeights[InfluenceIdx] == 0 )
			{
                for( INT ExchangeIdx=InfluenceIdx+1; ExchangeIdx < MAX_INFLUENCES; ExchangeIdx++ )
				{
                    if( SoftVert.InfluenceWeights[ExchangeIdx] != 0 )
					{
						Exchange(SoftVert.InfluenceWeights[InfluenceIdx],SoftVert.InfluenceWeights[ExchangeIdx]);
						Exchange(SoftVert.InfluenceBones[InfluenceIdx],SoftVert.InfluenceBones[ExchangeIdx]);
						break;
					}
				}
			}
		}

		// maintain max bones used
		MaxBoneInfluences = Max(MaxBoneInfluences,BonesUsed);
	}
}

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
namespace
{
UBOOL BindRetailWedges(const TArray<FVertInfluence>& Influences, const TArray<FMeshWedge>& Wedges,
	const TArray<FMeshFace>& Faces, INT PointCount, INT BoneCount, INT MaterialCount,
	TArray<INT>& WedgeInfluenceIndices)
{
	if (!Faces.Num() || PointCount > MAXWORD + 1 || BoneCount > MAXBYTE + 1)
	{
		return FALSE;
	}
	TArray<INT> FirstInfluence;
	FirstInfluence.Init(INDEX_NONE, PointCount);
	INT LastPoint = INDEX_NONE;
	for (INT Index = 0; Index < Influences.Num(); ++Index)
	{
		const FVertInfluence& Influence = Influences(Index);
		if (Influence.VertIndex >= static_cast<DWORD>(PointCount) || Influence.BoneIndex >= BoneCount ||
			!appIsFinite(Influence.Weight) || Influence.Weight <= 0.0f || Influence.Weight > 1.0f)
		{
			return FALSE;
		}
		const INT Point = static_cast<INT>(Influence.VertIndex);
		if (Point < LastPoint)
		{
			return FALSE;
		}
		if (Point != LastPoint)
		{
			FirstInfluence(Point) = Index;
			LastPoint = Point;
		}
	}
	WedgeInfluenceIndices.Reserve(Wedges.Num());
	for (INT Index = 0; Index < Wedges.Num(); ++Index)
	{
		const DWORD Point = Wedges(Index).iVertex;
		if (Point >= static_cast<DWORD>(PointCount) || FirstInfluence(Point) == INDEX_NONE)
		{
			return FALSE;
		}
		WedgeInfluenceIndices.AddItem(FirstInfluence(Point));
	}
	for (INT Index = 0; Index < Faces.Num(); ++Index)
	{
		const FMeshFace& Face = Faces(Index);
		if (Face.MeshMaterialIndex >= MaterialCount ||
			Face.iWedge[0] >= static_cast<DWORD>(Wedges.Num()) ||
			Face.iWedge[1] >= static_cast<DWORD>(Wedges.Num()) ||
			Face.iWedge[2] >= static_cast<DWORD>(Wedges.Num()))
		{
			return FALSE;
		}
	}
	return TRUE;
}

void BuildSkeletalShadowTopology(FStaticLODModel& LOD)
{
	TArray<FSoftSkinVertex> Vertices;
	LOD.GetVertices(Vertices);
	FSkeletalMeshEdgeBuilder EdgeBuilder(LOD.ShadowIndices, Vertices, LOD.Edges);
	EdgeBuilder.FindEdges();

	// A triangle belongs to the double-sided set if an exposed edge can reach it.
	TArray<BYTE>& DoubleSided = LOD.ShadowTriangleDoubleSided;
	DoubleSided.Empty(LOD.ShadowIndices.Num() / 3);
	DoubleSided.AddZeroed(LOD.ShadowIndices.Num() / 3);
	UBOOL bChanged;
	do
	{
		bChanged = FALSE;
		for (INT Index = 0; Index < LOD.Edges.Num(); ++Index)
		{
			const FMeshEdge& Edge = LOD.Edges(Index);
			const INT A = Edge.Faces[0];
			const INT B = Edge.Faces[1];
			if (!DoubleSided(A) && (B == INDEX_NONE || DoubleSided(B)))
			{
				DoubleSided(A) = TRUE;
				bChanged = TRUE;
			}
			else if (B != INDEX_NONE && DoubleSided(A) && !DoubleSided(B))
			{
				DoubleSided(B) = TRUE;
				bChanged = TRUE;
			}
		}
	} while (bChanged);
}
}
#endif

//
//	SkeletalMesh_UVsEqual
//

static inline UBOOL SkeletalMesh_UVsEqual(const FMeshWedge& V1, const FMeshWedge& V2, const INT UVIndex = 0)
{
	const FVector2D& UV1 = V1.UVs[UVIndex];
	const FVector2D& UV2 = V2.UVs[UVIndex];

	if(Abs(UV1.X - UV2.X) > (1.0f / 1024.0f))
		return 0;

	if(Abs(UV1.Y - UV2.Y) > (1.0f / 1024.0f))
		return 0;

	return 1;
}

/** soft skin vertex with extra data about its source origins */
struct FSkinVertexMeta
{
	FSoftSkinVertex Vertex;
	/** optional set of influences */
	FVertexInfluence ExtraInfluence;
	DWORD PointWedgeIdx;
};

//
//	AddSkinVertex
//

static INT AddSkinVertex(TArray<FSkinVertexMeta>& Vertices,FSkinVertexMeta& VertexMeta )
{
	FSoftSkinVertex& Vertex = VertexMeta.Vertex;
	FVertexInfluence& ExtraInfluence = VertexMeta.ExtraInfluence;

	for(UINT VertexIndex = 0;VertexIndex < (UINT)Vertices.Num();VertexIndex++)
	{
		FSkinVertexMeta&	OtherVertexMeta = Vertices(VertexIndex);
		FSoftSkinVertex&	OtherVertex = OtherVertexMeta.Vertex;

		if(!PointsEqual(OtherVertex.Position,Vertex.Position))
			continue;

		UBOOL bUVsEqual = TRUE;
		for( INT UVIdx = 0; UVIdx < MAX_TEXCOORDS; ++UVIdx )
		{
			if(Abs(Vertex.UVs[UVIdx].X - OtherVertex.UVs[UVIdx].X) > (1.0f / 1024.0f))
			{
				bUVsEqual = FALSE;
			};

			if(Abs(Vertex.UVs[UVIdx].Y - OtherVertex.UVs[UVIdx].Y) > (1.0f / 1024.0f))
			{
				bUVsEqual = FALSE;
			}
		}

		if( !bUVsEqual )
			continue;

		if(!NormalsEqual( OtherVertex.TangentX, Vertex.TangentX))
			continue;

		if(!NormalsEqual(OtherVertex.TangentY, Vertex.TangentY))
			continue;

		if(!NormalsEqual(OtherVertex.TangentZ, Vertex.TangentZ))
			continue;

		UBOOL	InfluencesMatch = 1;
		for(UINT InfluenceIndex = 0;InfluenceIndex < MAX_INFLUENCES;InfluenceIndex++)
		{
			if( Vertex.InfluenceBones[InfluenceIndex] != OtherVertex.InfluenceBones[InfluenceIndex] ||
				Vertex.InfluenceWeights[InfluenceIndex] != OtherVertex.InfluenceWeights[InfluenceIndex])
			{
				InfluencesMatch = 0;
				break;
			}
		}
		if(!InfluencesMatch)
			continue;

		// also check the extra influences since we don't want to weld vertices which may later be swapped to
		// use an alternate set of weights
		const FVertexInfluence&	OtherVertexExtraInfluence = OtherVertexMeta.ExtraInfluence;
		for(UINT InfluenceIndex = 0;InfluenceIndex < MAX_INFLUENCES;InfluenceIndex++)
		{
			if( ExtraInfluence.Bones.InfluenceBones[InfluenceIndex] != OtherVertexExtraInfluence.Bones.InfluenceBones[InfluenceIndex] ||
				ExtraInfluence.Weights.InfluenceWeights[InfluenceIndex] != OtherVertexExtraInfluence.Weights.InfluenceWeights[InfluenceIndex])
			{
				InfluencesMatch = 0;
				break;
			}
		}
		if(!InfluencesMatch)
			continue;

		return VertexIndex;
	}

	return Vertices.AddItem(VertexMeta);
}

// this is used for a sub-quadratic routine to find "equal" verts
struct FSkeletalMeshVertIndexAndZ
{
	INT Index;
	FLOAT Z;
};

// Sorting function for vertex Z/index pairs
IMPLEMENT_COMPARE_CONSTREF( FSkeletalMeshVertIndexAndZ, CreateSkinningStreamsFast, { if (A.Z < B.Z) return -1; if (A.Z > B.Z) return 1; return 0; } )
// Sorting function for ordering sections by material id usage (ascending order)
IMPLEMENT_COMPARE_CONSTREF( FSkelMeshSection, SortSectionsByMaterialId, { return A.MaterialIndex != B.MaterialIndex ? A.MaterialIndex - B.MaterialIndex : A.ChunkIndex - B.ChunkIndex; })
// Sorting function for ordering bones (ascending order)
IMPLEMENT_COMPARE_CONSTREF( BYTE, SortBones, { return A - B; })

// Sorting function for reference pose bones by the number of chunks they influence
class ChunkBoneMapCompare
{
public:
	static INT Compare(const TArray<INT>& BoneChunksA, const TArray<INT>& BoneChunksB)
	{
		INT BoneDiff = BoneChunksB.Num() - BoneChunksA.Num();
		if (BoneDiff == 0)
		{
		   return BoneChunksB(0) - BoneChunksA(0);
		}
		else
		{
		   return BoneDiff;
		}
	}
};

/**
* Create all render specific (but serializable) data like e.g. the 'compiled' rendering stream,
* mesh sections and index buffer.
*
* @todo: currently only handles LOD level 0.
*/
UBOOL USkeletalMesh::CreateSkinningStreams(
	const TArray<FVertInfluence>& Influences,
	const TArray<FMeshWedge>& Wedges,
	const TArray<FMeshFace>& Faces,
	const TArray<FVector>& Points
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	,const FSkelMeshExtraInfluenceImportData* ExtraInfluenceData
#endif
	)
{
#if !CONSOLE
	UBOOL bHasMissingBoneSlots = FALSE;
	UBOOL bHasBadChunkBoneMapping = FALSE;
	UBOOL bHasMissingBoneMapping = FALSE;
	UBOOL bTooManyVerts = FALSE;
	check( LODModels.Num() );
	FStaticLODModel& LODModel = LODModels(0);
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	const FSkelMeshExtraInfluenceImportData* const ExtraInfluenceData = NULL;
	TArray<INT> WedgeInfluenceIndices;
	if (!BindRetailWedges(Influences, Wedges, Faces, Points.Num(), RefSkeleton.Num(), Materials.Num(), WedgeInfluenceIndices))
	{
		return FALSE;
	}
#endif

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	if( ExtraInfluenceData != NULL )
	{
		// Validate some assumptions about the extra influence data
		FString ExtraErrorInfo;
		UBOOL bIsDataValid = TRUE;
		if (ExtraInfluenceData->Points.Num() != Points.Num() ||
			ExtraInfluenceData->Wedges.Num() != Wedges.Num() ||
			ExtraInfluenceData->Faces.Num() != Faces.Num())
		{
			bIsDataValid = FALSE;
		}

		// Validate the skeleton hierarchy
		if (RefSkeleton.Num() == ExtraInfluenceData->RefSkeleton.Num())
		{
			for (INT BoneIdx=0; BoneIdx<RefSkeleton.Num(); BoneIdx++)
			{
				const FMeshBone& OrigBone = RefSkeleton(BoneIdx);
				const FMeshBone& WeightBone = ExtraInfluenceData->RefSkeleton(BoneIdx);
				if (OrigBone.Name != WeightBone.Name ||
					OrigBone.ParentIndex != WeightBone.ParentIndex)
				{
					ExtraErrorInfo = FString::Printf(TEXT("(%d)%s != %s"), BoneIdx, *OrigBone.Name.ToString(), *WeightBone.Name.ToString());
					warnf(TEXT("Importing weights: Mismatched skeletal hierarchy. %s Cannot import mesh weights"), *ExtraErrorInfo);
					bIsDataValid = FALSE;
					break;
				}
			}
		}
		else
		{
			warnf(TEXT("Importing weights: Mismatched skeletal hierarchy. Cannot import mesh weights"));
			bIsDataValid = FALSE;
		}

		// Wedge vert order matters
		for (INT WedgeIdx=0; WedgeIdx<ExtraInfluenceData->Wedges.Num(); WedgeIdx++)
		{
			const FMeshWedge& BaseWedge = Wedges(WedgeIdx);
			const FMeshWedge& AltWedge = ExtraInfluenceData->Wedges(WedgeIdx);

			if (BaseWedge.iVertex != AltWedge.iVertex)
			{
				bIsDataValid = FALSE;
				break;
			}
		}

		if (!bIsDataValid)
		{
			warnf(TEXT("Importing weights: Mismatched mesh data. Cannot import mesh weights"));
			const FString ErrorString = LocalizeUnrealEd("ImportMeshWeightsMismatch");
			appMsgf( AMT_OK, *(ErrorString + TEXT("\n") + ExtraErrorInfo));
			ExtraInfluenceData = NULL;
			return FALSE;
		}
	}

#endif

	// Allow multiple calls to CreateSkinningStreams for same model/LOD.

	LODModel.Sections.Empty();
	LODModel.Chunks.Empty();
	LODModel.NumVertices = 0;
	LODModel.VertexInfluences.Empty();
	if (LODModel.MultiSizeIndexContainer.IsIndexBufferValid())
	{
		LODModel.MultiSizeIndexContainer.GetIndexBuffer()->Empty();
	}

	// Calculate face tangent vectors.

	TArray<FVector>	FaceTangentX(Faces.Num());
	TArray<FVector>	FaceTangentY(Faces.Num());

	for(INT FaceIndex = 0;FaceIndex < Faces.Num();FaceIndex++)
	{
		FVector	P1 = Points(Wedges(Faces(FaceIndex).iWedge[0]).iVertex),
				P2 = Points(Wedges(Faces(FaceIndex).iWedge[1]).iVertex),
				P3 = Points(Wedges(Faces(FaceIndex).iWedge[2]).iVertex);
		FVector	TriangleNormal = FPlane(P3,P2,P1);
		FMatrix	ParameterToLocal(
			FPlane(	P2.X - P1.X,	P2.Y - P1.Y,	P2.Z - P1.Z,	0	),
			FPlane(	P3.X - P1.X,	P3.Y - P1.Y,	P3.Z - P1.Z,	0	),
			FPlane(	P1.X,			P1.Y,			P1.Z,			0	),
			FPlane(	0,				0,				0,				1	)
			);

		FLOAT	U1 = Wedges(Faces(FaceIndex).iWedge[0]).UVs[0].X,
				U2 = Wedges(Faces(FaceIndex).iWedge[1]).UVs[0].X,
				U3 = Wedges(Faces(FaceIndex).iWedge[2]).UVs[0].X,
				V1 = Wedges(Faces(FaceIndex).iWedge[0]).UVs[0].Y,
				V2 = Wedges(Faces(FaceIndex).iWedge[1]).UVs[0].Y,
				V3 = Wedges(Faces(FaceIndex).iWedge[2]).UVs[0].Y;

		FMatrix	ParameterToTexture(
			FPlane(	U2 - U1,	V2 - V1,	0,	0	),
			FPlane(	U3 - U1,	V3 - V1,	0,	0	),
			FPlane(	U1,			V1,			1,	0	),
			FPlane(	0,			0,			0,	1	)
			);

		FMatrix	TextureToLocal = ParameterToTexture.InverseSlow() * ParameterToLocal;
		FVector	TangentX = TextureToLocal.TransformNormal(FVector(1,0,0)).SafeNormal(),
				TangentY = TextureToLocal.TransformNormal(FVector(0,1,0)).SafeNormal(),
				TangentZ;

		TangentX = TangentX - TriangleNormal * (TangentX | TriangleNormal);
		TangentY = TangentY - TriangleNormal * (TangentY | TriangleNormal);

		FaceTangentX(FaceIndex) = TangentX.SafeNormal();
		FaceTangentY(FaceIndex) = TangentY.SafeNormal();
	}

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	TArray<INT>	WedgeInfluenceIndices;

	// Find wedge influences.
	TMap<DWORD,UINT> VertexIndexToInfluenceIndexMap;

	for(UINT LookIdx = 0;LookIdx < (UINT)Influences.Num();LookIdx++)
	{
		// Order matters do not allow the map to overwrite an existing value.
		if( !VertexIndexToInfluenceIndexMap.Find( Influences(LookIdx).VertIndex) )
		{
			VertexIndexToInfluenceIndexMap.Set( Influences(LookIdx).VertIndex, LookIdx );
		}
	}

	for(INT WedgeIndex = 0;WedgeIndex < Wedges.Num();WedgeIndex++)
	{
		UINT* InfluenceIndex = VertexIndexToInfluenceIndexMap.Find( Wedges(WedgeIndex).iVertex );

		check( InfluenceIndex );

		WedgeInfluenceIndices.AddItem( *InfluenceIndex );
	}

 	check(Wedges.Num() == WedgeInfluenceIndices.Num());
#endif

	// update wedge influences for optional data
	// assumes that Wedges/Faces map one-to-one to ExtraInfluenceData->Wedges/Faces
	TArray<INT> ExtraWedgeInfluenceIndices;
	FSkeletalMeshVertexInfluences* ExtraVertInfluences = NULL;
	if( ExtraInfluenceData != NULL )
	{
		for(INT WedgeIndex = 0;WedgeIndex < Wedges.Num();WedgeIndex++)
		{
			for(UINT LookIdx = 0;LookIdx < (UINT)ExtraInfluenceData->Influences.Num();LookIdx++)
			{
				if(ExtraInfluenceData->Influences(LookIdx).VertIndex == Wedges(WedgeIndex).iVertex)
				{
					ExtraWedgeInfluenceIndices.AddItem(LookIdx);
					break;
				}
			}
		}
		check(Wedges.Num() == ExtraWedgeInfluenceIndices.Num());

		// add to LODModel.VertexInfluences for extra influence data
		ExtraVertInfluences = new(LODModel.VertexInfluences) FSkeletalMeshVertexInfluences;
		ExtraVertInfluences->Usage = ExtraInfluenceData->Usage;
		ExtraVertInfluences->Chunks.Reserve(20);
	}

	// Calculate smooth wedge tangent vectors.

	if( IsInGameThread() )
	{
		// Only update status if in the game thread.  When importing morph targets, this function can run in another thread
		GWarn->BeginSlowTask( *LocalizeUnrealEd("ProcessingSkeletalTriangles"), TRUE );
	}


	// To accelerate generation of adjacency, we'll create a table that maps each vertex index
	// to its overlapping vertices, and a table that maps a vertex to the its influenced faces
	TMultiMap<INT,INT> Vert2Duplicates;
	TMultiMap<INT,INT> Vert2Faces;
	{
		// Create a list of vertex Z/index pairs
		TArray<FSkeletalMeshVertIndexAndZ> VertIndexAndZ;
		VertIndexAndZ.Empty(Points.Num());
		for (INT i = 0; i < Points.Num(); i++)
		{
			FSkeletalMeshVertIndexAndZ iandz;
			iandz.Index = i;
			iandz.Z = Points(i).Z;
			VertIndexAndZ.AddItem(iandz);
		}

		// Sort the vertices by z value
		Sort<USE_COMPARE_CONSTREF(FSkeletalMeshVertIndexAndZ, CreateSkinningStreamsFast)>( VertIndexAndZ.GetTypedData(), VertIndexAndZ.Num() );

		// Search for duplicates, quickly!
		for (INT i = 0; i < VertIndexAndZ.Num(); i++)
		{
			// only need to search forward, since we add pairs both ways
			for (INT j = i + 1; j < VertIndexAndZ.Num(); j++)
			{
				if (Abs(VertIndexAndZ(j).Z - VertIndexAndZ(i).Z) > THRESH_POINTS_ARE_SAME * 4.01f)
				{
					// our list is sorted, so there can't be any more dupes
					break;
				}

				// check to see if the points are really overlapping
				if(PointsEqual(
					Points(VertIndexAndZ(i).Index),
					Points(VertIndexAndZ(j).Index) ))
				{
					Vert2Duplicates.Add(VertIndexAndZ(i).Index,VertIndexAndZ(j).Index);
					Vert2Duplicates.Add(VertIndexAndZ(j).Index,VertIndexAndZ(i).Index);
				}
			}
		}

		// we are done with this
		VertIndexAndZ.Empty();

		// now create a map from vert indices to faces
		for(INT FaceIndex = 0;FaceIndex < Faces.Num();FaceIndex++)
		{
			const FMeshFace&	Face = Faces(FaceIndex);
			for(INT VertexIndex = 0;VertexIndex < 3;VertexIndex++)
			{
				Vert2Faces.AddUnique(Wedges(Face.iWedge[VertexIndex]).iVertex,FaceIndex);
			}
		}
	}


	TArray<FRawIndexBuffer16or32*> SectionIndexBufferArray;
	TArray< TArray<FSkinVertexMeta>* > ChunkVerticesArray;
	TArray<INT> AdjacentFaces;
	TArray<INT> DupVerts;
	TArray<INT> DupFaces;

	for(INT FaceIndex = 0;FaceIndex < Faces.Num();FaceIndex++)
	{
		// Only update the status progress bar if we are in the gamethread and every thousand faces.
		// Updating status is extremely slow
		if( IsInGameThread() && FaceIndex % 5000 == 0 )
		{
			// Only update status if in the game thread.  When importing morph targets, this function can run in another thread
			GWarn->StatusUpdatef( FaceIndex, Faces.Num(), *LocalizeUnrealEd("ProcessingSkeletalTriangles") );
		}

		const FMeshFace&	Face = Faces(FaceIndex);

		FVector	VertexTangentX[3],
				VertexTangentY[3],
				VertexTangentZ[3];

        for(INT VertexIndex = 0;VertexIndex < 3;VertexIndex++)
		{
			VertexTangentX[VertexIndex] = FVector(0,0,0);
			VertexTangentY[VertexIndex] = FVector(0,0,0);
			VertexTangentZ[VertexIndex] = FVector(0,0,0);
		}

		FVector	TriangleNormal = FPlane(
			Points(Wedges(Face.iWedge[2]).iVertex),
			Points(Wedges(Face.iWedge[1]).iVertex),
			Points(Wedges(Face.iWedge[0]).iVertex)
			);
		FLOAT	Determinant = FTriple(FaceTangentX(FaceIndex),FaceTangentY(FaceIndex),TriangleNormal);

		// Start building a list of faces adjacent to this triangle
		AdjacentFaces.Reset();
		for(INT VertexIndex = 0;VertexIndex < 3;VertexIndex++)
		{
			INT vert = Wedges(Face.iWedge[VertexIndex]).iVertex;
			DupVerts.Reset();
			Vert2Duplicates.MultiFind(vert,DupVerts);
			DupVerts.AddItem(vert); // I am a "dupe" of myself
			for (INT k = 0; k < DupVerts.Num(); k++)
			{
				DupFaces.Reset();
				Vert2Faces.MultiFind(DupVerts(k),DupFaces);
				for (INT l = 0; l < DupFaces.Num(); l++)
				{
					AdjacentFaces.AddUniqueItem(DupFaces(l));
				}
			}
		}

		// Process adjacent faces
		for(INT AdjacentFaceIndex = 0;AdjacentFaceIndex < AdjacentFaces.Num();AdjacentFaceIndex++)
		{
			INT OtherFaceIndex = AdjacentFaces(AdjacentFaceIndex);
			const FMeshFace&	OtherFace = Faces(OtherFaceIndex);
			FVector		OtherTriangleNormal = FPlane(
							Points(Wedges(OtherFace.iWedge[2]).iVertex),
							Points(Wedges(OtherFace.iWedge[1]).iVertex),
							Points(Wedges(OtherFace.iWedge[0]).iVertex)
							);
			FLOAT		OtherFaceDeterminant = FTriple(FaceTangentX(OtherFaceIndex),FaceTangentY(OtherFaceIndex),OtherTriangleNormal);

			for(INT VertexIndex = 0;VertexIndex < 3;VertexIndex++)
			{
				for(INT OtherVertexIndex = 0;OtherVertexIndex < 3;OtherVertexIndex++)
				{
					if(PointsEqual(
						Points(Wedges(OtherFace.iWedge[OtherVertexIndex]).iVertex),
						Points(Wedges(Face.iWedge[VertexIndex]).iVertex)
						))
					{
						if(Determinant * OtherFaceDeterminant > 0.0f && SkeletalMesh_UVsEqual(Wedges(OtherFace.iWedge[OtherVertexIndex]),Wedges(Face.iWedge[VertexIndex])))
						{
							VertexTangentX[VertexIndex] += FaceTangentX(OtherFaceIndex);
							VertexTangentY[VertexIndex] += FaceTangentY(OtherFaceIndex);
						}

						// Only contribute 'normal' if the vertices are truly one and the same to obey hard "smoothing" edges baked into
						// the mesh by vertex duplication
						if( Wedges(OtherFace.iWedge[OtherVertexIndex]).iVertex == Wedges(Face.iWedge[VertexIndex]).iVertex )
						{
							VertexTangentZ[VertexIndex] += OtherTriangleNormal;
						}
					}
				}
			}
		}

		// Find a section which matches this triangle.
		FSkelMeshSection* Section = NULL;
		FSkelMeshChunk* Chunk = NULL;
		FRawIndexBuffer16or32* SectionIndexBuffer = NULL;
		TArray<FSkinVertexMeta>* ChunkVertices = NULL;

		for(INT SectionIndex = 0;SectionIndex < LODModel.Sections.Num();SectionIndex++)
		{
			FSkelMeshSection& ExistingSection = LODModel.Sections(SectionIndex);
			FSkelMeshChunk& ExistingChunk = LODModel.Chunks(ExistingSection.ChunkIndex);
			if(ExistingSection.MaterialIndex == Face.MeshMaterialIndex)
			{
				// Count the number of bones this triangles uses which aren't yet used by the section.
				TArray<WORD> UniqueBones;
				UBOOL NoSpaceForUniqueBones = FALSE;
				for(INT VertexIndex = 0;VertexIndex < 3;VertexIndex++)
				{
					for(INT InfluenceIndex = WedgeInfluenceIndices(Face.iWedge[VertexIndex]);InfluenceIndex < Influences.Num();InfluenceIndex++)
					{
						const FVertInfluence& Influence = Influences(InfluenceIndex);
						if(Influence.VertIndex != Wedges(Face.iWedge[VertexIndex]).iVertex)
						{
							break;
						}
						if(ExistingChunk.BoneMap.FindItemIndex(Influence.BoneIndex) == INDEX_NONE)
						{
							// if the exiting chunk does not have space for new bones, then do not consider
 							if ( ExistingChunk.BoneMap.Num() >= MAX_GPUSKIN_BONES )
 							{
 								NoSpaceForUniqueBones = TRUE;
 								break;
 							}

							UniqueBones.AddUniqueItem(Influence.BoneIndex);
						}
					}

					// update unique bones using wedge influences for optional data
					// assumes that Wedges/Faces map one-to-one to ExtraInfluenceData->Wedges/Faces
					if( !NoSpaceForUniqueBones &&
						ExtraInfluenceData != NULL &&
						// For full swapping of weights then don't account for a superset of referenced bones when chunking
						ExtraInfluenceData->Usage != IWU_FullSwap &&
						ExtraWedgeInfluenceIndices.IsValidIndex(Face.iWedge[VertexIndex]) )
					{
						for( INT InfluenceIndex = ExtraWedgeInfluenceIndices(Face.iWedge[VertexIndex]);
							InfluenceIndex < ExtraInfluenceData->Influences.Num();
							InfluenceIndex++ )
						{
							const FVertInfluence& Influence = ExtraInfluenceData->Influences(InfluenceIndex);
							if(Influence.VertIndex != Wedges(Face.iWedge[VertexIndex]).iVertex)
							{
								break;
							}
							if(ExistingChunk.BoneMap.FindItemIndex(Influence.BoneIndex) == INDEX_NONE)
							{
								UniqueBones.AddUniqueItem(Influence.BoneIndex);
							}
						}
					}
				}

				if(!NoSpaceForUniqueBones && ExistingChunk.BoneMap.Num() + UniqueBones.Num() <= MAX_GPUSKIN_BONES)
				{
					// This section has enough room in its bone table to fit the bones used by this triangle.
					Section = &ExistingSection;
					Chunk = &ExistingChunk;
					SectionIndexBuffer = SectionIndexBufferArray(SectionIndex);
					ChunkVertices = ChunkVerticesArray(ExistingSection.ChunkIndex);
					break;
				}
			}
		}

		if(!Section)
		{
			// Create a new skeletal mesh section.
			Section = new(LODModel.Sections) FSkelMeshSection;
			Section->MaterialIndex = Face.MeshMaterialIndex;

			SectionIndexBuffer = new FRawIndexBuffer16or32();
			SectionIndexBufferArray.AddItem(SectionIndexBuffer);

			// Create a chunk for the section.
			Chunk = new(LODModel.Chunks) FSkelMeshChunk;
			Section->ChunkIndex = LODModel.Chunks.Num() - 1;
			ChunkVertices = new TArray<FSkinVertexMeta>();
			ChunkVerticesArray.AddItem(ChunkVertices);
		}

		DWORD TriangleIndices[3];

		for(INT VertexIndex = 0;VertexIndex < 3;VertexIndex++)
		{
			FSoftSkinVertex	Vertex;

			Vertex.Position = Points(Wedges(Face.iWedge[VertexIndex]).iVertex);

			FVector TangentX,TangentY,TangentZ;

			if( !Face.bOverrideTangentBasis )
			{
				TangentX = VertexTangentX[VertexIndex].SafeNormal();
				TangentY = VertexTangentY[VertexIndex].SafeNormal();
				TangentZ = VertexTangentZ[VertexIndex].SafeNormal();

				TangentY -= TangentX * (TangentX | TangentY);
				TangentY.Normalize();

				TangentX -= TangentZ * (TangentZ | TangentX);
				TangentY -= TangentZ * (TangentZ | TangentY);

				TangentX.Normalize();
				TangentY.Normalize();
			}
			else
			{
				TangentX = Face.TangentX[VertexIndex];
				TangentY = Face.TangentY[VertexIndex];
				TangentZ = Face.TangentZ[VertexIndex];

				// Normalize overridden tangents.  Its possible for them to import un-normalized.
				TangentX.Normalize();
				TangentY.Normalize();
				TangentZ.Normalize();
			}

			Vertex.TangentX = TangentX;
			Vertex.TangentY = TangentY;
			Vertex.TangentZ = TangentZ;

			appMemcpy( Vertex.UVs,  Wedges(Face.iWedge[VertexIndex]).UVs, sizeof(FVector2D)*MAX_TEXCOORDS);
			Vertex.Color = Wedges(Face.iWedge[VertexIndex]).Color;

			{
				// Count the influences.

				INT InfIdx = WedgeInfluenceIndices(Face.iWedge[VertexIndex]);
				INT LookIdx = InfIdx;

				UINT InfluenceCount = 0;
				while( Influences.IsValidIndex(LookIdx) && (Influences(LookIdx).VertIndex == Wedges(Face.iWedge[VertexIndex]).iVertex) )
				{
					InfluenceCount++;
					LookIdx++;
				}
				InfluenceCount = Min<UINT>(InfluenceCount,MAX_INFLUENCES);

				// Setup the vertex influences.

				Vertex.InfluenceBones[0] = 0;
				Vertex.InfluenceWeights[0] = 255;
				for(UINT i = 1;i < MAX_INFLUENCES;i++)
				{
					Vertex.InfluenceBones[i] = 0;
					Vertex.InfluenceWeights[i] = 0;
				}

				UINT	TotalInfluenceWeight = 0;
				for(UINT i = 0;i < InfluenceCount;i++)
				{
					BYTE BoneIndex = (BYTE)Influences(InfIdx+i).BoneIndex;
					if( BoneIndex >= RefSkeleton.Num() )
						continue;

					LODModel.ActiveBoneIndices.AddUniqueItem(BoneIndex);
					Vertex.InfluenceBones[i] = Chunk->BoneMap.AddUniqueItem(BoneIndex);
					Vertex.InfluenceWeights[i] = (BYTE)(Influences(InfIdx+i).Weight * 255.0f);
					TotalInfluenceWeight += Vertex.InfluenceWeights[i];
				}
				Vertex.InfluenceWeights[0] += 255 - TotalInfluenceWeight;
			}

			// do the same thing for any extra vertex influences
			// add any extra bone indices which are needed to the active bones
			FVertexInfluence ExtraInfluence;
			appMemzero(&ExtraInfluence,sizeof(ExtraInfluence));
			if( ExtraInfluenceData != NULL &&
				ExtraWedgeInfluenceIndices.IsValidIndex(Face.iWedge[VertexIndex]) )
			{
				// Count the influences.

				INT InfIdx = ExtraWedgeInfluenceIndices(Face.iWedge[VertexIndex]);
				INT LookIdx = InfIdx;

				UINT InfluenceCount = 0;
				while( ExtraInfluenceData->Influences.IsValidIndex(LookIdx) &&
					(ExtraInfluenceData->Influences(LookIdx).VertIndex == Wedges(Face.iWedge[VertexIndex]).iVertex) )
				{
					InfluenceCount++;
					LookIdx++;
				}
				InfluenceCount = Min<UINT>(InfluenceCount,MAX_INFLUENCES);

				// Setup the vertex influences.

				ExtraInfluence.Bones.InfluenceBones[0] = 0;
				ExtraInfluence.Weights.InfluenceWeights[0] = 255;
				for(UINT i = 1;i < MAX_INFLUENCES;i++)
				{
					ExtraInfluence.Bones.InfluenceBones[i] = 0;
					ExtraInfluence.Weights.InfluenceWeights[i] = 0;
				}

				UINT	TotalInfluenceWeight = 0;
				for(UINT i = 0;i < InfluenceCount;i++)
				{
					BYTE BoneIndex = (BYTE)ExtraInfluenceData->Influences(InfIdx+i).BoneIndex;
					if( BoneIndex >= RefSkeleton.Num() )
						continue;

					LODModel.ActiveBoneIndices.AddUniqueItem(BoneIndex);
					// for full weights swap just store the index to the RefSkeleton instead of the index of the Chunk->BoneMap as it will be fixed up later once new bonemaps are created
					ExtraInfluence.Bones.InfluenceBones[i] = ExtraInfluenceData->Usage == IWU_FullSwap ? BoneIndex : Chunk->BoneMap.AddUniqueItem(BoneIndex);
					ExtraInfluence.Weights.InfluenceWeights[i] = (BYTE)(ExtraInfluenceData->Influences(InfIdx+i).Weight * 255.0f);
					TotalInfluenceWeight += ExtraInfluence.Weights.InfluenceWeights[i];
				}
				ExtraInfluence.Weights.InfluenceWeights[0] += 255 - TotalInfluenceWeight;
			}

			// Add the vertex as well as its original index in the points array
			FSkinVertexMeta VertexMeta = { Vertex, ExtraInfluence, Wedges(Face.iWedge[VertexIndex]).iVertex };

			INT	V = AddSkinVertex(*ChunkVertices,VertexMeta);


			// set the index entry for the newly added vertex
			// check(V >= 0 && V <= MAXWORD);
#if DISALLOW_32BIT_INDICES
			if (V > MAXWORD)
			{
				bTooManyVerts = TRUE;
			}
			TriangleIndices[VertexIndex] = (WORD)V;
#else
			if (V > (UINT)MAXDWORD)
			{
				bTooManyVerts = TRUE;
			}
			TriangleIndices[VertexIndex] = (DWORD)V;
#endif
		}

		if(TriangleIndices[0] != TriangleIndices[1] && TriangleIndices[0] != TriangleIndices[2] && TriangleIndices[1] != TriangleIndices[2])
		{
			for(UINT VertexIndex = 0;VertexIndex < 3;VertexIndex++)
			{
				SectionIndexBuffer->Indices.AddItem(TriangleIndices[VertexIndex]);
			}
		}
	}

	// Sort sections by material id so that index buffer and chunk vertex buffer entries are contiguous for sections with matching material usage
	Sort<USE_COMPARE_CONSTREF(FSkelMeshSection, SortSectionsByMaterialId)>( LODModel.Sections.GetTypedData(), LODModel.Sections.Num() );
	// Reorder section index buffers to match new sorted section order
	TArray<FRawIndexBuffer16or32*> OldSectionIndexBufferArray = SectionIndexBufferArray;
	SectionIndexBufferArray.Empty(SectionIndexBufferArray.Num());
	for(INT SectionIndex = 0;SectionIndex < LODModel.Sections.Num();SectionIndex++)
	{
		FSkelMeshSection& ExistingSection = LODModel.Sections(SectionIndex);
		SectionIndexBufferArray.AddItem(OldSectionIndexBufferArray(ExistingSection.ChunkIndex));
	}
	// Reorder vertex arrays of chunks to match new sorted section order
	TArray< TArray<FSkinVertexMeta>* > OldChunkVerticesArray = ChunkVerticesArray;
	ChunkVerticesArray.Empty(ChunkVerticesArray.Num());
	for(INT SectionIndex = 0;SectionIndex < LODModel.Sections.Num();SectionIndex++)
	{
		FSkelMeshSection& ExistingSection = LODModel.Sections(SectionIndex);
		ChunkVerticesArray.AddItem(OldChunkVerticesArray(ExistingSection.ChunkIndex));
	}
	// Reorder chunks to match new sorted section order
	TArray<FSkelMeshChunk> OldChunks = LODModel.Chunks;
	LODModel.Chunks.Empty(LODModel.Chunks.Num());
	for(INT SectionIndex = 0;SectionIndex < LODModel.Sections.Num();SectionIndex++)
	{
		FSkelMeshSection& ExistingSection = LODModel.Sections(SectionIndex);
		const FSkelMeshChunk& ExistingChunk = OldChunks(ExistingSection.ChunkIndex);
		FSkelMeshChunk& NewChunk = *new(LODModel.Chunks) FSkelMeshChunk;
		NewChunk = ExistingChunk;
		ExistingSection.ChunkIndex = LODModel.Chunks.Num()-1;
	}

	// Keep track of index mapping to chunk vertex offsets
	TArray< TArray<DWORD> > VertexIndexRemap;
	// Pack the chunk vertices into a single vertex buffer.
	TArray<DWORD> RawPointIndices;
	LODModel.NumVertices = 0;

	INT PrevMaterialIndex = -1;
	INT CurrentChunkBaseVertexIndex = -1; 	// base vertex index for all chunks of the same material
	INT CurrentChunkVertexCount = -1; 		// total vertex count for all chunks of the same material
	INT CurrentVertexIndex = 0; 			// current vertex index added to the index buffer for all chunks of the same material

	for(INT SectionIndex = 0;SectionIndex < LODModel.Sections.Num();SectionIndex++)
	{
		FSkelMeshSection& Section = LODModel.Sections(SectionIndex);
		INT ChunkIndex = Section.ChunkIndex;
		FSkelMeshChunk& Chunk = LODModel.Chunks(ChunkIndex);
		TArray<FSkinVertexMeta>& ChunkVertices = *ChunkVerticesArray(ChunkIndex);

		if( IsInGameThread() )
		{
			// Only update status if in the game thread.  When importing morph targets, this function can run in another thread
			GWarn->StatusUpdatef( ChunkIndex, LODModel.Chunks.Num(), *LocalizeUnrealEd("ProcessingChunks") );
		}

		UBOOL bFullSwap = (ExtraVertInfluences != NULL && ExtraVertInfluences->Usage == IWU_FullSwap);

		// If we are using full swap influences, all chunks of the same material
		// must start at the same base vertex because chunks merge ad hoc below
		// and their indices must all be relative to the same starting point
		if ((PrevMaterialIndex != Section.MaterialIndex) || !bFullSwap)
		{
			CurrentVertexIndex = 0;
			CurrentChunkVertexCount = 0;
			PrevMaterialIndex = Section.MaterialIndex;

			// Calculate the offset to this chunk's vertices in the vertex buffer.
			Chunk.BaseVertexIndex = CurrentChunkBaseVertexIndex = LODModel.NumVertices;
		}
		else
		{
			// All chunks with same material keep the same base vertex index
			Chunk.BaseVertexIndex = CurrentChunkBaseVertexIndex;
		}

		// Update the size of the vertex buffer.  Allocate space in the vertex buffer for two versions of each vertex: unextruded and extruded for shadowing.
		LODModel.NumVertices += ChunkVertices.Num();

		// Separate the section's vertices into rigid and soft vertices.
		TArray<DWORD>& ChunkVertexIndexRemap = *new(VertexIndexRemap) TArray<DWORD>(ChunkVertices.Num());
		for(INT VertexIndex = 0;VertexIndex < ChunkVertices.Num();VertexIndex++)
		{
			const FSkinVertexMeta& VertexMeta = ChunkVertices(VertexIndex);
			const FSoftSkinVertex& SoftVertex = VertexMeta.Vertex;
			if(SoftVertex.InfluenceWeights[1] == 0)
			{
				FRigidSkinVertex RigidVertex;
				RigidVertex.Position = SoftVertex.Position;
				RigidVertex.TangentX = SoftVertex.TangentX;
				RigidVertex.TangentY = SoftVertex.TangentY;
				RigidVertex.TangentZ = SoftVertex.TangentZ;
				appMemcpy( RigidVertex.UVs, SoftVertex.UVs, sizeof(FVector2D)*MAX_TEXCOORDS );
				RigidVertex.Color = SoftVertex.Color;
				RigidVertex.Bone = SoftVertex.InfluenceBones[0];
				Chunk.RigidVertices.AddItem(RigidVertex);
				ChunkVertexIndexRemap(VertexIndex) = (DWORD)(Chunk.BaseVertexIndex + CurrentVertexIndex);
				CurrentVertexIndex++;
				// add the index to the original wedge point source of this vertex
				RawPointIndices.AddItem( VertexMeta.PointWedgeIdx );
				// add the optional vertex influence if it exists
				if( ExtraVertInfluences != NULL )
				{
					ExtraVertInfluences->Influences.AddItem(VertexMeta.ExtraInfluence);
				}
			}
		}
		for(INT VertexIndex = 0;VertexIndex < ChunkVertices.Num();VertexIndex++)
		{
			const FSkinVertexMeta& VertexMeta = ChunkVertices(VertexIndex);
			const FSoftSkinVertex& SoftVertex = VertexMeta.Vertex;
			if(SoftVertex.InfluenceWeights[1] > 0)
			{
				Chunk.SoftVertices.AddItem(SoftVertex);
				ChunkVertexIndexRemap(VertexIndex) = (DWORD)(Chunk.BaseVertexIndex + CurrentVertexIndex);
				CurrentVertexIndex++;
				// add the index to the original wedge point source of this vertex
				RawPointIndices.AddItem( VertexMeta.PointWedgeIdx );
				// add the optional vertex influence if it exists
				if( ExtraVertInfluences != NULL )
				{
					ExtraVertInfluences->Influences.AddItem(VertexMeta.ExtraInfluence);
				}
			}
		}

		// update total num of verts added
		if (bFullSwap)
		{
			// Treat everything as soft vertices when doing full swap
			// because they are all using the same base vertex index and
			// we aren't reordering the rigid vertices within
			Chunk.NumRigidVertices = 0;
			CurrentChunkVertexCount += Chunk.RigidVertices.Num() + Chunk.SoftVertices.Num();
			Chunk.NumSoftVertices = CurrentChunkVertexCount;
		}
		else
		{
			Chunk.NumRigidVertices = Chunk.RigidVertices.Num();
			Chunk.NumSoftVertices = Chunk.SoftVertices.Num();
		}

		// update max bone influences
		Chunk.CalcMaxBoneInfluences();

		// Log info about the chunk.
		debugf(TEXT("Chunk %u: %u rigid vertices, %u soft vertices, %u active bones"),
			ChunkIndex,
			Chunk.RigidVertices.Num(),
			Chunk.SoftVertices.Num(),
			Chunk.BoneMap.Num()
			);
	}
	// Delete chunk vertex data
	for(INT ChunkIndex = 0;ChunkIndex < LODModel.Chunks.Num();ChunkIndex++)
	{
		delete ChunkVerticesArray(ChunkIndex);
		ChunkVerticesArray(ChunkIndex) = NULL;
	}

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	if (LODModel.NumVertices > MAXWORD + 1)
	{
		for (INT SectionIndex = 0; SectionIndex < SectionIndexBufferArray.Num(); ++SectionIndex)
		{
			delete SectionIndexBufferArray(SectionIndex);
		}
		if (IsInGameThread())
		{
			GWarn->EndSlowTask();
		}
		return FALSE;
	}
	LODModel.LegacyRawPointIndices.RemoveBulkData();
	if (RawPointIndices.Num())
	{
		LODModel.LegacyRawPointIndices.Lock(LOCK_READ_WRITE);
		WORD* Dest = static_cast<WORD*>(LODModel.LegacyRawPointIndices.Realloc(RawPointIndices.Num()));
		for (INT Index = 0; Index < RawPointIndices.Num(); ++Index)
		{
			Dest[Index] = static_cast<WORD>(RawPointIndices(Index));
		}
		LODModel.LegacyRawPointIndices.Unlock();
	}
	LODModel.ShadowIndices.Empty();
#else
	// Copy raw point indices to LOD model.
	LODModel.RawPointIndices.RemoveBulkData();
	if( RawPointIndices.Num() )
	{
		LODModel.RawPointIndices.Lock(LOCK_READ_WRITE);
		void* Dest = LODModel.RawPointIndices.Realloc( RawPointIndices.Num() );
		appMemcpy( Dest, RawPointIndices.GetData(), LODModel.RawPointIndices.GetBulkDataSize() );
		LODModel.RawPointIndices.Unlock();
	}

#endif

	// TRUE if a section has no triangles
	UBOOL bHasBadSections = FALSE;
	UINT TotalNumberOfVerts = 0;

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	if (!LODModel.MultiSizeIndexContainer.IsIndexBufferValid())
	{
		LODModel.MultiSizeIndexContainer.CreateIndexBuffer(sizeof(WORD));
	}
#elif DISALLOW_32BIT_INDICES
	LODModel.MultiSizeIndexContainer.CreateIndexBuffer(sizeof(WORD));
#else
	LODModel.MultiSizeIndexContainer.CreateIndexBuffer((Wedges.Num() < MAXWORD)? sizeof(WORD): sizeof(DWORD));
#endif

	// Finish building the sections.
	for(INT SectionIndex = 0;SectionIndex < LODModel.Sections.Num();SectionIndex++)
	{
		if( IsInGameThread() )
		{
			GWarn->StatusUpdatef( SectionIndex, LODModel.Sections.Num(), *LocalizeUnrealEd("ProcessingSections") );
		}

		FSkelMeshSection& Section = LODModel.Sections(SectionIndex);
		FRawIndexBuffer16or32& SectionIndexBuffer = *SectionIndexBufferArray(SectionIndex);

		// Reorder the section index buffer for better vertex cache efficiency.
		SectionIndexBuffer.CacheOptimize();

		// Calculate the number of triangles in the section.  Note that CacheOptimize may change the number of triangles in the index buffer!
		Section.NumTriangles = SectionIndexBuffer.Indices.Num() / 3;

		// Calculate the offset to this section's indices in the index buffer.
		Section.BaseIndex = LODModel.MultiSizeIndexContainer.GetIndexBuffer()->Num();

		// Remap the section index buffer.
		for(INT Index = 0;Index < SectionIndexBuffer.Indices.Num();Index++)
		{
			DWORD VertexIndex = VertexIndexRemap(Section.ChunkIndex)(SectionIndexBuffer.Indices(Index));
			LODModel.MultiSizeIndexContainer.GetIndexBuffer()->AddItem(VertexIndex);
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
			LODModel.ShadowIndices.AddItem(static_cast<WORD>(VertexIndex));
#endif
		}

		if( Section.NumTriangles == 0 )
		{
			bHasBadSections = TRUE;
		}

		// Log info about the section.
		debugf(TEXT("Section %u: Material=%u, Chunk=%u, %u triangles"),
			SectionIndex,
			Section.MaterialIndex,
			Section.ChunkIndex,
			SectionIndexBuffer.Indices.Num() / 3
			);
	}
	// Delete section index data
	for(INT SectionIndex = 0;SectionIndex < LODModel.Sections.Num();SectionIndex++)
	{
		delete SectionIndexBufferArray(SectionIndex);
		SectionIndexBufferArray(SectionIndex) = NULL;
	}

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	BuildSkeletalShadowTopology(LODModel);
#else
	// Add sections/chunks based on weighting of extra vert influences
	if (ExtraVertInfluences != NULL &&
		ExtraVertInfluences->Usage == IWU_FullSwap)
	{
		// Mapping of newly generated chunks and the bones used by each
		TMap< FSkelMeshChunk*,TArray<WORD> > ChunkUniqueBonesMap;
		// Array of indices to ref skeleton bones
		struct FBoneIndices
		{
			BYTE RefSkelBones[MAX_INFLUENCES];
		};
		FBoneIndices* BoneIndices = new FBoneIndices[ExtraVertInfluences->Influences.Num()];
		appMemzero(BoneIndices,sizeof(FBoneIndices)*ExtraVertInfluences->Influences.Num());

		// Iterate over base mesh sections and recreate unique ones for the new weighting
		for(INT BaseSectionIdx=0; BaseSectionIdx < LODModel.Sections.Num(); BaseSectionIdx++)
		{
			if( IsInGameThread() )
			{
				GWarn->StatusUpdatef( BaseSectionIdx, LODModel.Sections.Num(), *LocalizeUnrealEd("CreatingNewMeshSections") );
			}
			// original base mesh section/chunk
			const FSkelMeshSection& BaseSection = LODModel.Sections(BaseSectionIdx);
			const FSkelMeshChunk& BaseChunk = LODModel.Chunks(BaseSection.ChunkIndex);
			// newly generated section/chunk
			FSkelMeshSection* Section = NULL;
			FSkelMeshChunk* Chunk = NULL;
			TArray<WORD>* ChunkUniqueBones = NULL;

			// Find an existing section based on material id with a chunk that has space based on bone usage
			for (INT SectionIdx=ExtraVertInfluences->Sections.Num()-1; SectionIdx >= 0; SectionIdx--)
			{
				FSkelMeshSection& ExistingSection = ExtraVertInfluences->Sections(SectionIdx);
				FSkelMeshChunk& ExistingChunk = ExtraVertInfluences->Chunks(ExistingSection.ChunkIndex);
				if (ExistingSection.MaterialIndex == BaseSection.MaterialIndex)
				{
					Section = &ExtraVertInfluences->Sections(SectionIdx);
					Chunk = &ExtraVertInfluences->Chunks(Section->ChunkIndex);
					// when merging chunks then keep track of total verts from all existing chunks
					if (BaseChunk.BaseVertexIndex != Chunk->BaseVertexIndex)
					{
						Chunk->NumSoftVertices += BaseChunk.GetNumVertices();
					}
					else
					{
						// When combining base chunks into chunks potentially made from a previous base
						// chunk split, take the greater of the two vertex counts
						Chunk->NumSoftVertices = Max<INT>(Chunk->NumSoftVertices, BaseChunk.GetNumVertices());
					}
					ChunkUniqueBones = ChunkUniqueBonesMap.Find(Chunk);
					break;
				}
			}
			// None found so create a new section/chunk entry for the material id
			if (Section == NULL)
			{
				Section = new(ExtraVertInfluences->Sections) FSkelMeshSection;
				Section->MaterialIndex = BaseSection.MaterialIndex;
				Section->BaseIndex = BaseSection.BaseIndex;
				Chunk = new(ExtraVertInfluences->Chunks) FSkelMeshChunk;
				Chunk->BaseVertexIndex = BaseChunk.BaseVertexIndex;
				Chunk->NumSoftVertices = BaseChunk.GetNumVertices();
				Chunk->MaxBoneInfluences = 4;
				Section->ChunkIndex = ExtraVertInfluences->Sections.Num() - 1;
				ChunkUniqueBones = &ChunkUniqueBonesMap.Set(Chunk,TArray<WORD>());
			}
			// Iterate over indices/verts of this section to rebuild new sections/chunks for the alternate weighting
			INT MaxIdx = Min<INT>(BaseSection.BaseIndex + BaseSection.NumTriangles * 3, LODModel.MultiSizeIndexContainer.GetIndexBuffer()->Num());
			for (INT Idx=BaseSection.BaseIndex; Idx < MaxIdx; Idx+=3)
			{
				// Find the unique bones used by the verts of the triangle not already in the bonemap of the existing chunk
				TArray<WORD> UniqueBones;
				for (INT TriIdx=0; TriIdx < 3; TriIdx++)
				{
					DWORD VertexIndex = LODModel.MultiSizeIndexContainer.GetIndexBuffer()->Get(Idx+TriIdx);
					FVertexInfluence& Vertex = ExtraVertInfluences->Influences(VertexIndex);
					FBoneIndices& VertBoneIndices = BoneIndices[VertexIndex];
					for (INT InfluenceIdx=0; InfluenceIdx < MAX_INFLUENCES; InfluenceIdx++)
					{
						BYTE BoneIdx = Vertex.Bones.InfluenceBones[InfluenceIdx];
						BYTE Weight = Vertex.Weights.InfluenceWeights[InfluenceIdx];
						if (Weight > 0 &&
							!ChunkUniqueBones->ContainsItem(BoneIdx))
						{
							UniqueBones.AddUniqueItem(BoneIdx);
						}
						// keep track of bone index into ref skeleton
						VertBoneIndices.RefSkelBones[InfluenceIdx] = BoneIdx;
					}
				}
				// Determine if adding this triangle would put us over the bone limit for the chunk/section
				if ((ChunkUniqueBones->Num() + UniqueBones.Num()) > ExtraInfluenceData->MaxBoneCountPerChunk)
				{
					// Create a new chunk/section
					Section = new(ExtraVertInfluences->Sections) FSkelMeshSection;
					Section->MaterialIndex = BaseSection.MaterialIndex;
					Section->BaseIndex = Idx;
					Chunk = new(ExtraVertInfluences->Chunks) FSkelMeshChunk;
					// when splitting chunks then use the same range of [BaseVertexIndex,BaseVertexIndex+BaseChunk.GetNumVertices()]
					Chunk->BaseVertexIndex = BaseChunk.BaseVertexIndex;
					Chunk->NumSoftVertices = BaseChunk.GetNumVertices();
					Chunk->MaxBoneInfluences = 4;
					Section->ChunkIndex = ExtraVertInfluences->Sections.Num() - 1;
					ChunkUniqueBones = &ChunkUniqueBonesMap.Set(Chunk,UniqueBones);
				}
				else
				{
					// Add unique bones to existing chunk
					ChunkUniqueBones->Append(UniqueBones);
				}
				// Keep track of num triangles added
				Section->NumTriangles++;
			}
		}


		// Get a mapping of chunks to their material ID
		TArray<INT> ChunkMaterialID;
		ChunkMaterialID.AddZeroed(ExtraVertInfluences->Chunks.Num());
		for (INT SectionIdx=0; SectionIdx<ExtraVertInfluences->Sections.Num(); SectionIdx++)
		{
			const FSkelMeshSection& MeshSection = ExtraVertInfluences->Sections(SectionIdx);
			ChunkMaterialID(MeshSection.ChunkIndex) = MeshSection.MaterialIndex;
		}

		for (INT ChunkStartIdx=0; ChunkStartIdx < ExtraVertInfluences->Chunks.Num(); )
		{
			// [ChunkStartIdx,ChunkEndIdx] used to iterate over consecutive chunks using the same MaterialID (ie. split chunks)
			INT ChunkEndIdx = ChunkStartIdx;
			while (ChunkEndIdx < ExtraVertInfluences->Chunks.Num() &&
				ChunkMaterialID(ChunkEndIdx) == ChunkMaterialID(ChunkStartIdx))
			{
				ChunkEndIdx++;
			}

			// Keep track of the ref skel bones in use by each of the chunks
			TMap< INT,TArray<INT> > RefBonesToChunks;
			for (INT ChunkIdx=ChunkStartIdx; ChunkIdx < ChunkEndIdx; ChunkIdx++)
			{
				FSkelMeshChunk& Chunk = ExtraVertInfluences->Chunks(ChunkIdx);
				TArray<WORD>& ChunkBoneMap = *ChunkUniqueBonesMap.Find(&Chunk);
				// Add the current chunk index to the list of bones used it uses
				for (INT BoneMapIdx=0; BoneMapIdx < ChunkBoneMap.Num(); BoneMapIdx++)
				{
					INT RefSkelIdx = ChunkBoneMap(BoneMapIdx);
					TArray<INT>* RefChunks = RefBonesToChunks.Find(RefSkelIdx);
					if (RefChunks == NULL)
					{
						RefChunks = &RefBonesToChunks.Set(RefSkelIdx,TArray<INT>());
					}
					RefChunks->AddUniqueItem(ChunkIdx);
				}
			}
			// Initialize new chunk bone maps pre-sized to MAX_GPUSKIN_BONES and set to -1 values to represent unused entries
			TArray< TArray<WORD> > NewChunkBoneMaps;
			NewChunkBoneMaps.Empty(ExtraVertInfluences->Chunks.Num());
			for (INT ChunkIdx=0; ChunkIdx < ExtraVertInfluences->Chunks.Num(); ChunkIdx++)
			{
				TArray<WORD>& NewBoneMap = *new(NewChunkBoneMaps) TArray<WORD>();
				NewBoneMap.Empty(MAX_GPUSKIN_BONES);
				for (INT BoneMapIdx=0; BoneMapIdx < MAX_GPUSKIN_BONES; BoneMapIdx++)
				{
					NewBoneMap.AddItem((WORD)-1);
				}
			}

			// Sort the mapping of ref indices to chunks that use them in order of most shared bones to least shared
			RefBonesToChunks.ValueSort<ChunkBoneMapCompare>();

			// For each reference pose bone, find a unique index across all chunks and set the reference bone index
			for (TMap< INT, TArray<INT> >::TConstIterator It(RefBonesToChunks); It; ++It)
			{
				const INT RefBoneIdx = It.Key();
				const TArray<INT>& ChunksUsingRefBone = It.Value();

				const INT ChunkIdx = ChunksUsingRefBone(0);
				TArray<WORD>& CurrentBoneMap = NewChunkBoneMaps(ChunkIdx);

				// Find an empty slot from one of the chunks that is also free on every other chunk using this ref index
				UBOOL bFoundSlot = FALSE;
				for (INT BoneMapIdx=0; BoneMapIdx < MAX_GPUSKIN_BONES; BoneMapIdx++)
				{
					if (CurrentBoneMap(BoneMapIdx) == (WORD)-1)
					{
						UBOOL bAllChunksEmpty = TRUE;
						for (INT OtherChunkIdx=1; OtherChunkIdx<ChunksUsingRefBone.Num(); OtherChunkIdx++)
						{
							ensure(ChunksUsingRefBone(OtherChunkIdx) != ChunkIdx);
							TArray<WORD>& OtherBoneMap = NewChunkBoneMaps(ChunksUsingRefBone(OtherChunkIdx));
							if (OtherBoneMap(BoneMapIdx) != (WORD)-1)
							{
								bAllChunksEmpty = FALSE;
								break;
							}
						}

						// This slot is free across all chunks
						if (bAllChunksEmpty)
						{
							bFoundSlot = TRUE;
							for (INT AllChunkIdx=0; AllChunkIdx<ChunksUsingRefBone.Num(); AllChunkIdx++)
							{
								const INT ChunkIdx = ChunksUsingRefBone(AllChunkIdx);
								TArray<WORD>& ChunkBoneMap = NewChunkBoneMaps(ChunkIdx);
								ensure(ChunkBoneMap(BoneMapIdx) == (WORD)-1);
								ChunkBoneMap(BoneMapIdx) = RefBoneIdx;
							}
							break;
						}
					}
				}

				if (!bFoundSlot)
				{
					warnf(TEXT("Unable to find location to place ref bone %d"), RefBoneIdx);
					bHasMissingBoneSlots = TRUE;
				}
			}

			// Set new bonemaps for chunks
			for (INT ChunkIdx=ChunkStartIdx; ChunkIdx < ChunkEndIdx; ChunkIdx++)
			{
				FSkelMeshChunk& Chunk = ExtraVertInfluences->Chunks(ChunkIdx);
				Chunk.BoneMap = NewChunkBoneMaps(ChunkIdx);
			}

			// Verify that every chunk in a section uses the exact same bone mapping
			for (INT ChunkIdx=ChunkStartIdx; ChunkIdx < ChunkEndIdx; ChunkIdx++)
			{
				FSkelMeshChunk& Chunk = ExtraVertInfluences->Chunks(ChunkIdx);
				for (INT BoneMapIdx=0; BoneMapIdx<Chunk.BoneMap.Num(); BoneMapIdx++)
				{
					if (Chunk.BoneMap(BoneMapIdx) != (WORD)-1)
					{
						// What other chunks reference the same bones
						TArray<INT>& ChunksUsed	= *RefBonesToChunks.Find(Chunk.BoneMap(BoneMapIdx));
						for (INT OtherChunkIdx=0; OtherChunkIdx<ChunksUsed.Num(); OtherChunkIdx++)
						{
							if (ChunksUsed(OtherChunkIdx) != ChunkIdx)
							{
								FSkelMeshChunk& OtherChunk = ExtraVertInfluences->Chunks(ChunksUsed(OtherChunkIdx));
								if (OtherChunk.BoneMap(BoneMapIdx) != Chunk.BoneMap(BoneMapIdx))
								{
									warnf(TEXT("Importing weights: Not all chunks share the same bone mapping."));
									bHasBadChunkBoneMapping = TRUE;
								}
							}
						}
					}
				}
			}

			// Find the one chunk with the largest vertex count within the same material index
			INT MaxVertexCount = ExtraVertInfluences->Chunks(ChunkStartIdx).GetNumVertices();
			INT LargestChunkIndex = ChunkStartIdx;
			for (INT ChunkIdx=ChunkStartIdx + 1; ChunkIdx < ChunkEndIdx; ChunkIdx++)
			{
				FSkelMeshChunk& Chunk = ExtraVertInfluences->Chunks(ChunkIdx);
				if (MaxVertexCount < Chunk.GetNumVertices())
				{
					MaxVertexCount = Chunk.GetNumVertices();
					LargestChunkIndex = ChunkIdx;
				}
			}

			// Only have to process one of the chunks within the same material index
			// because they all start at the same base vertex index, just do it
			// on the one that spans all the vertices
			FSkelMeshChunk& Chunk = ExtraVertInfluences->Chunks(LargestChunkIndex);

			// Fixup vertex influence bone indices so they map to the newly created bonemaps
			Chunk.MaxBoneInfluences = 0;
			for (UINT VertIdx=Chunk.BaseVertexIndex; VertIdx < (Chunk.BaseVertexIndex + Chunk.GetNumVertices()); VertIdx++)
			{
				if( IsInGameThread() && VertIdx % 5000 == 0 )
				{
					GWarn->StatusUpdatef( VertIdx-Chunk.BaseVertexIndex, Chunk.GetNumVertices(), *LocalizeUnrealEd("FixupBoneMaps") );
				}

				FBoneIndices& VertBoneIndices = BoneIndices[VertIdx];
				FVertexInfluence& Vertex = ExtraVertInfluences->Influences(VertIdx);
				INT BonesUsed=0;
				for (INT InfluenceIdx=0; InfluenceIdx < MAX_INFLUENCES; InfluenceIdx++)
				{
					BYTE RefSkelIdx = VertBoneIndices.RefSkelBones[InfluenceIdx];
					if (Vertex.Weights.InfluenceWeights[InfluenceIdx] > 0)
					{
						// Find the bone entry used for the vertex in any chunk bonemap and use the index for the influence bone
						// This works since chunks will have the same common entry bonemap entry for shared bones
						INT BoneMapIdx = INDEX_NONE;
						for (INT OtherChunkIdx=ChunkStartIdx; OtherChunkIdx < ChunkEndIdx; OtherChunkIdx++)
						{
							FSkelMeshChunk& OtherChunk = ExtraVertInfluences->Chunks(OtherChunkIdx);
							BoneMapIdx = OtherChunk.BoneMap.FindItemIndex(RefSkelIdx);
							if (BoneMapIdx != INDEX_NONE)
							{
								break;
							}
						}
						if (BoneMapIdx == INDEX_NONE)
						{
							warnf(TEXT("Importing weights: Couldn't find bone in any bonemap when fixing up influence bone indices!"));
							BoneMapIdx=0;
							bHasMissingBoneMapping = TRUE;
						}
						Vertex.Bones.InfluenceBones[InfluenceIdx] = (BYTE)BoneMapIdx;
						BonesUsed++;
					}
					else
					{
						Vertex.Bones.InfluenceBones[InfluenceIdx] = 0;
					}
				}
				Chunk.MaxBoneInfluences = Max<INT>(BonesUsed,Chunk.MaxBoneInfluences);
			}

			// reorder bones so that there aren't any unused influence entries within the [0,BonesUsed] range
			for (UINT VertIdx=Chunk.BaseVertexIndex; VertIdx < (Chunk.BaseVertexIndex + Chunk.GetNumVertices()); VertIdx++)
			{
				if( IsInGameThread() && VertIdx % 5000 == 0 )
				{
					GWarn->StatusUpdatef( VertIdx-Chunk.BaseVertexIndex, Chunk.GetNumVertices(), *LocalizeUnrealEd("ReorderingBoneWeights") );
				}
				FVertexInfluence& Vertex = ExtraVertInfluences->Influences(VertIdx);
				for (INT InfluenceIdx=0; InfluenceIdx < MAX_INFLUENCES; InfluenceIdx++)
				{
					if (Vertex.Weights.InfluenceWeights[InfluenceIdx] == 0)
					{
						for( INT ExchangeIdx=InfluenceIdx+1; ExchangeIdx < MAX_INFLUENCES; ExchangeIdx++ )
						{
							if( Vertex.Weights.InfluenceWeights[ExchangeIdx] != 0 )
							{
								Exchange(Vertex.Weights.InfluenceWeights[InfluenceIdx],Vertex.Weights.InfluenceWeights[ExchangeIdx]);
								Exchange(Vertex.Bones.InfluenceBones[InfluenceIdx],Vertex.Bones.InfluenceBones[ExchangeIdx]);
								break;
							}
						}
					}
				}
			}

			// Iterate on the next set of chunks with matching MaterialIDs
			ChunkStartIdx = ChunkEndIdx;
		}
		delete[] BoneIndices;

		for (INT ChunkIndex=0; ChunkIndex < ExtraVertInfluences->Chunks.Num(); ChunkIndex++)
		{
			FSkelMeshChunk& Chunk = ExtraVertInfluences->Chunks(ChunkIndex);
			// remove all trailing invalid entries, but can't touch invalid entries in the middle (messes up shared bone indices)
 			for (INT BoneMapxIdx=Chunk.BoneMap.Num()-1; BoneMapxIdx >= 0; BoneMapxIdx--)
 			{
 				if (Chunk.BoneMap(BoneMapxIdx) != ((WORD)-1))
 				{
					break;
				}

				Chunk.BoneMap.Remove(BoneMapxIdx);
 			}
			// fixup all other entries that will not be used
			for (INT BoneMapxIdx=0; BoneMapxIdx < Chunk.BoneMap.Num(); BoneMapxIdx++)
			{
				if (Chunk.BoneMap(BoneMapxIdx) == ((WORD)-1))
				{
					Chunk.BoneMap(BoneMapxIdx) = Chunk.BoneMap(0);
				}
			}
		}

		// Determine the unique bones required for animation by the influence swap (only the skinned bones)
		for (INT ChunkIdx = 0; ChunkIdx < ExtraVertInfluences->Chunks.Num(); ChunkIdx++)
		{
			const FSkelMeshChunk& Chunk = ExtraVertInfluences->Chunks(ChunkIdx);
			for (INT BoneIdx = 0; BoneIdx < Chunk.BoneMap.Num(); BoneIdx++)
			{
				ExtraVertInfluences->RequiredBones.AddUniqueItem(Chunk.BoneMap(BoneIdx));
			}
		}

		// Sort the bones in ascending order (parent -> child)
		Sort<USE_COMPARE_CONSTREF(BYTE, SortBones)>( ExtraVertInfluences->RequiredBones.GetData(), ExtraVertInfluences->RequiredBones.Num() );
	}

	#if WITH_EDITOR && WITH_D3D11_TESSELLATION
	if ( GRHIShaderPlatform == SP_PCD3D_SM5 )
	{
		TArray<FSoftSkinVertex> Vertices;
		LODModel.GetVertices( Vertices );

		FMultiSizeIndexContainerData IndexData;
		LODModel.MultiSizeIndexContainer.GetIndexBufferData( IndexData );

		FMultiSizeIndexContainerData AdjacencyIndexData;
		AdjacencyIndexData.bNeedsCPUAccess = IndexData.bNeedsCPUAccess;
		AdjacencyIndexData.bSetUpForInstancing = IndexData.bSetUpForInstancing;
		AdjacencyIndexData.DataTypeSize = IndexData.DataTypeSize;
		AdjacencyIndexData.NumVertsPerInstance = IndexData.NumVertsPerInstance;

		BuildSkeletalAdjacencyIndexBuffer( Vertices, LODModel.NumTexCoords, IndexData.Indices, AdjacencyIndexData.Indices );
		LODModel.AdjacencyMultiSizeIndexContainer.RebuildIndexBuffer( AdjacencyIndexData );
	}
	#endif // #if WITH_EDITOR && WITH_D3D11_TESSELLATION
#endif

	if( IsInGameThread() )
	{
		// Only update status if in the game thread.  When importing morph targets, this function can run in another thread
		GWarn->EndSlowTask();

	}

	// Only show these warnings if in the game thread.  When importing morph targets, this function can run in another thread and these warnings dont prevent the mesh from importing
	if( IsInGameThread() )
	{
		if (bHasMissingBoneSlots)
		{
			appMsgf( AMT_OK, LocalizeSecure( LocalizeUnrealEd("Error_SkeletalMeshHasMissingBoneSlots"), *GetName() ) );
		}

		if (bHasBadChunkBoneMapping)
		{
			appMsgf( AMT_OK, LocalizeSecure( LocalizeUnrealEd("Error_SkeletalMeshHasBadChunkBoneMapping"), *GetName() ) );
		}

		if (bHasMissingBoneMapping)
		{
			appMsgf( AMT_OK, LocalizeSecure( LocalizeUnrealEd("Error_SkeletalMeshHasMissingBoneMapping"), *GetName() ) );
		}

		if( bHasBadSections )
		{
			appMsgf( AMT_OK, LocalizeSecure( LocalizeUnrealEd("Error_SkeletalMeshHasBadSections"), *GetName() ) );
		}

		if (bTooManyVerts)
		{
			debugf(TEXT("Input mesh has too many vertices.  The generated mesh will be corrupt!"));
			appMsgf( AMT_OK,TEXT("Input mesh has too many vertices.  The generated mesh will be corrupt!  Consider adding extra materials to split up the source mesh into smaller chunks."));
		}
	}

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	return LODModel.ShadowIndices.Num() != 0;
#else
	return TRUE;
#endif
#else
	appErrorf(TEXT("Cannot call USkeletalMesh::CreateSkinningStreams on a console!"));
	return FALSE;
#endif
}


