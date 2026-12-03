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

