/*=============================================================================
	UnSkeletalMesh.cpp: Unreal skeletal mesh and animation implementation.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "UnFaceFXSupport.h"
#include "EngineAnimClasses.h"
#include "EnginePhysicsClasses.h"
#include "ScenePrivate.h"
#include "GPUSkinVertexFactory.h"
#include "UnSkeletalMeshSorting.h"
#include "EngineSequenceClassesProfile.h"
#include "EngineInterpolationClasses.h"

#include "EngineMeshClasses.h"
#if WITH_APEX
#include "UnNovodexSupport.h"
#include "NvApexCommands.h"
#include "NvApexScene.h"
#include "NvApexRender.h"
#include <NxClothingAsset.h>
#endif

#if WITH_FACEFX_SDK
using namespace OC3Ent;
using namespace Face;
#endif

IMPLEMENT_CLASS(USkeletalMeshSocket);
IMPLEMENT_CLASS(ASkeletalMeshActor);
IMPLEMENT_CLASS(ASkeletalMeshCinematicActor);
IMPLEMENT_CLASS(ASkeletalMeshActorMAT);
IMPLEMENT_CLASS(ASkeletalMeshActorBasedOnExtremeContent);
IMPLEMENT_CLASS(ASkeletalMeshActorSpawnable);

/*-----------------------------------------------------------------------------
FSkeletalMeshVertexColorBuffer
-----------------------------------------------------------------------------*/

/**
 * Constructor
 */
FSkeletalMeshVertexColorBuffer::FSkeletalMeshVertexColorBuffer() 
:	VertexData(NULL),
	Data(NULL),
	Stride(0),
	NumVertices(0)
{

}

/**
 * Destructor
 */
FSkeletalMeshVertexColorBuffer::~FSkeletalMeshVertexColorBuffer()
{
	// clean up everything
	CleanUp();
}

/**
 * Assignment. Assumes that vertex buffer will be rebuilt 
 */

FSkeletalMeshVertexColorBuffer& FSkeletalMeshVertexColorBuffer::operator=(const FSkeletalMeshVertexColorBuffer& Other)
{
	VertexData = NULL;
	return *this;
}

/**
 * Copy Constructor
 */
FSkeletalMeshVertexColorBuffer::FSkeletalMeshVertexColorBuffer(const FSkeletalMeshVertexColorBuffer& Other)
:	VertexData(NULL),
	Data(NULL),
	Stride(0),
	NumVertices(0)
{

}

/**
 * @return text description for the resource type
 */
FString FSkeletalMeshVertexColorBuffer::GetFriendlyName() const
{
	return TEXT("Skeletal0-mesh vertex color buffer");
}

/** 
 * Delete existing resources 
 */
void FSkeletalMeshVertexColorBuffer::CleanUp()
{
	delete VertexData;
	VertexData = NULL;
}

/**
 * Initialize the RHI resource for this vertex buffer
 */
void FSkeletalMeshVertexColorBuffer::InitRHI()
{
	check(VertexData);
	FResourceArrayInterface* ResourceArray = VertexData->GetResourceArray();
	if( ResourceArray->GetResourceDataSize() > 0 )
	{
		VertexBufferRHI = RHICreateVertexBuffer( ResourceArray->GetResourceDataSize(), ResourceArray, RUF_Static );
	}
}

/**
 * Serializer for this class
 * @param Ar - archive to serialize to
 * @param B - data to serialize
 */
FArchive& operator<<( FArchive& Ar, FSkeletalMeshVertexColorBuffer& VertexBuffer )
{
	if( Ar.Ver() >= VER_ADDED_SKELETAL_MESH_VERTEX_COLORS )
	{
		if( Ar.IsLoading() )
		{
			VertexBuffer.AllocateData();
		}

		//Only allocate render resources if not running/cooking dedicated server
		UBOOL bShouldLoadVertexResources = Ar.IsLoading() && !GIsSeekFreePCServer;
		UBOOL bShouldSaveVertexResources = Ar.IsSaving() && (GCookingTarget != UE3::PLATFORM_WindowsServer);

		if ( bShouldLoadVertexResources || bShouldSaveVertexResources || Ar.IsCountingMemory() )
		{
			if( VertexBuffer.VertexData != NULL )
			{
				VertexBuffer.VertexData->Serialize( Ar );

				// update cached buffer info
				VertexBuffer.Data = VertexBuffer.VertexData->GetDataPointer();
				VertexBuffer.Stride = VertexBuffer.VertexData->GetStride();
				VertexBuffer.NumVertices = VertexBuffer.VertexData->GetNumVertices();
			}
		}
	}

	return Ar;
}

/**
 * Initializes the buffer with the given vertices.
 * @param InVertices - The vertices to initialize the buffer with.
 */
void FSkeletalMeshVertexColorBuffer::Init( const TArray<FSoftSkinVertex>& InVertices )
{
	// Allocate new data
	AllocateData();

	// Resize the buffer to hold enough data for all passed in vertices
	VertexData->ResizeBuffer( InVertices.Num() );

	Data = VertexData->GetDataPointer();
	Stride = VertexData->GetStride();
	NumVertices = VertexData->GetNumVertices();

	// Copy color info from each vertex
	for( INT VertIdx=0; VertIdx < InVertices.Num(); ++VertIdx )
	{
		const FSoftSkinVertex& SrcVertex = InVertices(VertIdx);
		SetColor(VertIdx,SrcVertex.Color);
	}
}

/** 
 * Allocates the vertex data storage type. 
 */
void FSkeletalMeshVertexColorBuffer::AllocateData()
{
	CleanUp();

	// only set vertex data as CPU accessible on PS3 since we can read directly from local mem (although slow)
	// otherwise treat as CPU accessible since the vertex data must persist for mesh constructioning
#if PS3
	const UBOOL bNeedsCPUAccess = GSystemSettings.bForceCPUAccessToGPUSkinVerts;
#else
	const UBOOL bNeedsCPUAccess = TRUE;
#endif

	VertexData = new TSkeletalMeshVertexData<FGPUSkinVertexColor>(bNeedsCPUAccess);
}

/*-----------------------------------------------------------------------------
	FSoftSkinVertex
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	FRigidSkinVertex
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	FSkeletalMeshVertexInfluences
-----------------------------------------------------------------------------*/

/**
 * Initialize the RHI resource for this vertex buffer
 */
void FSkeletalMeshVertexInfluences::InitRHI()
{
	if(Influences.GetResourceDataSize() > 0)
	{
		// Create the vertex buffer.
		VertexBufferRHI = RHICreateVertexBuffer(Influences.GetResourceDataSize(), &Influences, RUF_Static);
	}
}

/*-----------------------------------------------------------------------------
	FMultiSizeIndexBuffer
-------------------------------------------------------------------------------*/
/**
 * Initialize the index buffer's render resources.
 */
/**
 * Releases the index buffer's render resources.
 */	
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
 * Repopulates the index buffer
 */
void FMultiSizeIndexContainer::RebuildIndexBuffer( const FMultiSizeIndexContainerData& InData )
{
	if( IndexBuffer )
	{
		delete IndexBuffer;
	}
	DataTypeSize = InData.DataTypeSize;
	NeedsCPUAccess = InData.bNeedsCPUAccess;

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

	if( InData.bSetUpForInstancing )
	{
		IndexBuffer->SetupForInstancing( InData.NumVertsPerInstance, 0 );
	}

	CopyIndexBuffer( InData.Indices );
}

/**
 * Returns a 32 bit version of the index buffer
 */
void FMultiSizeIndexContainer::GetIndexBuffer( TArray<DWORD>& OutArray ) const
{
	check( IndexBuffer );

	OutArray.Reset();
	INT NumIndices = IndexBuffer->Num();
	OutArray.Add( NumIndices );

	for (INT I = 0; I < NumIndices; ++I)
	{
		OutArray(I) = IndexBuffer->Get(I);
	}
}

/**
 * Populates the index buffer with a new set of indices
 */
void FMultiSizeIndexContainer::CopyIndexBuffer(const TArray<DWORD>& NewArray)
{
	check( IndexBuffer );

	// On console the resource arrays can't have items added directly to them
#if CONSOLE
	if (DataTypeSize == sizeof(WORD))
	{
		TArray<WORD> WordArray;
		for (INT i = 0; i < NewArray.Num(); ++i)
		{
			WordArray.AddItem((WORD)NewArray(i));
		}

		((FRawStaticIndexBuffer16or32<WORD>*)IndexBuffer)->AssignNewBuffer(WordArray);
	}
	else
	{
		((FRawStaticIndexBuffer16or32<DWORD>*)IndexBuffer)->AssignNewBuffer(NewArray);
	}
#else
	IndexBuffer->Empty();
	for (INT i = 0; i < NewArray.Num(); ++i)
	{
		IndexBuffer->AddItem(NewArray(i));
	}
#endif
}

#if WITH_EDITOR
/**
 * Retrieves index buffer related data
 */
void FMultiSizeIndexContainer::GetIndexBufferData( FMultiSizeIndexContainerData& OutData ) const
{
	OutData.DataTypeSize = DataTypeSize;
	OutData.bNeedsCPUAccess = NeedsCPUAccess;
	OutData.NumVertsPerInstance = IndexBuffer->GetNumVertsPerInstance();
	OutData.bSetUpForInstancing = IndexBuffer->GetSetupForInstancing();
	
	GetIndexBuffer( OutData.Indices );
}

FMultiSizeIndexContainer::FMultiSizeIndexContainer(const FMultiSizeIndexContainer& Other)
: NeedsCPUAccess(FALSE)
, DataTypeSize(sizeof(WORD))
, IndexBuffer(NULL)
{
	// Cant copy this index buffer.  Delete the index buffer type.
	// assumes it will be rebuilt later
	IndexBuffer = NULL;
}

FMultiSizeIndexContainer& FMultiSizeIndexContainer::operator=(const FMultiSizeIndexContainer& Buffer)
{
	// Cant copy this index buffer.  Delete the index buffer type.
	// assumes it will be rebuilt later
	if( IndexBuffer )
	{
		delete IndexBuffer;
		IndexBuffer = NULL;
	}

	return *this;
}
#endif

#if WITH_EDITORONLY_DATA
void FMultiSizeIndexContainer::StripData()
{
	if ( IndexBuffer )
	{
		delete IndexBuffer;
		IndexBuffer = NULL;
	}
	DataTypeSize = sizeof(WORD);
}
#endif // #if WITH_EDITORONLY_DATA

/*-----------------------------------------------------------------------------
	FStaticLODModel
-----------------------------------------------------------------------------*/

/**
* Initialize the LOD's render resources.
*
* @param Parent Parent mesh
*/
/**
* Releases the LOD's render resources.
*/
/**
* Utility function for returning total number of faces in this LOD. 
*/
/** 
 *	Utility for finding the chunk that a particular vertex is in.
 */
void FStaticLODModel::GetChunkAndSkinType(INT InVertIndex, INT& OutChunkIndex, INT& OutVertIndex, UBOOL& bOutSoftVert) const
{
	OutChunkIndex = 0;
	OutVertIndex = 0;
	bOutSoftVert = FALSE;

	INT VertCount = 0;

	// Iterate over each chunk
	for(INT ChunkCount = 0; ChunkCount < Chunks.Num(); ChunkCount++)
	{
		const FSkelMeshChunk& Chunk = Chunks(ChunkCount);
		OutChunkIndex = ChunkCount;

		// Is it in Rigid vertex range?
		if(InVertIndex < VertCount + Chunk.GetNumRigidVertices())
		{
			OutVertIndex = InVertIndex - VertCount;
			bOutSoftVert = FALSE;
			return;
		}
		VertCount += Chunk.GetNumRigidVertices();

		// Is it in Soft vertex range?
		if(InVertIndex < VertCount + Chunk.GetNumSoftVertices())
		{
			OutVertIndex = InVertIndex - VertCount;
			bOutSoftVert = TRUE;
			return;
		}
		VertCount += Chunk.GetNumSoftVertices();
	}

	// InVertIndex should always be in some chunk!
	//check(FALSE);
	return;
}


/**
* Sort the triangles in the LODmodel
*
* @param ETriangleSortOption NewTriangleSorting new sorting method
*/
void FStaticLODModel::SortTriangles( USkeletalMesh* SkelMesh, INT SectionIndex, ETriangleSortOption NewTriangleSorting )
{
#if WITH_EDITOR
	FSkelMeshSection& Section = Sections(SectionIndex);
	if( NewTriangleSorting == Section.TriangleSorting )
	{
		return;
	}

	if( NewTriangleSorting == TRISORT_CustomLeftRight )
	{
		// Make a second copy of index buffer data for this section
		INT NumNewIndices = Section.NumTriangles*3;
		MultiSizeIndexContainer.GetIndexBuffer()->Insert(Section.BaseIndex, NumNewIndices);
		appMemcpy( MultiSizeIndexContainer.GetIndexBuffer()->GetPointerTo(Section.BaseIndex), MultiSizeIndexContainer.GetIndexBuffer()->GetPointerTo(Section.BaseIndex+NumNewIndices), NumNewIndices*MultiSizeIndexContainer.GetDataTypeSize() );

		// Fix up BaseIndex for indices in other sections
		for( INT OtherSectionIdx = 0; OtherSectionIdx < Sections.Num(); OtherSectionIdx++ )
		{
			if( Sections(OtherSectionIdx).BaseIndex > Section.BaseIndex )
			{
				Sections(OtherSectionIdx).BaseIndex += NumNewIndices;
			}
		}
	}
	else if( Section.TriangleSorting == TRISORT_CustomLeftRight )
	{
		// Remove the second copy of index buffer data for this section
		INT NumRemovedIndices = Section.NumTriangles*3;
		MultiSizeIndexContainer.GetIndexBuffer()->Remove(Section.BaseIndex, NumRemovedIndices);
		// Fix up BaseIndex for indices in other sections
		for( INT OtherSectionIdx = 0; OtherSectionIdx < Sections.Num(); OtherSectionIdx++ )
		{
			if( Sections(OtherSectionIdx).BaseIndex > Section.BaseIndex )
			{
				Sections(OtherSectionIdx).BaseIndex -= NumRemovedIndices;
			}
		}
	}

	TArray<FSoftSkinVertex> Vertices;
	GetVertices(Vertices);

	switch( NewTriangleSorting )
	{
	case TRISORT_None:
		{
			TArray<DWORD> Indices;
			MultiSizeIndexContainer.GetIndexBuffer( Indices );
			SortTriangles_None( SkelMesh, Section.NumTriangles, &Vertices(0), Indices.GetData() + Section.BaseIndex );
			MultiSizeIndexContainer.CopyIndexBuffer( Indices );
		}
		break;
	case TRISORT_CenterRadialDistance:
		{
			TArray<DWORD> Indices;
			MultiSizeIndexContainer.GetIndexBuffer( Indices );
			SortTriangles_CenterRadialDistance( SkelMesh, Section.NumTriangles, &Vertices(0), Indices.GetData() + Section.BaseIndex );
			MultiSizeIndexContainer.CopyIndexBuffer( Indices );
		}
		break;
	case TRISORT_Random:
		{
			TArray<DWORD> Indices;
			MultiSizeIndexContainer.GetIndexBuffer( Indices );
			SortTriangles_Random( Section.NumTriangles, &Vertices(0), Indices.GetData() + Section.BaseIndex );
			MultiSizeIndexContainer.CopyIndexBuffer( Indices );
		}
		break;
	case TRISORT_MergeContiguous:
		{
			TArray<DWORD> Indices;
			MultiSizeIndexContainer.GetIndexBuffer( Indices );
			SortTriangles_MergeContiguous( Section.NumTriangles, NumVertices, &Vertices(0), Indices.GetData() + Section.BaseIndex );
			MultiSizeIndexContainer.CopyIndexBuffer( Indices );
		}
		break;
	}

	Section.TriangleSorting = NewTriangleSorting;

	// With the triangle sorting all updated, make sure the alternate vertex influence
	// weight sets are updated as well (they're maintained separately)
	UpdateTriangleSortingForAltVertexInfluences();
#endif
}

/**
 * Ensures triangle sorting modes and base indices are set up properly for alternate vertex blend weights
 */
void FStaticLODModel::UpdateTriangleSortingForAltVertexInfluences()
{
	for( INT AltVertexInfluenceIndex = 0; AltVertexInfluenceIndex < VertexInfluences.Num(); AltVertexInfluenceIndex++ )
	{
		FSkeletalMeshVertexInfluences& AltVertexInfluences = VertexInfluences(AltVertexInfluenceIndex);
		AltVertexInfluences.CustomLeftRightSectionMap.Empty();
		AltVertexInfluences.CustomLeftRightSectionMap.Add(AltVertexInfluences.Sections.Num());

		// Fix up any mismatch in the TriangleSorting between LODInfo and Section for alternate blend weights
		for( INT AltSectionIndex = 0; AltSectionIndex < AltVertexInfluences.Sections.Num(); AltSectionIndex++ )
		{
			// Update the mapping between alternate weighting sections and regular sections when custom triangle
			// sorting is used. This mapping is intentionally not serialized and will always need to be setup on
			// PostLoad. Here, initialize the custom section mapping to an identity value.
			AltVertexInfluences.CustomLeftRightSectionMap(AltSectionIndex) = AltSectionIndex;

			FSkelMeshSection& AltSkelMeshSection = AltVertexInfluences.Sections(AltSectionIndex);
			for( INT SectionIndex = 0; SectionIndex < Sections.Num(); SectionIndex++ )
			{
				FSkelMeshSection& SkelMeshSection = Sections(SectionIndex);
				if( AltSkelMeshSection.MaterialIndex == SkelMeshSection.MaterialIndex )
				{
					// Ensure that the triangle sorting modes match
					if( AltSkelMeshSection.TriangleSorting != SkelMeshSection.TriangleSorting )
					{
						// If the alternate mode's triangle sorting is out of date and either the new
						// value or the old one is custom left/right, then we need to fix up
						// BaseIndex values as well
						if( SkelMeshSection.TriangleSorting == TRISORT_CustomLeftRight )
						{
							// New mode will be CustomLeftRight, adjust up
							INT IndexDiff = SkelMeshSection.NumTriangles * 3;
							for (INT AltSectionIdx = 0; AltSectionIdx < AltVertexInfluences.Sections.Num(); ++AltSectionIdx)
							{
								if (AltVertexInfluences.Sections(AltSectionIdx).BaseIndex > AltSkelMeshSection.BaseIndex)
								{
									AltVertexInfluences.Sections(AltSectionIdx).BaseIndex += IndexDiff;
								}
							}
						}
						else if( AltSkelMeshSection.TriangleSorting == TRISORT_CustomLeftRight )
						{
							// Old mode was CustomLeftRight, adjust down
							INT IndexDiff = AltSkelMeshSection.NumTriangles * 3;
							for (INT AltSectionIdx = 0; AltSectionIdx < AltVertexInfluences.Sections.Num(); ++AltSectionIdx)
							{
								if (AltVertexInfluences.Sections(AltSectionIdx).BaseIndex > AltSkelMeshSection.BaseIndex)
								{
									AltVertexInfluences.Sections(AltSectionIdx).BaseIndex -= IndexDiff;
								}
							}
						}

						// Finally, update the sort mode
						AltSkelMeshSection.TriangleSorting = SkelMeshSection.TriangleSorting;
					}
					// Update the custom section mapping if necessary
					if( AltSkelMeshSection.TriangleSorting == TRISORT_CustomLeftRight )
					{
						AltVertexInfluences.CustomLeftRightSectionMap(AltSectionIndex) = SectionIndex;
					}

					// Only need to match on the material one time
					break;
				}
			}
		}
	}
}

/*-----------------------------------------------------------------------------
FStaticMeshSourceData
-----------------------------------------------------------------------------*/

FSkeletalMeshSourceData::FSkeletalMeshSourceData() : LODModel( NULL )
{
}

FSkeletalMeshSourceData::~FSkeletalMeshSourceData()
{
	delete LODModel;
	LODModel = NULL;
}

#if WITH_EDITOR

/** Initialize from static mesh render data. */
void FSkeletalMeshSourceData::Init( const USkeletalMesh* SkeletalMesh, FStaticLODModel& InLODModel )
{
	check( LODModel == NULL );

	/** If the LOD model has alternate bone weightings, they need to be released before the LOD model can be copied. */
	UBOOL bHasInitializedAlternateWeightings = FALSE;
	const INT VertexInfluenceCount = InLODModel.VertexInfluences.Num();
	for ( INT VertexInfluenceIndex = 0; VertexInfluenceIndex < VertexInfluenceCount; ++VertexInfluenceIndex )
	{
		FSkeletalMeshVertexInfluences& VertexInfluences = InLODModel.VertexInfluences( VertexInfluenceIndex );
		if ( VertexInfluences.IsInitialized() )
		{
			bHasInitializedAlternateWeightings = TRUE;
			BeginReleaseResource( &VertexInfluences );
		}
	}
	
	if ( bHasInitializedAlternateWeightings )
	{
		FlushRenderingCommands();
	}

	/** Bulk data arrays need to be locked before a copy can be made. */
	InLODModel.RawPointIndices.Lock( LOCK_READ_ONLY );
	InLODModel.LegacyRawPointIndices.Lock( LOCK_READ_ONLY );

	/** Allocate a new LOD model to hold the data and copy everything over. */
	LODModel = new FStaticLODModel();
	*LODModel = InLODModel;

	/** Unlock the arrays as the copy has been made. */
	InLODModel.RawPointIndices.Unlock();
	InLODModel.LegacyRawPointIndices.Unlock();

	/** The index buffer needs to be rebuilt on copy. */
	FMultiSizeIndexContainerData IndexBufferData;
	InLODModel.MultiSizeIndexContainer.GetIndexBufferData( IndexBufferData );
	LODModel->MultiSizeIndexContainer.RebuildIndexBuffer( IndexBufferData );

	/** Vertex buffers also need to be rebuilt. Source data is always stored with full precision position data. */
	LODModel->BuildVertexBuffers( SkeletalMesh, FALSE );

	/** If the LOD model had initialized alternate bone weightings, reinitialize them now. */
	if ( bHasInitializedAlternateWeightings )
	{
		for ( INT VertexInfluenceIndex = 0; VertexInfluenceIndex < VertexInfluenceCount; ++VertexInfluenceIndex )
		{
			FSkeletalMeshVertexInfluences& VertexInfluences = InLODModel.VertexInfluences( VertexInfluenceIndex );
			check( VertexInfluences.IsInitialized() == FALSE );
			BeginInitResource( &VertexInfluences );
		}
		FlushRenderingCommands();
	}
}

#endif // #if WITH_EDITOR

#if WITH_EDITORONLY_DATA

/** Free source data. */
void FSkeletalMeshSourceData::Clear()
{
	delete LODModel;
	LODModel = NULL;
}

#endif // #if WITH_EDITORONLY_DATA

/** Serialization. */
void FSkeletalMeshSourceData::Serialize( FArchive& Ar, USkeletalMesh* SkeletalMesh )
{
	if ( Ar.Ver() >= VER_SKELETAL_MESH_SIMPLIFICATION )
	{
		if ( Ar.IsLoading() )
		{
			UBOOL bHaveSourceData = FALSE;
			Ar << bHaveSourceData;
			if ( bHaveSourceData )
			{
				check( LODModel == NULL );
				LODModel = new FStaticLODModel();
				LODModel->Serialize( Ar, SkeletalMesh, INDEX_NONE );
			}
		}
		else
		{
			UBOOL bHaveSourceData = IsInitialized();
			Ar << bHaveSourceData;
			if ( bHaveSourceData )
			{
				LODModel->Serialize( Ar, SkeletalMesh, INDEX_NONE );
			}
		}
	}
}

/*-----------------------------------------------------------------------------
USkeletalMesh
-----------------------------------------------------------------------------*/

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

/*-----------------------------------------------------------------------------
	USkeletalMesh
-----------------------------------------------------------------------------*/

/**
* Initialize the mesh's render resources.
*/
/**
* Releases the mesh's render resources.
*/
IMPLEMENT_COMPARE_CONSTREF( FLOAT, UnSkeletalMesh, { return (B - A) > 0 ? 1 : -1 ; } )

/**
 * Returns the scale dependent texture factor used by the texture streaming code.	
 *
 * @param RequestedUVIndex UVIndex to look at
 * @return scale dependent texture factor
 */
FLOAT USkeletalMesh::GetStreamingTextureFactor( INT RequestedUVIndex )
{
	check(RequestedUVIndex >= 0);
	check(RequestedUVIndex < MAX_TEXCOORDS);

	// If the streaming texture factor cache doesn't have the right number of entries, it needs to be updated.
	if(CachedStreamingTextureFactors.Num() != MAX_TEXCOORDS)
	{
		if(!CONSOLE)
		{
			// Reset the cached texture factors.
			CachedStreamingTextureFactors.Empty(MAX_TEXCOORDS);
			CachedStreamingTextureFactors.AddZeroed(MAX_TEXCOORDS);

			FStaticLODModel& LODModel = LODModels(0);
			INT NumTotalTriangles = LODModel.GetTotalFaces();

			TArray<FLOAT> TexelRatios[MAX_TEXCOORDS];
			FLOAT MaxTexelRatio = 0.0f;
			for(INT UVIndex = 0;UVIndex < MAX_TEXCOORDS;UVIndex++)
			{
				TexelRatios[UVIndex].Empty( NumTotalTriangles );
			}

			for( INT SectionIndex = 0; SectionIndex < LODModel.Sections.Num();SectionIndex++ )
			{
				FSkelMeshSection& Section = LODModel.Sections(SectionIndex);
				TArray<DWORD> Indices;
				LODModel.MultiSizeIndexContainer.GetIndexBuffer( Indices );

				const DWORD* SrcIndices = Indices.GetData() + Section.BaseIndex;
				DWORD NumTriangles = Section.NumTriangles;

				// Figure out Unreal unit per texel ratios.
				for (DWORD TriangleIndex=0; TriangleIndex < NumTriangles; TriangleIndex++ )
				{
					//retrieve indices
					DWORD Index0 = SrcIndices[TriangleIndex*3];
					DWORD Index1 = SrcIndices[TriangleIndex*3+1];
					DWORD Index2 = SrcIndices[TriangleIndex*3+2];

					const FVector Pos0 = LODModel.VertexBufferGPUSkin.GetVertexPosition(Index0);
					const FVector Pos1 = LODModel.VertexBufferGPUSkin.GetVertexPosition(Index1);
					const FVector Pos2 = LODModel.VertexBufferGPUSkin.GetVertexPosition(Index2);
					FLOAT L1 = (Pos0 - Pos1).Size();
					FLOAT L2 = (Pos0 - Pos2).Size();

					INT NumUVs = LODModel.NumTexCoords;
					for(INT UVIndex = 0;UVIndex < Min(NumUVs,(INT)MAX_TEXCOORDS);UVIndex++)
					{
						const FVector2D UV0 = LODModel.VertexBufferGPUSkin.GetVertexUV(Index0, UVIndex);
						const FVector2D UV1 = LODModel.VertexBufferGPUSkin.GetVertexUV(Index1, UVIndex);
						const FVector2D UV2 = LODModel.VertexBufferGPUSkin.GetVertexUV(Index2, UVIndex);

						FLOAT T1 = (UV0 - UV1).Size();
						FLOAT T2 = (UV0 - UV2).Size();

						if( Abs(T1 * T2) > Square(SMALL_NUMBER) )
						{
							const FLOAT TexelRatio = Max( L1 / T1, L2 / T2 );
							TexelRatios[UVIndex].AddItem( TexelRatio );

							// Update max texel ratio
							if( TexelRatio > MaxTexelRatio )
							{
								MaxTexelRatio = TexelRatio;
							}
						}
					}
				}

				for(INT UVIndex = 0;UVIndex < MAX_TEXCOORDS;UVIndex++)
				{
					if( TexelRatios[UVIndex].Num() )
					{
						// Disregard upper 75% of texel ratios.
						// This is to ignore backfacing surfaces or other non-visible surfaces that tend to map a small number of texels to a large surface.
						Sort<USE_COMPARE_CONSTREF(FLOAT,UnSkeletalMesh)>( &(TexelRatios[UVIndex](0)), TexelRatios[UVIndex].Num() );
						FLOAT TexelRatio = TexelRatios[UVIndex]( appTrunc(TexelRatios[UVIndex].Num() * 0.75f) );
						if ( UVIndex == 0 )
						{
							TexelRatio *= StreamingDistanceMultiplier;
						}
						CachedStreamingTextureFactors(UVIndex) = TexelRatio;
					}
				}
			}
		}
		else
		{
			// Streaming texture factors cannot be computed on consoles, since the raw data has been cooked out.
			debugfSuppressed( TEXT("USkeletalMesh::GetStreamingTextureFactor is being called on the console which is slow.  You need to resave the map to have the editor precalculate the StreamingTextureFactor for:  %s  Please resave your map. If you are calling this directly then we just return 0.0f instead of appErrorfing"), *GetFullName() );
			return 0.0f;
		}		
	}

	return CachedStreamingTextureFactors(RequestedUVIndex);
}

/**
 * Operator for MemCount only
 */
/** 
* Some property has changed so cleanup resources
*
* @param	PropertyAboutToChange - property that is changing
*/
/** 
* Some property has changed so recreate resources
*
* @param	PropertyAboutToChange - property that changed
*/
/** 
 * This object wants to be destroyed so cleanup the rendering resources 
 */
/**
 * Check for asynchronous resource cleanup completion
 *
 * @return	TRUE if the rendering resources have been released
 */
/**
* Verify SkeletalMeshLOD is set up correctly	
*/
void USkeletalMesh::DebugVerifySkeletalMeshLOD()
{
	// if LOD do not have displayfactor set up correctly
	if (LODInfo.Num() > 1)
	{
		for(INT i=1; i<LODInfo.Num(); i++)
		{
			if (LODInfo(i).DisplayFactor <= 0.1f)
			{
				// too small
				debugf(NAME_Warning, TEXT("SkelMeshLOD (%s) : DisplayFactor for LOD %d may be too small (%0.5f)"), *GetPathName(), i, LODInfo(i).DisplayFactor);
			}
		}
	}
	else
	{
		// no LODInfo
		debugf(NAME_Warning, TEXT("SkelMeshLOD (%s) : LOD does not exist"), *GetPathName());
	}
}
/** Called when object is duplicated - avoid duplicate GUIDs  */
/**
 * Used by various commandlets to purge editor only and platform-specific data from various objects
 * 
 * @param PlatformsToKeep Platforms for which to keep platform-specific data
 * @param bStripLargeEditorData If TRUE, data used in the editor, but large enough to bloat download sizes, will be removed
 */
/** 
 *	Find a socket object in this SkeletalMesh by name. 
 *	Entering NAME_None will return NULL. If there are multiple sockets with the same name, will return the first one.
 */
USkeletalMeshSocket* USkeletalMesh::FindSocket(FName InSocketName)
{
	if(InSocketName == NAME_None)
	{
		return NULL;
	}

	for(INT i=0; i<Sockets.Num(); i++)
	{
		USkeletalMeshSocket* Socket = Sockets(i);
		if(Socket && Socket->SocketName == InSocketName)
		{
			return Socket;
		}
	}

	return NULL;
}

/** 
* GetRefPoseMatrix 
*/
void USkeletalMesh::InitClothingLod()
{
#if WITH_APEX
	TArray<INT> OldClothingAssetIndex;
	OldClothingAssetIndex.Reserve(ClothingAssets.Num());
	for(INT i = 0; i < ClothingAssets.Num(); ++i)
	{
		if(ClothingAssets(i) != NULL)
		{
			const FStaticLODModel& LODModel = LODModels(0);
			for(INT SectionIndex = 0;SectionIndex < LODModel.Sections.Num();SectionIndex++)
			{
				if(LODModel.Sections(SectionIndex).MaterialIndex == i)
				{
					OldClothingAssetIndex.AddItem(SectionIndex);
					break;
				}
			}
		}
	}
	
	ClothingAssets.RemoveItem(NULL);
	// Add Clothing Asset Info
	if(ClothingLodMap.Num() < ClothingAssets.Num())
	{
		// If the newest clothing asset to be added didn't have a compatible material index remove it
		while ( OldClothingAssetIndex.Num() < ClothingAssets.Num() )
		{
			UApexClothingAsset* ClothingAsset = ClothingAssets(ClothingAssets.Num() - 1);
			warnf(TEXT("Clothing Asset %s doesn't have a matching MaterialIndex for this index (%d), removed"), *ClothingAsset->GetName(), ClothingAssets.Num() - 1);
			ClothingAssets.Remove(ClothingAssets.Num() - 1);
		}
		if(ClothingLodMap.Num() < ClothingAssets.Num())
		{
			// Reserve the number of graphical LOD for this asset
			ClothingLodMap.Reserve(ClothingAssets.Num());
	
			// For each clothing asset
			for(INT ClothingAssetIdx = ClothingLodMap.Num(); ClothingAssetIdx<ClothingAssets.Num(); ++ClothingAssetIdx)
			{
				UApexClothingAsset* ClothingAsset = ClothingAssets(ClothingAssetIdx);	
				NxClothingAsset* ApexClothingAsset = static_cast<NxClothingAsset*>(ClothingAsset->MApexAsset->GetNxApexAsset());
				const INT NumOfGraphicalLOD = (INT)ApexClothingAsset->getNumGraphicalLodLevels();
				check(NumOfGraphicalLOD>0);
				// Add the number of graphical LOD for this asset
				ClothingLodMap.AddItem(FApexClothingAssetInfo(NumOfGraphicalLOD, ClothingAsset->GetFName()));
				// For each graphical lod
				for(INT LODIdx=0; LODIdx<NumOfGraphicalLOD; ++LODIdx)
				{  
					const NxRenderMeshAsset* RenderMeshAsset = ApexClothingAsset->getRenderMeshAsset(LODIdx);
					INT NumOfSubmeshes =  RenderMeshAsset->getSubmeshCount();
					// Add the number of submeshes for this graphical LOD
					ClothingLodMap(ClothingAssetIdx).ClothingLODInfo.AddItem(FApexClothingLodInfo(NumOfSubmeshes));
					// Initialize each submesh
					ClothingLodMap(ClothingAssetIdx).ClothingLODInfo(LODIdx).ClothingSectionInfo.Empty(NumOfSubmeshes);
					for(INT SubmeshIdx=0; SubmeshIdx<NumOfSubmeshes; ++SubmeshIdx)
					{
						INT SectionIndex = SubmeshIdx + OldClothingAssetIndex(ClothingAssetIdx);
						ClothingLodMap(ClothingAssetIdx).ClothingLODInfo(LODIdx).ClothingSectionInfo.AddItem(SectionIndex);
					}
				}
			}
		}
	}
	// Remove Clothing Asset Info
	else if(ClothingLodMap.Num() > ClothingAssets.Num())
	{
		INT i = 0;
		UBOOL bRemovedAssetFound = FALSE;
		for( i = 0; i < ClothingAssets.Num(); ++i)
		{
			if(ClothingAssets(i)->GetFName().Compare(ClothingLodMap(i).ClothingAssetName) != 0)
			{
				bRemovedAssetFound = TRUE;
				ClothingLodMap.Remove(i);
				break;
			}
		}
		if(!bRemovedAssetFound)
		{
			 ClothingLodMap.Pop();
		}	
	}
	// Update Clothing Asset Info
	else
	{
		for(INT i = 0; i < ClothingAssets.Num(); ++i)
		{
			ClothingLodMap(i).ClothingAssetName  = ClothingAssets(i)->GetFName();
		}
	}
	ClothingAssets.AddZeroed();
#endif
}
/*-----------------------------------------------------------------------------
USkeletalMeshSocket
-----------------------------------------------------------------------------*/

/** 
* Utility that returns the current matrix for this socket. Returns false if socket was not valid (bone not found etc) 
*/
UBOOL USkeletalMeshSocket::GetSocketMatrix(FMatrix& OutMatrix, class USkeletalMeshComponent* SkelComp) const
{
	INT BoneIndex = SkelComp->MatchRefBone(BoneName);
	if(BoneIndex != INDEX_NONE)
	{
		FMatrix BoneMatrix = SkelComp->GetBoneMatrix(BoneIndex);
		FRotationTranslationMatrix RelSocketMatrix( RelativeRotation, RelativeLocation );
		OutMatrix = RelSocketMatrix * BoneMatrix;
		return TRUE;
	}

	return FALSE;
}

/** 
*	Utility that returns the current matrix for this socket with an offset. Returns false if socket was not valid (bone not found etc) 
 *	
 *	@param	OutMatrix		The resulting socket matrix
 *	@param	SkelComp		The skeletal mesh component that the socket comes from
 *	@param	InOffset		The additional offset to apply to the socket location
 *	@param	InRotation		The additional rotation to apply to the socket rotation
 *
 *	@return	UBOOL			TRUE if successful, FALSE if not
 */
UBOOL USkeletalMeshSocket::GetSocketMatrixWithOffset(FMatrix& OutMatrix, class USkeletalMeshComponent* SkelComp, const FVector& InOffset, const FRotator& InRotation) const
{
	INT BoneIndex = SkelComp->MatchRefBone(BoneName);
	if(BoneIndex != INDEX_NONE)
	{
		FMatrix BoneMatrix = SkelComp->GetBoneMatrix(BoneIndex);
		FRotationTranslationMatrix RelSocketMatrix(RelativeRotation, RelativeLocation);
		FRotationTranslationMatrix RelOffsetMatrix(InRotation, InOffset);
		OutMatrix = RelOffsetMatrix * RelSocketMatrix * BoneMatrix;
		return TRUE;
	}

	return FALSE;
}

/** 
 *	Utility that returns the current position of this socket with an offset. Returns false if socket was not valid (bone not found etc)
 *	
 *	@param	OutPosition		The resulting position
 *	@param	SkelComp		The skeletal mesh component that the socket comes from
 *	@param	InOffset		The additional offset to apply to the socket location
 *	@param	InRotation		The additional rotation to apply to the socket rotation
 *
 *	@return	UBOOL			TRUE if successful, FALSE if not
 */
UBOOL USkeletalMeshSocket::GetSocketPositionWithOffset(FVector& OutPosition, class USkeletalMeshComponent* SkelComp, const FVector& InOffset, const FRotator& InRotation) const
{
	INT BoneIndex = SkelComp->MatchRefBone(BoneName);
	if(BoneIndex != INDEX_NONE)
	{
		FMatrix BoneMatrix = SkelComp->GetBoneMatrix(BoneIndex);
		FRotationTranslationMatrix RelSocketMatrix(RelativeRotation, RelativeLocation);
		FRotationTranslationMatrix RelOffsetMatrix(InRotation, InOffset);
		FMatrix SocketMatrix = RelOffsetMatrix * RelSocketMatrix * BoneMatrix;
		OutPosition = SocketMatrix.GetOrigin();
		return TRUE;
	}

	return FALSE;
}

/*-----------------------------------------------------------------------------
	ASkeletalMeshActor
-----------------------------------------------------------------------------*/

//@compatibility
void ASkeletalMeshActor::PostLoad()
{
	if (GetLinker() && GetLinker()->Ver() < VER_REMOVED_DEFAULT_SKELETALMESHACTOR_COLLISION)
	{
		bCollideActors = bCollideActors_OldValue_DEPRECATED;
	}

	Super::PostLoad();
}

/** Updates controls based on ControlTargets array. */
void ASkeletalMeshActor::TickSpecial(FLOAT DeltaSeconds)
{
	Super::TickSpecial(DeltaSeconds);

	// Iterate over ControlTargets array
	for(INT i=0; i<ControlTargets.Num(); i++)
	{
		// Check we have valid name and actor
		if(ControlTargets(i).ControlName != NAME_None && ControlTargets(i).TargetActor)
		{
			// Find the control
			USkelControlBase* Control = SkeletalMeshComponent->FindSkelControl(ControlTargets(i).ControlName);
			if(Control)
			{
				// If found, update location
				Control->SetControlTargetLocation(ControlTargets(i).TargetActor->Location);
			}
		}
	}
}

/** Override ForceUpdateComponents so we don't update the SkeletalMeshComponent (which is the CollisionComponent) every MoveActor call.  */
void ASkeletalMeshActor::ForceUpdateComponents(UBOOL bCollisionUpdate,UBOOL bTransformOnly)
{
	MarkComponentsAsDirty(bTransformOnly);

	// bCollisionUpdate is TRUE when this is called from MoveActor - normally we just want to update the 'important' CollisionComponent
	// But for SkeletalMeshActors (without physics) we don't really care - so skip updating any components if its a 'collision update'
	if( !bCollisionUpdate || SkeletalMeshComponent->bHasPhysicsAssetInstance || SkeletalMeshComponent->bEnableClothSimulation)
	{
		ConditionalUpdateComponents(bCollisionUpdate);
	}
}

/*  VerifyAnimationMatchSkeletalMesh: 
 *  Verify Animation Matches to SkeletalMesh it's about to play
 *  Since for Matinee, it's hard to verify if animation it's playing matches to the skeletalmesh
 *  This function verifies and make sure # of bone tracks matches to the skeletalmesh ref pose tracks.
 *  If you skip this check, and if it doesn't match, you'll have crash later on when playing
 *  To prevent crash, adding this verification process
 */
 // Base Version
UBOOL VerifyAnimationMatchSkeletalMesh(UAnimSet * AnimSet, USkeletalMesh * SkeletalMesh)
{
	if ( AnimSet && SkeletalMesh )
	{
		INT AnimLinkupIndex = AnimSet->GetMeshLinkupIndex( SkeletalMesh );

		if ( AnimLinkupIndex == INDEX_NONE || AnimLinkupIndex >= AnimSet->LinkupCache.Num() || SkeletalMesh->SkelMeshRUID == 0 )
		{
			debugf(NAME_Warning, TEXT("[%s:%s] Animation Link up missing"), *SkeletalMesh->GetName(), *AnimSet->GetName());
			return FALSE;
		}

		FAnimSetMeshLinkup* AnimLinkup = &AnimSet->LinkupCache(AnimLinkupIndex);

		if( AnimLinkup->BoneToTrackTable.Num() != SkeletalMesh->RefSkeleton.Num() )
		{
			debugf(NAME_Warning, TEXT("[%s:%s] Animation does not work with the skeletalmesh."), *SkeletalMesh->GetName(), *AnimSet->GetName());		
			return FALSE;
		}

		return TRUE;
	}

	return FALSE;
}

UBOOL VerifyAnimationMatchSkeletalMesh(UAnimNodeSequence * AnimSeqNode, USkeletalMesh * SkeletalMesh)
{
	if ( AnimSeqNode && AnimSeqNode->AnimSeq && SkeletalMesh )
	{
		return VerifyAnimationMatchSkeletalMesh(AnimSeqNode->AnimSeq->GetAnimSet(), SkeletalMesh);
	}

	return FALSE;
}

// This one is used for SkeletalMeshMAT when it doesn't know which animset is going to play
// Go through verify all animsets the SkeletalComp has. 
// If anything fails, it won't play
UBOOL VerifyAnimationMatchSkeletalMesh(USkeletalMeshComponent * SkeletalComp)
{
	if ( SkeletalComp )
	{
		for ( INT I=0; I<SkeletalComp->AnimSets.Num(); ++I )
		{
			if (VerifyAnimationMatchSkeletalMesh(SkeletalComp->AnimSets(I), SkeletalComp->SkeletalMesh) == FALSE)
			{
				return FALSE;
			}
		}
	}

	return TRUE;
}

/** Update list of AnimSets for this Pawn */
void ASkeletalMeshActor::UpdateAnimSetList()
{
	// Restore default AnimSets
	RestoreAnimSetsToDefault();

	// Build New list
	BuildAnimSetList();

	// Force AnimTree to be updated with new AnimSets array
	if (SkeletalMeshComponent != NULL)
	{
		SkeletalMeshComponent->bDisableWarningWhenAnimNotFound = TRUE;
		SkeletalMeshComponent->UpdateAnimations();
		SkeletalMeshComponent->bDisableWarningWhenAnimNotFound = FALSE;
	}
}

/** Build AnimSet list, called by UpdateAnimSetList() */
void ASkeletalMeshActor::BuildAnimSetList()
{
	if (SkeletalMeshComponent)
	{
		SaveDefaultsToAnimSets();
	}

	// Add the AnimSets from Matinee
	for(INT i=0; i<InterpGroupList.Num(); i++)
	{
		UInterpGroup* AnInterpGroup = InterpGroupList(i);
		if( AnInterpGroup )
		{
			AddAnimSets( AnInterpGroup->GroupAnimSets );
		}
	}
}

/** Add a given list of anim sets on the top of the list (so they override the other ones */
void ASkeletalMeshActor::AddAnimSets(const TArray<class UAnimSet*>& CustomAnimSets)
{
	for(INT i=0; i<CustomAnimSets.Num(); i++)
	{
		SkeletalMeshComponent->AnimSets.AddItem( CustomAnimSets(i) );
	}
}

/** Restore Mesh's AnimSets to defaults, as defined in the default properties */
void ASkeletalMeshActor::RestoreAnimSetsToDefault()
{
	if (GIsEditor)
	{
		// only in editor save animation state and recover 
		// - make sure to check the flag for SkelMeshComponent we saved the state BEFORE recovering
		// this is to avoid same flag 
		if ( SkeletalMeshComponent->bValidTemporarySavedAnimSets )
		{
			// recover saved animation state if saved information is valid - still check if we have any
			if (SavedAnimSeqName != NAME_None)
			{
				// save animation state
				if( SkeletalMeshComponent->Animations && SkeletalMeshComponent->Animations->IsA(UAnimNodeSequence::StaticClass()) )
				{
					UAnimNodeSequence* Seq = CastChecked<UAnimNodeSequence>(SkeletalMeshComponent->Animations);
					Seq->AnimSeqName = SavedAnimSeqName;
					Seq->CurrentTime = SavedCurrentTime;
				}
			}

		}
	}
	
	SkeletalMeshComponent->RestoreSavedAnimSets();
}

/** Save Mesh's defaults to AnimSets, back up*/
void ASkeletalMeshActor::SaveDefaultsToAnimSets()
{
	if (GIsEditor)
	{
		// make sure our state is not cached state
		if ( SkeletalMeshComponent->bValidTemporarySavedAnimSets == FALSE )
		{
			// save animation state
			if( SkeletalMeshComponent->Animations && SkeletalMeshComponent->Animations->IsA(UAnimNodeSequence::StaticClass()) )
			{
				// if animation name exists, save with time
				UAnimNodeSequence* Seq = CastChecked<UAnimNodeSequence>(SkeletalMeshComponent->Animations);
				if (Seq->AnimSeqName!=NAME_None)
				{
					SavedAnimSeqName = Seq->AnimSeqName;
					SavedCurrentTime = Seq->CurrentTime;
				}
			}
		}
	}

	SkeletalMeshComponent->SaveAnimSets();
}

/** 
* PreviewBeginAnimControl 
*/
void ASkeletalMeshActor::PreviewBeginAnimControl(UInterpGroup* InInterpGroup)
{
	MAT_BeginAnimControl(InInterpGroup);

	SkeletalMeshComponent->InitAnimTree();

	// Toggle on cinematic weighting for the skeletal mesh while previewing
	for ( INT LODIdx = 0; LODIdx < SkeletalMeshComponent->LODInfo.Num(); ++LODIdx )
	{
		if ( SkeletalMeshComponent->LODInfo(LODIdx).InstanceWeightUsage == IWU_FullSwap )
		{
			SkeletalMeshComponent->ToggleInstanceVertexWeights( TRUE, LODIdx );
		}
	}
}

/** 
 * PreviewBeginAnimControl 
 */
void ASkeletalMeshActorMAT::PreviewBeginAnimControl(UInterpGroup* InInterpGroup)
{
	// We need an AnimTree in Matinee in the editor to preview the animations, so instance one now if we don't have one.
	// This function can get called multiple times, but this is safe - will only instance the first time.
	if( !SkeletalMeshComponent->Animations && SkeletalMeshComponent->AnimTreeTemplate )
	{
		SkeletalMeshComponent->Animations = SkeletalMeshComponent->AnimTreeTemplate->CopyAnimTree(SkeletalMeshComponent);
	}

	// In the editor we don't have access to Script, so cache slot nodes here :(
	SlotNodes.Empty();
	if( SkeletalMeshComponent->Animations )
	{
		TArray<UAnimNode*> Nodes;
		SkeletalMeshComponent->Animations->GetNodesByClass(Nodes, UAnimNodeSlot::StaticClass());

		for(INT i=0; i<Nodes.Num(); i++)
		{
			UAnimNodeSlot* SlotNode = Cast<UAnimNodeSlot>(Nodes(i));
			if( SlotNode )
			{
				SlotNodes.AddItem(SlotNode);
			}
		}
	}
	else
	{
		debugf(TEXT("PreviewBeginAnimControl, no AnimTree, couldn't cache slots!") );
	}

	Super::PreviewBeginAnimControl(InInterpGroup);
}

/** 
* Start AnimControl. Add required AnimSets. 
*/
void ASkeletalMeshActor::MAT_BeginAnimControl(UInterpGroup* InInterpGroup)
{
	// Add our InterpGroup to the list
	// this list will be used to build animlist
	InterpGroupList.AddUniqueItem(InInterpGroup);

	// Update AnimSet list.
	UpdateAnimSetList();
}

/** 
* PreviewFinishAnimControl 
*/
void ASkeletalMeshActor::PreviewFinishAnimControl(UInterpGroup* InInterpGroup)
{
	MAT_FinishAnimControl(InInterpGroup);

	// In editor free up AnimSets.
	// In-game, we'll keep the references until the SkelMeshActor is streamed out.
	// Take out our group from the list
	InterpGroupList.RemoveItem(InInterpGroup);

	// Update AnimSet list.
	UpdateAnimSetList();

	// Update space bases to reset it back to ref pose
	SkeletalMeshComponent->UpdateSkelPose(0.f, FALSE);
	SkeletalMeshComponent->ConditionalUpdateTransform();

	// Toggle off cinematic weighting when done previewing
	for ( INT LODIdx = 0; LODIdx < SkeletalMeshComponent->LODInfo.Num(); ++LODIdx )
	{
		if ( SkeletalMeshComponent->LODInfo(LODIdx).InstanceWeightUsage == IWU_FullSwap )
		{
			SkeletalMeshComponent->ToggleInstanceVertexWeights( FALSE, LODIdx );
		}
	}
}

/** 
* PreviewFinishAnimControl 
*/
void ASkeletalMeshActorMAT::PreviewFinishAnimControl(UInterpGroup* InInterpGroup)
{
	MAT_FinishAnimControl(InInterpGroup);

	// Take out our group from the list
	InterpGroupList.RemoveItem(InInterpGroup);

	// Update AnimSet list.
	UpdateAnimSetList();

	// When done in Matinee in the editor, drop the AnimTree instance.
	SkeletalMeshComponent->Animations = NULL;

	// before free up, clears root motion
	// Clear references to AnimSets which were added.
	FAnimSlotInfo SlotNodeInfo;
	// clear the weight
	SlotNodeInfo.ChannelWeights.AddItem(0.0f);

	for(INT SlotIdx=0; SlotIdx<SlotNodes.Num(); SlotIdx++)
	{
		UAnimNodeSlot* SlotNode = SlotNodes(SlotIdx);
		if( SlotNode )
		{	
			SlotNode->MAT_SetAnimWeights(SlotNodeInfo);
			//unset root motion
			SlotNode->SetRootBoneAxisOption(RBA_Default, RBA_Default, RBA_Default);
			SlotNode->bIsBeingUsedByInterpGroup = FALSE;
		}
	}

	// In the editor, free up the slot nodes.
	SlotNodes.Empty();

	// Update space bases to reset it back to ref pose
	SkeletalMeshComponent->UpdateSkelPose(0.f, FALSE);
	SkeletalMeshComponent->ConditionalUpdateTransform();
}

/** 
* End AnimControl. Release required AnimSets 
*/
void ASkeletalMeshActor::MAT_FinishAnimControl(UInterpGroup* InInterpGroup)
{
	// remove arrow component that might have been attached via playing animation
	if (GIsEditor && !GIsGame && SkeletalMeshComponent)
	{
		SkeletalMeshComponent->DetachAnyOf(UArrowComponent::StaticClass());
	}

	// Take out our group from the list
	InterpGroupList.RemoveItem(InInterpGroup);
}

/** 
* PreviewSetAnimPosition 
*/
void ASkeletalMeshActor::PreviewSetAnimPosition(FName SlotName, INT ChannelIndex, FName InAnimSeqName, FLOAT InPosition, UBOOL bLooping, UBOOL bFireNotifies, UBOOL bEnableRootMotion, FLOAT DeltaTime)
{
	UAnimNodeSequence* SeqNode = Cast<UAnimNodeSequence>(SkeletalMeshComponent->Animations);

	// Do nothing if no anim tree or its not an AnimNodeSequence
	if(!SeqNode)
	{
		return;
	}

	if(SeqNode->AnimSeqName != InAnimSeqName || SeqNode->AnimSeq == NULL )
	{
		SeqNode->SetAnim(InAnimSeqName);
		// first time jump on it
		SeqNode->SetPosition(InPosition, FALSE);
	}

	if (SkeletalMeshComponent)
	{
		if ( bEnableRootMotion )
		{
			SkeletalMeshComponent->RootMotionMode = RMM_Translate;
			SeqNode->SetRootBoneAxisOption(RBA_Translate, RBA_Translate, RBA_Translate);
			SkeletalMeshComponent->RootMotionRotationMode = RMRM_RotateActor;
			SeqNode->SetRootBoneRotationOption(RRO_Extract, RRO_Extract, RRO_Extract);
		}
		else
		{
			SkeletalMeshComponent->RootMotionMode = RMM_Ignore;
			SeqNode->SetRootBoneAxisOption(RBA_Default, RBA_Default, RBA_Default);
			SkeletalMeshComponent->RootMotionRotationMode = RMRM_Ignore;
			SeqNode->SetRootBoneRotationOption(RRO_Default, RRO_Default, RRO_Default);
		}
	}

	// Verify if skeletalmesh can work with given animation
	if (VerifyAnimationMatchSkeletalMesh(SeqNode, SkeletalMeshComponent->SkeletalMesh) == FALSE)
	{
		return;
	}

	SeqNode->bLooping = bLooping;
	// set previous time here before setting position
	SeqNode->PreviousTime = SeqNode->CurrentTime;
	SeqNode->SetPosition(InPosition, bFireNotifies);

	// Update space bases so new animation position has an effect.
	SkeletalMeshComponent->UpdateSkelPose(DeltaTime, FALSE);
	SkeletalMeshComponent->ConditionalUpdateTransform();
}

/** 
* PreviewSetAnimPosition 
*/
void ASkeletalMeshActorMAT::PreviewSetAnimPosition(FName SlotName, INT ChannelIndex, FName InAnimSeqName, FLOAT InPosition, UBOOL bLooping, UBOOL bFireNotifies, UBOOL bEnableRootMotion, FLOAT DeltaTime)
{
	MAT_SetAnimPosition(SlotName, ChannelIndex, InAnimSeqName, InPosition, bFireNotifies, bLooping, bEnableRootMotion);

	// Update space bases so new animation position has an effect.
	SkeletalMeshComponent->UpdateSkelPose(DeltaTime, FALSE);
	SkeletalMeshComponent->ConditionalUpdateTransform();
}

/** 
* Update AnimTree from track info 
*/
void ASkeletalMeshActorMAT::MAT_SetAnimPosition(FName SlotName, INT ChannelIndex, FName InAnimSeqName, FLOAT InPosition, UBOOL bFireNotifies, UBOOL bLooping, UBOOL bEnableRootMotion)
{
	// Ensure anims are updated correctly in cinematics even when the mesh isn't rendered.
	SkeletalMeshComponent->LastRenderTime = GWorld->GetTimeSeconds();

	// Forward animation positions to slots. They will forward to relevant channels.
	for(INT i=0; i<SlotNodes.Num(); i++)
	{
		UAnimNodeSlot* SlotNode = SlotNodes(i);
		if( SlotNode && SlotNode->NodeName == SlotName )
		{	
			// Verify if skeletalmesh can work with given animation		
			if ( VerifyAnimationMatchSkeletalMesh(SkeletalMeshComponent) == FALSE)
			{
				return;
			}

			SlotNode->MAT_SetAnimPosition(ChannelIndex, InAnimSeqName, InPosition, bFireNotifies, bLooping, bEnableRootMotion);
		}
	}
}

/** 
* PreviewSetAnimWeights 
*/
void ASkeletalMeshActor::PreviewSetAnimWeights(TArray<FAnimSlotInfo>& SlotInfos)
{
	// do nothing
}

/** 
 * PreviewSetAnimWeights 
 */
void ASkeletalMeshActorMAT::PreviewSetAnimWeights(TArray<FAnimSlotInfo>& SlotInfos)
{
	MAT_SetAnimWeights(SlotInfos);
}

/** Called each from while the Matinee action is running, to set the animation weights for the actor. */
void ASkeletalMeshActor::SetAnimWeights( const TArray<struct FAnimSlotInfo>& SlotInfos )
{
	// do nothing
}

/** Called each from while the Matinee action is running, to set the animation weights for the actor. */
void ASkeletalMeshActorMAT::SetAnimWeights( const TArray<struct FAnimSlotInfo>& SlotInfos )
{
	MAT_SetAnimWeights( SlotInfos );
}

/** 
 * Update AnimTree from track weights 
 */
void ASkeletalMeshActorMAT::MAT_SetAnimWeights(const TArray<FAnimSlotInfo>& SlotInfos)
{
#if 0
	debugf( TEXT("-- SET ANIM WEIGHTS ---") );
	for(INT i=0; i<SlotInfos.Num(); i++)
	{
		debugf( TEXT("SLOT: %s"), *(SlotInfos(i).SlotName) );
		for(INT j=0; j<SlotInfos(i).ChannelWeights.Num(); j++)
		{
			debugf( TEXT("   CHANNEL %d: %1.3f"), j, SlotInfos(i).ChannelWeights(j) );
		}
	}
#endif

	// Forward channel weights to relevant slot(s)
	for(INT SlotInfoIdx=0; SlotInfoIdx<SlotInfos.Num(); SlotInfoIdx++)
	{
		const FAnimSlotInfo& SlotInfo = SlotInfos(SlotInfoIdx);

		for(INT SlotIdx=0; SlotIdx<SlotNodes.Num(); SlotIdx++)
		{
			UAnimNodeSlot* SlotNode = SlotNodes(SlotIdx);
			if( SlotNode && SlotNode->NodeName == SlotInfo.SlotName )
			{	
				SlotNode->MAT_SetAnimWeights(SlotInfo);
				SlotNode->bIsBeingUsedByInterpGroup = TRUE;
			}
			else
			{
				SlotNode->bIsBeingUsedByInterpGroup = FALSE;
			}
		}
	}
}

void ASkeletalMeshActorMAT::PreviewSetMorphWeight(FName MorphNodeName, FLOAT MorphWeight)
{
	MAT_SetMorphWeight(MorphNodeName, MorphWeight);
	SkeletalMeshComponent->UpdateSkelPose(0.f, FALSE);
	SkeletalMeshComponent->ConditionalUpdateTransform();
}

void ASkeletalMeshActorMAT::PreviewSetSkelControlScale(FName SkelControlName, FLOAT Scale)
{
	MAT_SetSkelControlScale(SkelControlName, Scale);
	SkeletalMeshComponent->UpdateSkelPose(0.f, FALSE);
	SkeletalMeshComponent->ConditionalUpdateTransform();
}

void ASkeletalMeshActorMAT::SetSkelControlStrength(FName SkelControlName, FLOAT ControlStrength)
{
	MAT_SetSkelControlStrength(SkelControlName, ControlStrength);
	SkeletalMeshComponent->UpdateSkelPose(0.f, FALSE);
	SkeletalMeshComponent->ConditionalUpdateTransform();
}

/** Function used to control FaceFX animation in the editor (Matinee). */
void ASkeletalMeshActor::PreviewUpdateFaceFX(UBOOL bForceAnim, const FString& GroupName, const FString& SeqName, FLOAT InPosition)
{
	//debugf( TEXT("GroupName: %s  SeqName: %s  InPos: %f"), *GroupName, *SeqName, InPosition );

	check(SkeletalMeshComponent);

	// Scrubbing case
	if(bForceAnim)
	{
#if WITH_FACEFX_SDK
		if(SkeletalMeshComponent->FaceFXActorInstance)
		{
			// FaceFX animations start at a neagative time, where zero time is where the sound begins ie. a pre-amble before the audio starts.
			// Because Matinee just think of things as starting at zero, we need to determine this start offset to place ourselves at the 
			// correct point in the FaceFX animation.

			// Get the FxActor
			FxActor* fActor = SkeletalMeshComponent->FaceFXActorInstance->GetActor();

			if (fActor)
			{
				// Find the Group by name
				FxSize GroupIndex = fActor->FindAnimGroup(TCHAR_TO_ANSI(*GroupName));
				if(FxInvalidIndex != GroupIndex)
				{
					FxAnimGroup& fGroup = fActor->GetAnimGroup(GroupIndex);

					// Find the animation by name
					FxSize SeqIndex = fGroup.FindAnim(TCHAR_TO_ANSI(*SeqName));
					if(FxInvalidIndex != SeqIndex)
					{
						const FxAnim& fAnim = fGroup.GetAnim(SeqIndex);

						// Get the offset (will be 0.0 or negative)
						FLOAT StartOffset = fAnim.GetStartTime();

						// Force FaceFX to a particular point
						SkeletalMeshComponent->FaceFXActorInstance->ForceTick(TCHAR_TO_ANSI(*SeqName), TCHAR_TO_ANSI(*GroupName), InPosition + StartOffset);

						// Update the skeleton, morphs etc.
						// The FALSE here stops us from calling regular Tick on the FaceFXActorInstance, and clobbering the ForceTick we just did.
						SkeletalMeshComponent->UpdateSkelPose(0.f, FALSE);
						SkeletalMeshComponent->ConditionalUpdateTransform();
					}
				}
			}
		}
#endif
	}
	// Playback in Matinee case
	else
	{
		SkeletalMeshComponent->UpdateSkelPose();
		SkeletalMeshComponent->ConditionalUpdateTransform();
	}
}

/** Used by matinee playback to start a FaceFX animation playing. */
void ASkeletalMeshActor::PreviewActorPlayFaceFX(const FString& GroupName, const FString& SeqName, USoundCue* InSoundCue)
{
	check(SkeletalMeshComponent);
	// FaceFXAnimSetRef set to NULL because matinee mounts sets during initialization
	SkeletalMeshComponent->PlayFaceFXAnim(NULL, SeqName, GroupName, InSoundCue);
}

/** Used by matinee to stop current FaceFX animation playing. */
void ASkeletalMeshActor::PreviewActorStopFaceFX()
{
	check(SkeletalMeshComponent);
	SkeletalMeshComponent->StopFaceFXAnim();
}

/** Used in Matinee to get the AudioComponent we should play facial animation audio on. */
UAudioComponent* ASkeletalMeshActor::PreviewGetFaceFXAudioComponent()
{
	return FacialAudioComp;
}

/** Get the UFaceFXAsset that is currently being used by this Actor when playing facial animations. */
UFaceFXAsset* ASkeletalMeshActor::PreviewGetActorFaceFXAsset()
{
	check(SkeletalMeshComponent);
	if(SkeletalMeshComponent->SkeletalMesh)
	{
		return SkeletalMeshComponent->SkeletalMesh->FaceFXAsset;
	}

	return NULL;
}

/** Check SkeletalMeshActor for errors. */
#if WITH_EDITOR
void ASkeletalMeshActor::CheckForErrors()
{
	Super::CheckForErrors();

	if (NULL == SkeletalMeshComponent)
	{
		GWarn->MapCheck_Add( MCTYPE_WARNING, this, *FString::Printf( LocalizeSecure( LocalizeUnrealEd( "MapCheck_Message_SkeletalMeshComponent" ), *GetName() ) ), TEXT( "SkeletalMeshComponent" ) );
	}
	else if (NULL == SkeletalMeshComponent->SkeletalMesh)
	{
		GWarn->MapCheck_Add( MCTYPE_WARNING, this, *FString::Printf( LocalizeSecure( LocalizeUnrealEd( "MapCheck_Message_SkeletalMeshNull" ), *GetName() ) ), TEXT( "SkeletalMeshNull" ) );
	}
	else
	{
		UDynamicLightEnvironmentComponent* DynLightEnv = Cast<UDynamicLightEnvironmentComponent>(SkeletalMeshComponent->LightEnvironment);
		if(!SkeletalMeshComponent->PhysicsAsset 
			&& SkeletalMeshComponent->CastShadow 
			&& SkeletalMeshComponent->bCastDynamicShadow
			// Warn if the DLE is disabled or enabled but shadow casting is disabled
			&& (!DynLightEnv || !DynLightEnv->IsEnabled() || DynLightEnv->bCastShadows))
		{
			GWarn->MapCheck_Add( MCTYPE_PERFORMANCEWARNING, this, *FString::Printf( LocalizeSecure( LocalizeUnrealEd( "MapCheck_Message_SkelMeshActorNoPhysAsset" ), *GetDetailedInfo() ) ), TEXT( "SkelMeshActorNoPhysAsset" ) );
		}

		const UBOOL bPreShadowAllowed = SkeletalMeshComponent->LightEnvironment && SkeletalMeshComponent->LightEnvironment->IsEnabled() && !CastChecked<UDynamicLightEnvironmentComponent>(SkeletalMeshComponent->LightEnvironment)->bUseBooleanEnvironmentShadowing;
		if(SkeletalMeshComponent->CastShadow 
			&& SkeletalMeshComponent->bCastDynamicShadow 
			&& SkeletalMeshComponent->IsAttached() 
			&& SkeletalMeshComponent->Bounds.SphereRadius > 2000.0f
			&& bPreShadowAllowed)
		{
			// Large shadow casting objects that create preshadows will cause a massive performance hit, since preshadows are meant for small shadow casters.
			// Setting bUseBooleanEnvironmentShadowing=TRUE will prevent the preshadow from being created.
			GWarn->MapCheck_Add( MCTYPE_PERFORMANCEWARNING, this, *FString::Printf( LocalizeSecure( LocalizeUnrealEd( "MapCheck_Message_ActorLargeShadowCaster" ), *GetDetailedInfo() ) ), TEXT( "ActorLargeShadowCaster" ) );
		}

		if (SkeletalMeshComponent->bAcceptsLights 
			&& SkeletalMeshComponent->AlwaysLoadOnClient 
			&& SkeletalMeshComponent->AlwaysLoadOnServer
			&& (!LightEnvironment || !LightEnvironment->IsEnabled())
			&& (SkeletalMeshComponent->LightingChannels.Dynamic || SkeletalMeshComponent->LightingChannels.Static)
			// Don't warn for meshes with cinematic lighting
			&& !( SkeletalMeshComponent->LightingChannels.Cinematic_1 || SkeletalMeshComponent->LightingChannels.Cinematic_2 || SkeletalMeshComponent->LightingChannels.Cinematic_3 || SkeletalMeshComponent->LightingChannels.Cinematic_4 || SkeletalMeshComponent->LightingChannels.Cinematic_5 || SkeletalMeshComponent->LightingChannels.Cinematic_6 || SkeletalMeshComponent->LightingChannels.Cinematic_7 || SkeletalMeshComponent->LightingChannels.Cinematic_8 || SkeletalMeshComponent->LightingChannels.Cinematic_9 || SkeletalMeshComponent->LightingChannels.Cinematic_10 )
			)
		{
			GWarn->MapCheck_Add( MCTYPE_PERFORMANCEWARNING, this, *FString::Printf( LocalizeSecure( LocalizeUnrealEd( "MapCheck_Message_NotUsingALightEnv" ), *GetDetailedInfo() ) ), TEXT( "NotUsingALightEnv" ) );
		}

		if(!SkeletalMeshComponent->PhysicsAsset && bCollideActors)
		{
			GWarn->MapCheck_Add( MCTYPE_WARNING, this, *FString::Printf( LocalizeSecure( LocalizeUnrealEd( "MapCheck_Message_SkelMeshActorNoPhysAsset" ), *GetName() ) ), TEXT( "SkelMeshActorNoPhysAsset" ) );
		}

		// Warn user when a SkeletalMeshActor, and subclasses (except SkeletalMeshActorMAT) should have their Animations set to something other than an AnimNodeSequence
		if( SkeletalMeshComponent->Animations && !SkeletalMeshComponent->Animations->IsA( UAnimNodeSequence::StaticClass() ) && !this->IsA( ASkeletalMeshActorMAT::StaticClass() ) )
		{
			GWarn->MapCheck_Add( MCTYPE_WARNING, this, *FString::Printf( LocalizeSecure( LocalizeUnrealEd( "MapCheck_Message_SkelMeshActorAnimationsAssignedIncorrectly" ), *GetName() ) ), TEXT( "SkelMeshActorAnimationsAssignedIncorrectly" ) );
		}

		// AnimTreeTemplate should not be assigned for a SkeletalMeshActor, and subclasses (except SkeletalMeshActorMAT)
		if( SkeletalMeshComponent->AnimTreeTemplate && !this->IsA( ASkeletalMeshActorMAT::StaticClass() ) )
		{
			GWarn->MapCheck_Add( MCTYPE_WARNING, this, *FString::Printf( LocalizeSecure( LocalizeUnrealEd( "MapCheck_Message_SkelMeshActorAnimTreeTemplateAssigned" ), *GetName() ) ), TEXT( "SkelMeshActorAnimTreeTemplateAssigned" ) );
		}
	}
}
#endif

#if USE_GAMEPLAY_PROFILER
/** 
 * This function actually does the work for the GetProfilerAssetObject and is virtual.  
 * It should only be called from GetProfilerAssetObject as GetProfilerAssetObject is safe to call on NULL object pointers
 */
UObject* ASkeletalMeshActor::GetProfilerAssetObjectInternal() const
{
	if (SkeletalMeshComponent != NULL)
	{
		return SkeletalMeshComponent->GetProfilerAssetObjectInternal();
	}
	return NULL;
}
#endif

FString ASkeletalMeshActor::GetDetailedInfoInternal() const
{
	FString Result;  

	if( SkeletalMeshComponent != NULL )
	{
		Result = SkeletalMeshComponent->GetDetailedInfoInternal();
	}
	else
	{
		Result = TEXT("No_SkeletalMeshComponent");
	}

	return Result;  
}


/*-----------------------------------------------------------------------------
	ASkeletalMeshActorMAT
-----------------------------------------------------------------------------*/

#if WITH_EDITOR
void ASkeletalMeshActorMAT::CheckForErrors()
{
	Super::CheckForErrors();

	// Warn the user that SkeletalMeshActorMAT should have Animations set to None, and AnimTreeTemplate assigned to something
	if( SkeletalMeshComponent->Animations )
	{
		GWarn->MapCheck_Add( MCTYPE_WARNING, this, *FString::Printf( LocalizeSecure( LocalizeUnrealEd( "MapCheck_Message_SkelMeshActorMATAnimationsAssigned" ), *GetName() ) ), TEXT( "SkelMeshActorMATAnimationsAssigned" ) );
	}
	if( SkeletalMeshComponent->AnimTreeTemplate == NULL )
	{
		GWarn->MapCheck_Add( MCTYPE_WARNING, this, *FString::Printf( LocalizeSecure( LocalizeUnrealEd( "MapCheck_Message_SkelMeshActorMATAnimTreeTemplateNotAssigned" ), *GetName() ) ), TEXT( "SkelMeshActorMATAnimTreeTemplateNotAssigned" ) );
	}
}
#endif

void ASkeletalMeshActorMAT::MAT_SetMorphWeight(FName MorphNodeName, FLOAT MorphWeight)
{
	if(SkeletalMeshComponent)
	{
		UMorphNodeWeight* WeightNode = Cast<UMorphNodeWeight>(SkeletalMeshComponent->FindMorphNode(MorphNodeName));
		if(WeightNode)
		{
			WeightNode->SetNodeWeight(MorphWeight);
		}
	}
}

void ASkeletalMeshActorMAT::MAT_SetSkelControlScale(FName SkelControlName, FLOAT Scale)
{
	if(SkeletalMeshComponent)
	{
		USkelControlBase* Control = SkeletalMeshComponent->FindSkelControl(SkelControlName);
		if(Control)
		{
			Control->BoneScale = Scale;
		}
	}
}

void ASkeletalMeshActorMAT::MAT_SetSkelControlStrength(FName SkelControlName,FLOAT ControlStrength)
{
	if(SkeletalMeshComponent)
	{
		USkelControlBase* Control = SkeletalMeshComponent->FindSkelControl(SkelControlName);
		if(Control)
		{
			Control->SetSkelControlStrength(ControlStrength, 0.f);
		}
	}
}

/* This is where we add information on slots and channels to the array that was passed in. */
void ASkeletalMeshActorMAT::GetAnimControlSlotDesc(TArray<struct FAnimSlotDesc>& OutSlotDescs)
{
	if( !SkeletalMeshComponent->Animations )
	{
		// fail
		appMsgf(AMT_OK, TEXT("SkeletalMeshActorMAT has no AnimTree Instance."));
		return;
	}

	// Find all AnimSlotNodes in the AnimTree
	for(INT i=0; i<SlotNodes.Num(); i++)
	{
		// Number of channels available on this slot node.
		const INT NumChannels = SlotNodes(i)->Children.Num() - 1;

		if( SlotNodes(i)->NodeName != NAME_None && NumChannels > 0 )
		{
			// Add a new element
			const INT Index = OutSlotDescs.Add(1);
			OutSlotDescs(Index).SlotName	= SlotNodes(i)->NodeName;
			OutSlotDescs(Index).NumChannels	= NumChannels;
		}
	}
}




/*-----------------------------------------------------------------------------
FSkeletalMeshSceneProxy
-----------------------------------------------------------------------------*/
#include "LevelUtils.h"
#include "UnSkeletalRender.h"

#include "ScenePrivate.h"

/** 
 * Constructor. 
 * @param	Component - skeletal mesh primitive being added
 */
FSkeletalMeshSceneProxy::FSkeletalMeshSceneProxy(const USkeletalMeshComponent* Component, const FColor& InBoneColor)
 		:	FPrimitiveSceneProxy(Component, Component->SkeletalMesh->GetFName())
		,	Owner(Component->GetOwner())
		,	SkeletalMesh(Component->SkeletalMesh)
		,	MeshObject(Component->MeshObject)
 		,	PhysicsAsset(Component->PhysicsAsset)
 		,	LevelColor(255,255,255)
		,	PropertyColor(255,255,255)
 		,	bCastShadow(Component->CastShadow)
 		,	bShouldCollide(Component->ShouldCollide())
 		,	bDisplayBones(Component->bDisplayBones)
		,	bForceWireframe(Component->bForceWireframe)
		,	bMaterialsNeedMorphUsage(FALSE)
		,	MaterialViewRelevance(Component->GetMaterialViewRelevance())
		,	BoneColor(InBoneColor)
		,   WireframeOverlayColor(255, 255, 255, 255)
{
	check(MeshObject);
	check(SkeletalMesh);		  

	bIsCPUSkinned = SkeletalMesh->IsCPUSkinned();

	// Don't show bones if we have a parent anim component - would be invalid refpose in that case
	if(Component->ParentAnimComponent)
	{
		bDisplayBones = FALSE;
	}

	// setup materials and performance classification for each LOD.
	LODSections.Reserve(SkeletalMesh->LODModels.Num());
	LODSections.AddZeroed(SkeletalMesh->LODModels.Num());
	for(INT LODIdx=0; LODIdx < SkeletalMesh->LODModels.Num(); LODIdx++)
	{
		const FStaticLODModel& LODModel = SkeletalMesh->LODModels(LODIdx);
		const FSkeletalMeshLODInfo& Info = SkeletalMesh->LODInfo(LODIdx);
		check( Info.bEnableShadowCasting.Num() == LODModel.Sections.Num() );
		FLODSectionElements& LODSection = LODSections(LODIdx);

		// Presize the array
		LODSection.SectionElements.Empty( LODModel.Sections.Num() );
		for(INT SectionIndex = 0;SectionIndex < LODModel.Sections.Num();SectionIndex++)
		{
			const FSkelMeshSection& Section = LODModel.Sections(SectionIndex);

			// If we are at a dropped LOD, route material index through the LODMaterialMap in the LODInfo struct.
			INT UseMaterialIndex = Section.MaterialIndex;			
			if(LODIdx > 0)
			{
				if(Section.MaterialIndex < Info.LODMaterialMap.Num())
				{
					UseMaterialIndex = Info.LODMaterialMap(Section.MaterialIndex);
					UseMaterialIndex = ::Clamp( UseMaterialIndex, 0, SkeletalMesh->Materials.Num() );
				}
			}

			// If Section is hidden, do not cast shadow
			const UBOOL bSectionHidden = MeshObject->IsMaterialHidden(LODIdx,UseMaterialIndex);
            // If the material is NULL, or isn't flagged for use with skeletal meshes, it will be replaced by the default material.
			UMaterialInterface* Material = Component->GetMaterial(UseMaterialIndex);

			if (!Material || !Material->CheckMaterialUsage(MATUSAGE_SkeletalMesh))
			{
				Material = GEngine->DefaultMaterial;
				MaterialViewRelevance |= GEngine->DefaultMaterial->GetViewRelevance();
			}

#if WITH_D3D11_TESSELLATION
			const UBOOL bRequiresAdjacencyInformation = FTessellationMaterialPolicy::RequiresAdjacencyInformation( Material, &FGPUSkinVertexFactory::StaticType );
			if ( bRequiresAdjacencyInformation && LODModel.AdjacencyMultiSizeIndexContainer.IsIndexBufferValid() == FALSE )
			{
				warnf( NAME_Warning, 
					TEXT("Material %s requires adjacency information, but skeletal mesh %s does not have adjacency information built. The mesh must be rebuilt to be used with this material. The mesh will be rendered with DefaultMaterial."), 
					*Material->GetPathName(), 
					*Component->SkeletalMesh->GetPathName() );
				Material = GEngine->DefaultMaterial;
				MaterialViewRelevance |= GEngine->DefaultMaterial->GetViewRelevance();
			}
#endif // #if WITH_D3D11_TESSELLATION
			INT ClothingIndex = -1;
#if WITH_APEX
			UBOOL SectionMatched = FALSE;
			// for every clothing asset
			for(INT ClothingAssetIdx=0; ClothingAssetIdx < SkeletalMesh->ClothingLodMap.Num(); ++ClothingAssetIdx)
			{
				if(LODIdx < SkeletalMesh->ClothingLodMap(ClothingAssetIdx).ClothingLODInfo.Num())
				{
					// for the every section in this LOD level in the asset
					const FApexClothingLodInfo& ClothingLODInfo = SkeletalMesh->ClothingLodMap(ClothingAssetIdx).ClothingLODInfo(LODIdx);
					for(INT ClothingIdx=0; ClothingIdx <ClothingLODInfo.ClothingSectionInfo.Num(); ++ClothingIdx)
					{
						if(SectionIndex == ClothingLODInfo.ClothingSectionInfo(ClothingIdx))
						{
							ClothingIndex = ClothingAssetIdx;
							SectionMatched = TRUE;
							break;
						}
					}
				}
				if(SectionMatched == TRUE)
				{
					break;
				}
			}
#endif

			LODSection.SectionElements.AddItem(
				FSectionElementInfo(
					Material,
					!bSectionHidden && bCastShadow && Info.bEnableShadowCasting( SectionIndex ),
					UseMaterialIndex,
					ClothingIndex
					));
		}
		// mapping from new sections used when swapping to instance weights to the SectionElements already setup for the base mesh
		for (INT InfluenceIdx=0; InfluenceIdx < LODModel.VertexInfluences.Num(); InfluenceIdx++)
		{
			const FSkeletalMeshVertexInfluences& VertInfluences = LODModel.VertexInfluences(InfluenceIdx);
			if (VertInfluences.Sections.Num() > 0)
			{
				// Add a new mapping since there are unique sections for the instance weights
				TArray<INT>& NewMapping = *new(LODSection.InstanceWeightsSectionElementsMapping) TArray<INT>();
				NewMapping.Empty(VertInfluences.Sections.Num());
				for (INT InstSectionIndex=0; InstSectionIndex < VertInfluences.Sections.Num(); InstSectionIndex++)
				{
					const FSkelMeshSection& InstSection = VertInfluences.Sections(InstSectionIndex);
					// find an existing entry with a matching material id
					INT FoundIdx = 0/*INDEX_NONE*/;
					for (INT SectionIndex=0; SectionIndex < LODModel.Sections.Num(); SectionIndex++)
					{
						const FSkelMeshSection& BaseSection = LODModel.Sections(SectionIndex);
						if (BaseSection.MaterialIndex == InstSection.MaterialIndex)
						{
							FoundIdx = SectionIndex;
							break;
						}
					}
					//@todo sz - need some warnings/logs when not found 
					check(FoundIdx != INDEX_NONE);
					NewMapping.AddItem(FoundIdx);
				}
			}
		}
		LODSection.InstanceWeightsSectionElementsMapping.Shrink();
	}

	// Try to find a color for level coloration.
	if( Owner )
	{
		ULevel* Level = Owner->GetLevel();
		ULevelStreaming* LevelStreaming = FLevelUtils::FindStreamingLevel( Level );
		if ( LevelStreaming )
		{
			LevelColor = LevelStreaming->DrawColor;
		}
	}

	// Get a color for property coloration
	GEngine->GetPropertyColorationColor( (UObject*)Component, PropertyColor );
}

// FPrimitiveSceneProxy interface.

/**
 * Adds a decal interaction to the primitive.  This is called in the rendering thread by AddDecalInteraction_GameThread.
 */
void FSkeletalMeshSceneProxy::AddDecalInteraction_RenderingThread(const FDecalInteraction& DecalInteraction)
{
	FPrimitiveSceneProxy::AddDecalInteraction_RenderingThread( DecalInteraction );
	if ( MeshObject )
	{
		MeshObject->AddDecalInteraction_RenderingThread( DecalInteraction );
	}
}

/**
 * Removes a decal interaction from the primitive.  This is called in the rendering thread by RemoveDecalInteraction_GameThread.
 */
void FSkeletalMeshSceneProxy::RemoveDecalInteraction_RenderingThread(UDecalComponent* DecalComponent)
{
	FPrimitiveSceneProxy::RemoveDecalInteraction_RenderingThread( DecalComponent );
	if ( MeshObject )
	{
		MeshObject->RemoveDecalInteraction_RenderingThread( DecalComponent );
	}
}

/**
 *	Called during FSceneRenderer::InitViews for view processing on scene proxies before rendering them
 *  Only called for primitives that are visible and have bDynamicRelevance
 *
 *	@param	ViewFamily		The ViewFamily to pre-render for
 *	@param	VisibilityMap	A BitArray that indicates whether the primitive was visible in that view (index)
 *	@param	FrameNumber		The frame number of this pre-render
 */
void FSkeletalMeshSceneProxy::PreRenderView(const FSceneViewFamily* ViewFamily, const DWORD VisibilityMap, INT FrameNumber)
{
	/** Update the LOD level we want for this skeletal mesh (back on the game thread). */
	if (MeshObject)
	{
		for (INT ViewIndex = 0; ViewIndex < ViewFamily->Views.Num(); ViewIndex++)
		{
			if (VisibilityMap & (1<<ViewIndex))
			{
				const FSceneView* View = ViewFamily->Views(ViewIndex);
				MeshObject->UpdateMinDesiredLODLevel(View, PrimitiveSceneInfo->Bounds, FrameNumber);
			}
		}
	}
}

/** 
 * Iterates over sections,chunks,elements based on current instance weight usage 
 */
class FSkeletalMeshSectionIter
{
public:
	FSkeletalMeshSectionIter(const INT InLODIdx, const FSkeletalMeshObject& InMeshObject, const FStaticLODModel& InLODModel, const FSkeletalMeshSceneProxy::FLODSectionElements& InLODSectionElements, const TArray<FSkeletalMeshLODInfo>& InLODInfo)
		: bUseInstance(
			InMeshObject.LODInfo(InLODIdx).bUseInstancedVertexInfluences && 
			InMeshObject.LODInfo(InLODIdx).InstanceWeightUsage == IWU_FullSwap && 
			InLODModel.VertexInfluences.IsValidIndex(InMeshObject.LODInfo(InLODIdx).InstanceWeightIdx) &&
			InLODModel.VertexInfluences(InMeshObject.LODInfo(InLODIdx).InstanceWeightIdx).Sections.Num() > 0)
		, LODIdx(InLODIdx)
		, InstanceWeightIdx(InMeshObject.LODInfo(InLODIdx).InstanceWeightIdx)
		, SectionIndex(0)
		, MeshObject(InMeshObject)
		, LODSectionElements(InLODSectionElements)
		, VertexInfluences(InLODModel.VertexInfluences)
		, Sections(bUseInstance ? InLODModel.VertexInfluences(InMeshObject.LODInfo(InLODIdx).InstanceWeightIdx).Sections : InLODModel.Sections)
		, Chunks(bUseInstance ? InLODModel.VertexInfluences(InMeshObject.LODInfo(InLODIdx).InstanceWeightIdx).Chunks : InLODModel.Chunks)
#if WITH_EDITORONLY_DATA
		, ChunkIndexPreview(InMeshObject.ChunkIndexPreview)
		, SectionIndexPreview(InMeshObject.SectionIndexPreview)
#endif
	{
		while (NotValidPreviewSection())
		{
			SectionIndex++;
		}
	}
	FORCEINLINE FSkeletalMeshSectionIter& operator++()
	{
		do 
		{
		SectionIndex++;
		} while (NotValidPreviewSection());
		return *this;
	}
	FORCEINLINE operator bool() const 
	{ 
		return ((SectionIndex < Sections.Num()) && LODSectionElements.SectionElements.IsValidIndex(GetSectionElementIndex()));
	}
	FORCEINLINE const FSkelMeshChunk& GetChunk() const
	{
		return Chunks(GetSection().ChunkIndex);
	}
	FORCEINLINE const FSkelMeshSection& GetSection() const
	{
		return Sections(SectionIndex);
	}
	FORCEINLINE const FTwoVectors& GetCustomLeftRightVectors() const
	{
		return MeshObject.GetCustomLeftRightVectors(
			bUseInstance && VertexInfluences(InstanceWeightIdx).CustomLeftRightSectionMap.Num() ?
				VertexInfluences(InstanceWeightIdx).CustomLeftRightSectionMap(SectionIndex) :
				SectionIndex
		);
	}
	FORCEINLINE const INT GetSectionElementIndex() const
	{
		return bUseInstance ? 
			LODSectionElements.InstanceWeightsSectionElementsMapping(InstanceWeightIdx)(SectionIndex) :
			SectionIndex;
	}
	FORCEINLINE const FSkeletalMeshSceneProxy::FSectionElementInfo& GetSectionElementInfo() const
	{
		INT SectionElementInfoIndex = GetSectionElementIndex();
		return LODSectionElements.SectionElements(SectionElementInfoIndex);
	}
	FORCEINLINE UBOOL NotValidPreviewSection()
	{
#if WITH_EDITORONLY_DATA
		return	(SectionIndex < Sections.Num()) && 
				(((ChunkIndexPreview >= 0) && (ChunkIndexPreview != Sections(SectionIndex).ChunkIndex)) ||
				((SectionIndexPreview >= 0) && (SectionIndexPreview != SectionIndex)));
#else
		return FALSE;
#endif
	}
private:
	const UBOOL bUseInstance;
	const INT LODIdx;
	const INT InstanceWeightIdx;
	INT SectionIndex;
	const FSkeletalMeshObject& MeshObject;
	const FSkeletalMeshSceneProxy::FLODSectionElements& LODSectionElements;
	const TArray<FSkeletalMeshVertexInfluences>& VertexInfluences;
	const TArray<FSkelMeshSection>& Sections;
	const TArray<FSkelMeshChunk>& Chunks;
#if WITH_EDITORONLY_DATA
	const INT ChunkIndexPreview;
	const INT SectionIndexPreview;
#endif
};

/** 
* Draw the scene proxy as a dynamic element
*
* @param	PDI - draw interface to render to
* @param	View - current view
* @param	DPGIndex - current depth priority 
* @param	Flags - optional set of flags from EDrawDynamicElementFlags
*/
void FSkeletalMeshSceneProxy::DrawDynamicElements(FPrimitiveDrawInterface* PDI,const FSceneView* View,UINT DPGIndex,DWORD Flags)
{
	if( !MeshObject )
	{
		return;
	}		  

	const INT LODIndex = MeshObject->GetLOD();
	check(LODIndex < SkeletalMesh->LODModels.Num());
	const FStaticLODModel& LODModel = SkeletalMesh->LODModels(LODIndex);

	// Determine the DPG the primitive should be drawn in for this view.
	if (GetDepthPriorityGroup(View) == DPGIndex)
	{
		if(IsCollisionView(View))
		{
			//JTODO: Hook up drawing physics asset under correct circumstances
		}
		else if ( LODSections.Num() > 0 )
		{
			const FLODSectionElements& LODSection = LODSections(LODIndex);

			check(SkeletalMesh->LODInfo.Num() == SkeletalMesh->LODModels.Num());
			check(LODSection.SectionElements.Num()==LODModel.Sections.Num());

			for (FSkeletalMeshSectionIter Iter(LODIndex,*MeshObject,LODModel,LODSection,SkeletalMesh->LODInfo); Iter; ++Iter)
			{
				const FSkelMeshSection& Section = Iter.GetSection();
				const FSkelMeshChunk& Chunk = Iter.GetChunk();
				const FSectionElementInfo& SectionElementInfo = Iter.GetSectionElementInfo();
				const FTwoVectors& CustomLeftRightVectors = Iter.GetCustomLeftRightVectors();

				// If hidden skip the draw
				if (MeshObject->IsMaterialHidden(LODIndex,SectionElementInfo.UseMaterialIndex))
				{
					continue;
				}

				DrawDynamicElementsSection(PDI, View, DPGIndex, LODModel, LODIndex, Section, Chunk, SectionElementInfo, CustomLeftRightVectors );
			}
		}
	}

#if !FINAL_RELEASE
	// debug drawing
	TArray<FBoneAtom>* BoneSpaceBases = MeshObject->GetSpaceBases();

	if( bDisplayBones )
	{
		if(BoneSpaceBases)
		{
#if WITH_EDITORONLY_DATA
			DebugDrawBones(PDI,View,*BoneSpaceBases, LODModel, BoneColor, MeshObject->ChunkIndexPreview);
#else
			DebugDrawBones(PDI,View,*BoneSpaceBases, LODModel, BoneColor, -1);
#endif
		}
	}
	if( PhysicsAsset )
	{
		DebugDrawPhysicsAsset(PDI,View);
	}

	// Draw per-poly collision data.
	if((View->Family->ShowFlags & SHOW_Collision) && BoneSpaceBases)
	{
		DebugDrawPerPolyCollision(PDI, *BoneSpaceBases);
	}

	if (View->Family->ShowFlags & SHOW_SkeletalMeshes)
	{
		RenderBounds(PDI, DPGIndex, View->Family->ShowFlags, PrimitiveSceneInfo->Bounds, !Owner || Owner->IsSelected());
	}
#endif
}

/** 
* Draw only one section of the scene proxy as a dynamic element
*
* @param	PDI - draw interface to render to
* @param	View - current view
* @param	DPGIndex - current depth priority 
* @param	Flags - optional set of flags from EDrawDynamicElementFlags
* @param 	ForceLOD - Force this LOD. If -1, use current LOD of mesh. 
* @param	InMaterial - which material section to draw
*/
void FSkeletalMeshSceneProxy::DrawDynamicElementsByMaterial(FPrimitiveDrawInterface* PDI,const FSceneView* View,UINT DPGIndex,DWORD Flags, INT ForceLOD, INT InMaterial)
{
	// Check if this has valid DynamicData
	if( !MeshObject || !MeshObject->HaveValidDynamicData())
	{
		return;
	}		  

	const INT LODIndex = ( ForceLOD<0 )? MeshObject->GetLOD() : ForceLOD;
	check(LODIndex < SkeletalMesh->LODModels.Num());
	const FStaticLODModel& LODModel = SkeletalMesh->LODModels(LODIndex);
	const FLODSectionElements& LODSection = LODSections(LODIndex);

	// Determine the DPG the primitive should be drawn in for this view.
	if (GetDepthPriorityGroup(View) == DPGIndex)
	{
		if(IsCollisionView(View))
		{
			//JTODO: Hook up drawing physics asset under correct circumstances
		}
		else
		{
			check(SkeletalMesh->LODInfo.Num() == SkeletalMesh->LODModels.Num());
			check(LODSection.SectionElements.Num()==LODModel.Sections.Num());

			for (FSkeletalMeshSectionIter Iter(LODIndex,*MeshObject,LODModel,LODSection,SkeletalMesh->LODInfo); Iter; ++Iter)
			{
				const FSkelMeshSection& Section = Iter.GetSection();
				const FSkelMeshChunk& Chunk = Iter.GetChunk();
				const FSectionElementInfo& SectionElementInfo = Iter.GetSectionElementInfo();
				const FTwoVectors& CustomLeftRightVectors = Iter.GetCustomLeftRightVectors();

				if (SectionElementInfo.UseMaterialIndex != InMaterial)
				{
					continue;
				}

				DrawDynamicElementsSection(PDI, View, DPGIndex, LODModel, LODIndex, Section, Chunk, SectionElementInfo, CustomLeftRightVectors );
			}
		}
	}
}
void FSkeletalMeshSceneProxy::DrawDynamicElementsSection(FPrimitiveDrawInterface* PDI,const FSceneView* View,UINT DPGIndex,
														const FStaticLODModel& LODModel, const INT LODIndex, const FSkelMeshSection& Section, 
														const FSkelMeshChunk& Chunk, const FSectionElementInfo& SectionElementInfo, const FTwoVectors& CustomLeftRightVectors )
{
#if CONSOLE
	const UBOOL bIsSelected = FALSE;
#else // #if CONSOLE
	UBOOL bIsSelected = bSelected;

	// if the mesh isn't selected but the mesh section is selected in the AnimSetViewer, find the mesh component and make sure that it can be highlighted (ie. are we rendering for the AnimSetViewer or not?)
	if( !bIsSelected && Section.bSelected )
	{
		USkeletalMeshComponent* SkelMeshComp = (USkeletalMeshComponent*)PrimitiveSceneInfo->Component;
		if( SkelMeshComp )
		{
			if( SkelMeshComp->bCanHighlightSelectedSections )
			{
				bIsSelected = TRUE;
			}
		}
	}
#endif // #if CONSOLE

	FLinearColor WireframeLinearColor(WireframeOverlayColor);

	// If hidden skip the draw
	if (MeshObject->IsMaterialHidden(LODIndex,SectionElementInfo.UseMaterialIndex))
	{
		return;
	}

	FMeshBatch Mesh;
	FMeshBatchElement& BatchElement = Mesh.Elements(0);
	Mesh.DynamicVertexData = NULL;
	Mesh.UseDynamicData = FALSE;
	Mesh.LCI = NULL;
	Mesh.bWireframe |= bForceWireframe;
	Mesh.Type = PT_TriangleList;
	Mesh.DepthPriorityGroup = (ESceneDepthPriorityGroup)DPGIndex;
	Mesh.bUsePreVertexShaderCulling = FALSE;
	Mesh.PlatformMeshData = NULL;
	Mesh.VertexFactory = MeshObject->GetVertexFactory(LODIndex,Section.ChunkIndex);
	BatchElement.FirstIndex = Section.BaseIndex;

	const FIndexBuffer* DynamicIndexBuffer = MeshObject->GetDynamicIndexBuffer(LODIndex);
	//Tearing is only enabled when we are not welding the mesh.
	if(SkeletalMesh->bEnableClothTearing && (DynamicIndexBuffer != NULL) && (SkeletalMesh->ClothWeldingMap.Num() == 0))
	{
		BatchElement.IndexBuffer = DynamicIndexBuffer;
		BatchElement.MaxVertexIndex = LODModel.NumVertices + SkeletalMesh->ClothTearReserve - 1;
	}
	else if(SkeletalMesh->bEnableValidBounds && (DynamicIndexBuffer != NULL) && (SkeletalMesh->ClothWeldingMap.Num() == 0))
	{
		BatchElement.IndexBuffer = DynamicIndexBuffer;
		BatchElement.MaxVertexIndex = LODModel.NumVertices - 1;
	}
	else
	{
		BatchElement.IndexBuffer = LODModel.MultiSizeIndexContainer.GetIndexBuffer();
		BatchElement.MaxVertexIndex = LODModel.NumVertices - 1;

#if WITH_D3D11_TESSELLATION
		const UBOOL bRequiresAdjacencyInformation = FTessellationMaterialPolicy::RequiresAdjacencyInformation( SectionElementInfo.Material, Mesh.VertexFactory->GetType() );
		if ( bRequiresAdjacencyInformation )
		{
			check( LODModel.AdjacencyMultiSizeIndexContainer.IsIndexBufferValid() );
			BatchElement.IndexBuffer = LODModel.AdjacencyMultiSizeIndexContainer.GetIndexBuffer();
			Mesh.Type = PT_12_ControlPointPatchList;
			BatchElement.FirstIndex *= 4;
		}
#endif // #if WITH_D3D11_TESSELLATION
	}

	Mesh.MaterialRenderProxy = SectionElementInfo.Material->GetRenderProxy(bIsSelected, bHovered);

#if WITH_APEX
	FIApexClothing *Clothing = MeshObject->ApexClothing;
	if ( Clothing && GApexRender && SectionElementInfo.ClothingAssetIndex != -1 && !PDI->IsRenderingVelocities())
	{
		bool bWireframe = (View && View->Family && (View->Family->ShowFlags & SHOW_Wireframe)) ? true : false;
		physx::apex::NxUserRenderer *Renderer = GApexRender->CreateDynamicRenderer( PDI,bIsSelected,bCastShadow,bWireframe,View,DPGIndex);
		if (Renderer)
		{
			physx::PxF32 eyePos[3];
			eyePos[0] = View->ViewOrigin.X*U2PScale;
			eyePos[1] = View->ViewOrigin.Y*U2PScale;
			eyePos[2] = View->ViewOrigin.Z*U2PScale;
			UBOOL bIsClothingRendered = Clothing->IsReadyToRender(*Renderer,eyePos, SectionElementInfo.ClothingAssetIndex);
			GApexRender->ReleaseDynamicRenderer(Renderer);
			// if clothing is rendered through Apex, don't continue rendering the non-simulated mesh
			if(bIsClothingRendered)
			{
				return;
			}
		}
	}
#endif

	GetWorldMatrices( View, BatchElement.LocalToWorld, BatchElement.WorldToLocal );

	// Select which indices to use if TRISORT_CustomLeftRight
	if( Section.TriangleSorting == TRISORT_CustomLeftRight )
	{
		switch( MeshObject->CustomSortAlternateIndexMode )
		{
		case CSAIM_Left:
			// Left view - use second set of indices.
			BatchElement.FirstIndex += Section.NumTriangles * 3;
			break;
		case  CSAIM_Right:
			// Right view - use first set of indices.
			break;
		default:
			// Calculate the viewing direction
			FVector SortWorldOrigin = BatchElement.LocalToWorld.TransformFVector(CustomLeftRightVectors.v1);
			FVector SortWorldDirection = BatchElement.LocalToWorld.TransformNormal(CustomLeftRightVectors.v2);

			if( (SortWorldDirection | (SortWorldOrigin - View->ViewOrigin)) < 0.f )
			{
				BatchElement.FirstIndex += Section.NumTriangles * 3;
			}
			break;
		}
	}

	BatchElement.NumPrimitives = Section.NumTriangles;
	if( GIsEditor && MeshObject->ProgressiveDrawingFraction != 1.f )
	{
		if( Mesh.MaterialRenderProxy->GetMaterial()->GetBlendMode() == BLEND_Translucent )
		{
			BatchElement.NumPrimitives = appRound(((FLOAT)Section.NumTriangles)*Clamp<FLOAT>(MeshObject->ProgressiveDrawingFraction,0.f,1.f));
			if( BatchElement.NumPrimitives == 0 )
			{
				return;
			}
		}
	}
	BatchElement.MinVertexIndex = Chunk.BaseVertexIndex;
	Mesh.ReverseCulling = (LocalToWorldDeterminant < 0.0f);
	Mesh.CastShadow = SectionElementInfo.bEnableShadowCasting;

	// if not using dynamic index buffer nor tesselation, check that we're still within bounds
	const INT kIndicesPerPrimitive = 3;
#if WITH_D3D11_TESSELLATION
	check(DynamicIndexBuffer != NULL || 
		PT_12_ControlPointPatchList == Mesh.Type ||
		BatchElement.FirstIndex + kIndicesPerPrimitive * BatchElement.NumPrimitives <= static_cast< DWORD >( LODModel.MultiSizeIndexContainer.GetIndexBuffer()->Num() ));
#else
	check(DynamicIndexBuffer != NULL || 
		BatchElement.FirstIndex + kIndicesPerPrimitive * BatchElement.NumPrimitives <= static_cast< DWORD >( LODModel.MultiSizeIndexContainer.GetIndexBuffer()->Num() ));
#endif // WITH_D3D11_TESSELLATION

	const INT NumPasses = DrawRichMesh(
		PDI,
		Mesh,
		WireframeLinearColor,
		LevelColor,
		PropertyColor,
		PrimitiveSceneInfo,
		bIsSelected
		);

	const INT NumVertices = Chunk.NumRigidVertices + Chunk.NumSoftVertices;
	INC_DWORD_STAT_BY(STAT_GPUSkinVertices,(DWORD)(bIsCPUSkinned ? 0 : NumVertices * NumPasses));
	INC_DWORD_STAT_BY(STAT_SkelMeshTriangles,Mesh.GetNumPrimitives() * NumPasses);
	INC_DWORD_STAT(STAT_SkelMeshDrawCalls);
}

IMPLEMENT_COMPARE_CONSTPOINTER( FDecalInteraction, UnSkeletalMeshRender,
{
	return (A->DecalState.SortOrder <= B->DecalState.SortOrder) ? -1 : 1;
} );

/**
* Draws the primitive's dynamic decal elements.  This is called from the rendering thread for each frame of each view.
* The dynamic elements will only be rendered if GetViewRelevance declares dynamic relevance.
* Called in the rendering thread.
*
* @param	PDI						The interface which receives the primitive elements.
* @param	View					The view which is being rendered.
* @param	InDepthPriorityGroup	The DPG which is being rendered.
* @param	bDynamicLightingPass	TRUE if drawing dynamic lights, FALSE if drawing static lights.
* @param	bDrawOpaqueDecals		TRUE if we want to draw opaque decals
* @param	bDrawTransparentDecals	TRUE if we want to draw transparent decals
* @param	bTranslucentReceiverPass	TRUE during the decal pass for translucent receivers, FALSE for opaque receivers.
*/
void FSkeletalMeshSceneProxy::DrawDynamicDecalElements(
									  FPrimitiveDrawInterface* PDI,
									  const FSceneView* View,
									  UINT InDepthPriorityGroup,
									  UBOOL bDynamicLightingPass,
									  UBOOL bDrawOpaqueDecals,
									  UBOOL bDrawTransparentDecals,
									  UBOOL bTranslucentReceiverPass
									  )
{
	SCOPE_CYCLE_COUNTER(STAT_DecalRenderDynamicSkelTime);

	// lit decals on static meshes not support for now
	if( !MeshObject || bDynamicLightingPass )
	{
		return;
	}

#if !FINAL_RELEASE
	const UBOOL bRichView = IsRichView(View);
#else
	const UBOOL bRichView = FALSE;
#endif
	// only render decals that haven't been added to a static batch
	INT StartDecalType = !bRichView ? DYNAMIC_DECALS : STATIC_DECALS;

	checkSlow( View->Family->ShowFlags & SHOW_Decals );

	const INT LODIndex = MeshObject->GetLOD();
	check(LODIndex < SkeletalMesh->LODModels.Num());
	const FStaticLODModel& LODModel = SkeletalMesh->LODModels(LODIndex);
	const FLODSectionElements& LODSection = LODSections(LODIndex);

	// Determine the DPG the primitive should be drawn in for this view.
	
	if( GetDepthPriorityGroup(View) == InDepthPriorityGroup )
	{
		// Compute the set of decals in this DPG.
		FMemMark MemStackMark(GRenderingThreadMemStack);
		TArray<FDecalInteraction*,TMemStackAllocator<GRenderingThreadMemStack> > DPGDecals;
		for (INT DecalType = StartDecalType; DecalType < NUM_DECAL_TYPES; ++DecalType)
		{
			for ( INT DecalIndex = 0 ; DecalIndex < Decals[DecalType].Num() ; ++DecalIndex )
			{
				FDecalInteraction* Interaction = Decals[DecalType](DecalIndex);
				if( // only render decals that haven't been added to a static batch
					(!Interaction->DecalStaticMesh || bRichView) &&
					// match current DPG
					InDepthPriorityGroup == Interaction->DecalState.DepthPriorityGroup &&
					// only render transparent or opaque decals as they are requested
					((Interaction->DecalState.MaterialViewRelevance.bTranslucency && bDrawTransparentDecals) || (Interaction->DecalState.MaterialViewRelevance.bOpaque && bDrawOpaqueDecals)) &&
					// only render lit decals during dynamic lighting pass
					((Interaction->DecalState.MaterialViewRelevance.bLit && bDynamicLightingPass) || !bDynamicLightingPass) )
				{
					DPGDecals.AddItem( Interaction );
				}
			}
		}

		if ( DPGDecals.Num() > 0 )
		{
			// Sort decals for the translucent receiver pass
			if( bTranslucentReceiverPass )
			{
				Sort<USE_COMPARE_CONSTPOINTER(FDecalInteraction,UnSkeletalMeshRender)>( DPGDecals.GetTypedData(), DPGDecals.Num() );
			}

			check(SkeletalMesh->LODInfo.Num() == SkeletalMesh->LODModels.Num());
			check(LODSection.SectionElements.Num()==LODModel.Sections.Num());

			for ( INT DecalIndex = 0 ; DecalIndex < DPGDecals.Num() ; ++DecalIndex )
			{
				const FDecalInteraction* Decal	= DPGDecals(DecalIndex);
				FDecalState DecalState = Decal->DecalState;

				FMatrix DecalMatrix;
				FBoneAtom DecalRefToLocalMatrix;
				FVector DecalLocation;
				FVector2D DecalOffset;
				MeshObject->TransformDecalState( DecalState, DecalMatrix, DecalLocation, DecalOffset, DecalRefToLocalMatrix );

				DecalState.TransformFrustumVerts( DecalRefToLocalMatrix );
				DecalState.bUseSoftwareClip = FALSE;

				for (FSkeletalMeshSectionIter Iter(LODIndex,*MeshObject,LODModel,LODSection,SkeletalMesh->LODInfo); Iter; ++Iter)
				{
					const FSkelMeshSection& Section = Iter.GetSection();
					const FSkelMeshChunk& Chunk = Iter.GetChunk();
					const FSectionElementInfo& SectionElementInfo = Iter.GetSectionElementInfo();

					FMeshBatch Mesh;
					FMeshBatchElement& BatchElement = Mesh.Elements(0);
					Mesh.bWireframe |= bForceWireframe;
					BatchElement.IndexBuffer = LODModel.MultiSizeIndexContainer.GetIndexBuffer(); 

					FDecalVertexFactoryBase* DecalVertexFactory = MeshObject->GetDecalVertexFactory(LODIndex,Section.ChunkIndex,Decal);
					DecalVertexFactory->SetDecalMatrix( DecalMatrix );
					DecalVertexFactory->SetDecalLocation( DecalLocation );
					DecalVertexFactory->SetDecalOffset( DecalOffset );
					Mesh.VertexFactory = DecalVertexFactory->CastToFVertexFactory();

					Mesh.DynamicVertexData = NULL;
					Mesh.MaterialRenderProxy = DecalState.DecalMaterial->GetRenderProxy(FALSE);
					Mesh.LCI = NULL;
					GetWorldMatrices( View, BatchElement.LocalToWorld, BatchElement.WorldToLocal );
					BatchElement.FirstIndex = Section.BaseIndex;
					BatchElement.NumPrimitives = Section.NumTriangles;
					BatchElement.MinVertexIndex = Chunk.BaseVertexIndex;
					BatchElement.MaxVertexIndex = LODModel.NumVertices - 1;
					Mesh.UseDynamicData = FALSE;
					Mesh.ReverseCulling = (LocalToWorldDeterminant < 0.0f);
					Mesh.CastShadow = FALSE;
					Mesh.DepthBias = DecalState.DepthBias;
					Mesh.SlopeScaleDepthBias = DecalState.SlopeScaleDepthBias;
					Mesh.Type = PT_TriangleList;
					Mesh.DepthPriorityGroup = (ESceneDepthPriorityGroup)InDepthPriorityGroup;
					Mesh.bIsDecal = TRUE;
					Mesh.DecalState = &DecalState;
					Mesh.bUsePreVertexShaderCulling = FALSE;
					Mesh.PlatformMeshData = NULL;

					static const FLinearColor WireColor(0.5f,1.0f,0.5f);
					const INT NumPasses = DrawRichMesh(
						PDI,
						Mesh,
						WireColor,
						LevelColor,
						PropertyColor,
						PrimitiveSceneInfo,
						FALSE
						);

					INC_DWORD_STAT_BY(STAT_DecalTriangles,Mesh.GetNumPrimitives()*NumPasses);
					INC_DWORD_STAT(STAT_DecalDrawCalls);
				}
			}
		}
	}
}

/**
 * Returns the world transform to use for drawing.
 * @param View - Current view
 * @param OutLocalToWorld - Will contain the local-to-world transform when the function returns.
 * @param OutWorldToLocal - Will contain the world-to-local transform when the function returns.
 */
void FSkeletalMeshSceneProxy::GetWorldMatrices( const FSceneView* View, FMatrix& OutLocalToWorld, FMatrix& OutWorldToLocal )
{
	OutLocalToWorld = LocalToWorld;
	OutWorldToLocal = LocalToWorld.Inverse();
}

/**
 * Relevance is always dynamic for skel meshes unless they are disabled
 */
FPrimitiveViewRelevance FSkeletalMeshSceneProxy::GetViewRelevance(const FSceneView* View)
{
	UBOOL bRenderSkeletalMeshes = (View->Family->ShowFlags & SHOW_SkeletalMeshes) != 0;

	if(!TEST_PROFILEEXSTATE(0x200, View->Family->CurrentRealTime))
	{
		bRenderSkeletalMeshes = FALSE;
	}

	FPrimitiveViewRelevance Result;
	if (bRenderSkeletalMeshes)
	{
		if(IsShown(View))
		{
			Result.bNeedsPreRenderView = TRUE;
			Result.bDynamicRelevance = TRUE;
			Result.SetDPG(GetDepthPriorityGroup(View),TRUE);

			// only add to foreground DPG for debug rendering
			if( bDisplayBones ||
				View->Family->ShowFlags & (SHOW_Bounds|SHOW_Collision) )
			{
				Result.SetDPG(SDPG_Foreground,TRUE);
			}		
			Result.bDecalStaticRelevance = HasRelevantStaticDecals(View);
			Result.bDecalDynamicRelevance = HasRelevantDynamicDecals(View);
		}
		if (IsShadowCast(View))
		{
			Result.bShadowRelevance = TRUE;
		}
		MaterialViewRelevance.SetPrimitiveViewRelevance(Result);
	}
	return Result;
}

/** Util for getting LOD index currently used by this SceneProxy. */
INT FSkeletalMeshSceneProxy::GetCurrentLODIndex()
{
	if(MeshObject)
	{
		return MeshObject->GetLOD();
	}
	else
	{
		return 0;
	}
}

/** 
 * Render bones for debug display
 */
void FSkeletalMeshSceneProxy::DebugDrawBones(FPrimitiveDrawInterface* PDI,const FSceneView* View, const TArray<FBoneAtom>& InSpaceBases, const class FStaticLODModel& LODModel, const FColor& LineColor, INT ChunkIndexPreview)
{
	FMatrix LocalToWorld, WorldToLocal;
	GetWorldMatrices( View, LocalToWorld, WorldToLocal );

	TArray<FMatrix> WorldBases;
	WorldBases.Add( InSpaceBases.Num() );

	// If we are using a weight swap, only draw the bones relevant to the swap
	TArray<BYTE> RequiredBones;
	FSkeletalMeshObject::FSkelMeshObjectLODInfo& MeshLODInfo = MeshObject->LODInfo(GetCurrentLODIndex());
	if (MeshLODInfo.InstanceWeightUsage == IWU_FullSwap && MeshLODInfo.bUseInstancedVertexInfluences && LODModel.VertexInfluences.Num() > 0)
	{
		RequiredBones = LODModel.VertexInfluences(0).RequiredBones;
	}
	else
	{
		RequiredBones = LODModel.RequiredBones;
	}
	

	for(INT i=0; i<RequiredBones.Num(); i++)
	{
		INT BoneIndex = RequiredBones(i);
		check(BoneIndex < InSpaceBases.Num());

		// transform bone mats to world space
		WorldBases(BoneIndex) = InSpaceBases(BoneIndex).ToMatrix() * LocalToWorld;

#if WITH_EDITORONLY_DATA
		// If previewing a specific chunk, only show the bones that belong to it
		if ((ChunkIndexPreview >= 0) && !LODModel.Chunks(ChunkIndexPreview).BoneMap.ContainsItem(BoneIndex))
		{
			continue;
		}
#endif

		const FColor& BoneColor = LineColor; 
		if( BoneColor.A != 0 )
		{
			if( BoneIndex == 0 )
			{
				PDI->DrawLine(WorldBases(BoneIndex).GetOrigin(), LocalToWorld.GetOrigin(), FColor(255, 0, 255), SDPG_Foreground);
			}
			else
			{
				INT ParentIdx = SkeletalMesh->RefSkeleton(BoneIndex).ParentIndex;
				PDI->DrawLine(WorldBases(BoneIndex).GetOrigin(), WorldBases(ParentIdx).GetOrigin(), BoneColor, SDPG_Foreground);
			}
			// Display colored coordinate system axes for each joint.			  
			// Red = X
			FVector XAxis =  WorldBases(BoneIndex).TransformNormal( FVector(1.0f,0.0f,0.0f));
			XAxis.Normalize();
			PDI->DrawLine(  WorldBases(BoneIndex).GetOrigin(),  WorldBases(BoneIndex).GetOrigin() + XAxis * 3.75f, FColor( 255, 80, 80), SDPG_Foreground );			
			// Green = Y
			FVector YAxis =  WorldBases(BoneIndex).TransformNormal( FVector(0.0f,1.0f,0.0f));
			YAxis.Normalize();
			PDI->DrawLine(  WorldBases(BoneIndex).GetOrigin(),  WorldBases(BoneIndex).GetOrigin() + YAxis * 3.75f, FColor( 80, 255, 80), SDPG_Foreground ); 
			// Blue = Z
			FVector ZAxis =  WorldBases(BoneIndex).TransformNormal( FVector(0.0f,0.0f,1.0f));
			ZAxis.Normalize();
			PDI->DrawLine(  WorldBases(BoneIndex).GetOrigin(),  WorldBases(BoneIndex).GetOrigin() + ZAxis * 3.75f, FColor( 80, 80, 255), SDPG_Foreground ); 
		}
	}
}

/** 
 * Render physics asset for debug display
 */
void FSkeletalMeshSceneProxy::DebugDrawPhysicsAsset(FPrimitiveDrawInterface* PDI,const FSceneView* View)
{
	FMatrix LocalToWorld, WorldToLocal;
	GetWorldMatrices( View, LocalToWorld, WorldToLocal );

	FMatrix ScalingMatrix = LocalToWorld;
	FVector TotalScale = ScalingMatrix.ExtractScaling();

	// Only valid if scaling if uniform.
	if( TotalScale.IsUniform() )
	{
		TArray<FBoneAtom>* BoneSpaceBases = MeshObject->GetSpaceBases();
		if(BoneSpaceBases)
		{
			const EShowFlags ShowFlags = View->Family->ShowFlags;
			check(PhysicsAsset);
			if( (ShowFlags & SHOW_Collision) && bShouldCollide )
			{
				PhysicsAsset->DrawCollision(PDI, SkeletalMesh, *BoneSpaceBases, LocalToWorld, TotalScale.X);
			}
			if( ShowFlags & SHOW_Constraints )
			{
				PhysicsAsset->DrawConstraints(PDI, SkeletalMesh, *BoneSpaceBases, LocalToWorld, TotalScale.X);
			}
		}
	}
}

/** Render any per-poly collision data for tri's rigidly weighted to bones. */
void FSkeletalMeshSceneProxy::DebugDrawPerPolyCollision(FPrimitiveDrawInterface* PDI, const TArray<FBoneAtom>& InSpaceBases)
{
	check(SkeletalMesh->PerPolyCollisionBones.Num() == SkeletalMesh->PerPolyBoneKDOPs.Num());
	// Iterate over each bone with per-poly collision data
	for(INT BoneIdx=0; BoneIdx<SkeletalMesh->PerPolyBoneKDOPs.Num(); BoneIdx++)
	{
		// Pick a different colour for each bone.
		FColor BoneColor = DebugUtilColor[BoneIdx%NUM_DEBUG_UTIL_COLORS];
		const FPerPolyBoneCollisionData& Data = SkeletalMesh->PerPolyBoneKDOPs(BoneIdx);
		INT BoneIndex = SkeletalMesh->MatchRefBone(SkeletalMesh->PerPolyCollisionBones(BoneIdx));
		if(BoneIndex != INDEX_NONE)
		{
			// Calculate transform from bone-space to world-space
			FMatrix BoneToWorld = InSpaceBases(BoneIndex).ToMatrix() * LocalToWorld;
			// Iterate over each triangle
			for(INT TriIndex=0; TriIndex<Data.KDOPTree.Triangles.Num(); TriIndex++)
			{
				const FkDOPCollisionTriangle<WORD>& Tri = Data.KDOPTree.Triangles(TriIndex);

				// TRansform verts into world space
				FVector WorldVert1 = BoneToWorld.TransformFVector( Data.CollisionVerts(Tri.v1) );
				FVector WorldVert2 = BoneToWorld.TransformFVector( Data.CollisionVerts(Tri.v2) );
				FVector WorldVert3 = BoneToWorld.TransformFVector( Data.CollisionVerts(Tri.v3) );

				// Draw wire triangle
				PDI->DrawLine( WorldVert1, WorldVert2, BoneColor, SDPG_World);
				PDI->DrawLine( WorldVert2, WorldVert3, BoneColor, SDPG_World);
				PDI->DrawLine( WorldVert3, WorldVert1, BoneColor, SDPG_World);
			}
		}
	}
}

/** 
 * Render soft body tetrahedra for debug display
 */
void FSkeletalMeshSceneProxy::DebugDrawSoftBodyTetras(FPrimitiveDrawInterface* PDI, const FSceneView* View)
{
	const TArray<INT>& IndexData = SkeletalMesh->SoftBodyTetraIndices;
	const TArray<FVector>* PosDataPtr = MeshObject->GetSoftBodyTetraPosData();
	
	if(PosDataPtr && PosDataPtr->Num() > 0)
	{
		const TArray<FVector>& PosData = *PosDataPtr;

		for(INT i=0; i<IndexData.Num(); i+=4)
		{
			INT Idx0 = IndexData(i + 0);
			FVector pt0 = PosData(Idx0) * P2UScale;
		
			INT Idx1 = IndexData(i + 1);
			FVector pt1 = PosData(Idx1) * P2UScale;

			INT Idx2 = IndexData(i + 2);
			FVector pt2 = PosData(Idx2) * P2UScale;

			INT Idx3 = IndexData(i + 3);
			FVector pt3 = PosData(Idx3) * P2UScale;

			PDI->DrawLine(pt2, pt1, FColor(0, 255, 0), SDPG_Foreground);
			PDI->DrawLine(pt1, pt0, FColor(0, 255, 0), SDPG_Foreground);
			PDI->DrawLine(pt1, pt3, FColor(0, 255, 0), SDPG_Foreground);
			PDI->DrawLine(pt2, pt3, FColor(0, 255, 0), SDPG_Foreground);
			PDI->DrawLine(pt2, pt0, FColor(0, 255, 0), SDPG_Foreground);
			PDI->DrawLine(pt0, pt3, FColor(0, 255, 0), SDPG_Foreground);
		}
	}
}

/**
* Updates morph material usage for materials referenced by each LOD entry
*
* @param bNeedsMorphUsage - TRUE if the materials used by this skeletal mesh need morph target usage
*/
void FSkeletalMeshSceneProxy::UpdateMorphMaterialUsage(UBOOL bNeedsMorphUsage)
{
	if( bNeedsMorphUsage != bMaterialsNeedMorphUsage )
	{
		// keep track of current morph material usage for the proxy
		bMaterialsNeedMorphUsage = bNeedsMorphUsage;

		// create new LOD sections entries based on updated material usage
		TArray<FLODSectionElements> NewLODSections;
		NewLODSections = LODSections;
		for( INT LodIdx=0; LodIdx < NewLODSections.Num(); LodIdx++ )
		{
			FLODSectionElements& LODSection = NewLODSections(LodIdx);
			for( INT SectIdx=0; SectIdx < LODSection.SectionElements.Num(); SectIdx++ )
			{
				FSectionElementInfo& SectionElement = LODSection.SectionElements(SectIdx);
				if( SectionElement.Material )
				{
					const UBOOL bCheckMorphUsage = !bMaterialsNeedMorphUsage || (bMaterialsNeedMorphUsage && SectionElement.Material->CheckMaterialUsage(MATUSAGE_MorphTargets));
					const UBOOL bCheckSkelUsage = SectionElement.Material->CheckMaterialUsage(MATUSAGE_SkeletalMesh);
					// make sure morph material usage and default skeletal usage are both valid
					if( !bCheckMorphUsage || !bCheckSkelUsage  )
					{
						// fallback to default material if needed
						SectionElement.Material = GEngine->DefaultMaterial;	
					}					
				}
			}
		}

		// update the new LODSections on the render thread proxy
		ENQUEUE_UNIQUE_RENDER_COMMAND_TWOPARAMETER(
			UpdateSkelProxyLODSectionElementsCmd,
			TArray<FLODSectionElements>,NewLODSections,NewLODSections,
			FSkeletalMeshSceneProxy*,SkelMeshSceneProxy,this,
		{
			SkelMeshSceneProxy->LODSections = NewLODSections;
		});
	}
}

/**
* Checks/updates material usage on proxy based on current morph target usage
*/
void USkeletalMeshComponent::UpdateMorphMaterialUsageOnProxy()
{
	// update morph material usage
	if( SceneInfo && 
		SceneInfo->Proxy )
	{
		const UBOOL bHasMorphs = ActiveMorphs.Num() > 0;
		((FSkeletalMeshSceneProxy*)SceneInfo->Proxy)->UpdateMorphMaterialUsage(bHasMorphs);
	}
}

// UObject interface
// Override to have counting working better
void USkeletalMeshComponent::Serialize(FArchive& Ar)
{
	Super::Serialize(Ar);
		 	
	if(Ar.IsCountingMemory())
 	{
		// add all native variables - mostly bigger chunks 
 		SpaceBases.CountBytes(Ar);
 		LocalAtoms.CountBytes(Ar);
		CachedLocalAtoms.CountBytes(Ar);
		CachedSpaceBases.CountBytes(Ar);
 		RequiredBones.CountBytes(Ar);
 		ComposeOrderedRequiredBones.CountBytes(Ar);
 		ParentBoneMap.CountBytes(Ar);
 		TemporarySavedAnimSets.CountBytes(Ar);
 		MorphTargetIndexMap.CountBytes(Ar);
 		InstanceVertexWeightBones.CountBytes(Ar);
 		ClothMeshWeldedPosData.CountBytes(Ar);
 		ClothMeshWeldedNormalData.CountBytes(Ar);
 		ClothMeshWeldedIndexData.CountBytes(Ar);
 	}
}

/**
* Returns the size of the object/ resource for display to artists/ LDs in the Editor.
*
* @return size of resource as to be displayed to artists/ LDs in the Editor.
*/
INT USkeletalMeshComponent::GetResourceSize()
{
	INT ResourceSize = 0;
 	// Get Mesh Object's memory
 	if(MeshObject)
 	{
 		ResourceSize += MeshObject->GetResourceSize();
 	}

	return ResourceSize;
}
/** Create the scene proxy needed for rendering a skeletal mesh */
FPrimitiveSceneProxy* USkeletalMeshComponent::CreateSceneProxy()
{
	FSkeletalMeshSceneProxy* Result = NULL;

	// only create a scene proxy for rendering if
	// properly initialized
	if( SkeletalMesh && 
		SkeletalMesh->LODModels.IsValidIndex(PredictedLODLevel) &&
		!bHideSkin &&
		MeshObject )
	{
		Result = ::new FSkeletalMeshSceneProxy(this);
	}

	return Result;
}

UBOOL USkeletalMeshComponent::ExtractRootMotionCurve( FName AnimName, FLOAT SampleRate, FRootMotionCurve& out_RootMotionInterpCurve )
{
	const UAnimSequence* AnimSeq = FindAnimSequence( AnimName );
	if( AnimSeq == NULL ) 
	{
		warnf( TEXT("ExtractRootMotionCurve: unable to find AnimName: [%s] on [%s]"), *AnimName.ToString(), *GetDetailedInfo() );
		return FALSE;
	}
	
	const INT RootBoneIndex	= SkeletalMesh->LODModels(0).RequiredBones(0);
	if( RootBoneIndex != INDEX_NONE )
	{
		FLOAT CurrentTime = 0.f;
		FVector PrevPos(0);

		UBOOL bFoundEnd = FALSE;
		INT PointsAdded = 0;

		out_RootMotionInterpCurve.AnimName = AnimName;
		out_RootMotionInterpCurve.MaxCurveTime = AnimSeq->SequenceLength;
		out_RootMotionInterpCurve.Curve.Points.Empty();

		while( CurrentTime <= AnimSeq->SequenceLength )
		{
			FBoneAtom CurrentFrameAtom;
			AnimSeq->GetBoneAtom( CurrentFrameAtom, RootBoneIndex, CurrentTime, FALSE, bUseRawData);

			const FVector RootBoneDelta = CurrentFrameAtom.GetTranslation() - PrevPos;

			// Create one key to enforce the current value.
			FInterpCurvePoint<FVector> Key;
			Key.InVal			= CurrentTime;
			Key.OutVal			= RootBoneDelta;
			Key.ArriveTangent	= FVector(0.0f, 0.0f, 0.0f);
			Key.LeaveTangent	= FVector(0.0f, 0.0f, 0.0f);
			Key.InterpMode		= CIM_Linear;

//			debugf(TEXT("ROOTBONEDELTA %s -- %f"), *RootBoneDelta.ToString(), CurrentTime );

			out_RootMotionInterpCurve.Curve.Points.AddItem( Key );
			PointsAdded++;

			PrevPos = CurrentFrameAtom.GetTranslation();
			CurrentTime += SampleRate;
			if( CurrentTime >= AnimSeq->SequenceLength )
			{
				CurrentTime = AnimSeq->SequenceLength;
				if( bFoundEnd )
				{
					break;
				}
				bFoundEnd = TRUE;
			}
		}

		return (PointsAdded > 0);
	}

	return FALSE;
}

