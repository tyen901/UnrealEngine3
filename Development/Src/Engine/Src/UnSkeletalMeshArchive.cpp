/*=============================================================================
	UnSkeletalMeshArchive.cpp: Skeletal mesh packages and retained vertex data.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineAnimClasses.h"
#include "UnSkeletalMeshSorting.h"
#include "TessellationRendering.h"
#include "EngineMeshClasses.h"
#include "UnNovodexCloth.h"

IMPLEMENT_CLASS(USkeletalMesh);

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
namespace
{
constexpr INT VER_TD_SKIN_VERTEX_EXTRA_UVS = 13;
constexpr INT VER_TD_MESH_VARIABLE_UV_COUNT = 15;
constexpr INT RETAIL_SKIN_VERTEX_UVS = 3;

template<class VertexType>
void SerializeRetailGpuVertices(FArchive& Ar,BYTE* Data,UINT VertexCount)
{
	for (UINT Index = 0; Index < VertexCount; ++Index)
	{
		VertexType& Vertex = reinterpret_cast<VertexType*>(Data)[Index];
		Vertex.Serialize(Ar,Vertex.Position);
		for (UINT Idx = 0; Idx < ARRAY_COUNT(Vertex.UVs); ++Idx)
		{
			Ar << Vertex.UVs[Idx];
		}
	}
}

template<template<UINT> class VertexType>
void SerializeRetailGpuVertices(FArchive& Ar,BYTE* Data,UINT VertexCount,UINT NumUVs)
{
	switch (NumUVs)
	{
	case 1: SerializeRetailGpuVertices<VertexType<1> >(Ar,Data,VertexCount); break;
	case 2: SerializeRetailGpuVertices<VertexType<2> >(Ar,Data,VertexCount); break;
	case 3: SerializeRetailGpuVertices<VertexType<3> >(Ar,Data,VertexCount); break;
	case 4: SerializeRetailGpuVertices<VertexType<4> >(Ar,Data,VertexCount); break;
	default: appErrorf(TEXT("Invalid retail skeletal vertex UV count: %u"),NumUVs); break;
	}
}
}

namespace UE3::RetailEngine
{
UClass* StaticClassSkeletalMesh()
{
	return USkeletalMesh::StaticClass();
}
}

static_assert(sizeof(FMeshBone) == 0x48);
static_assert(offsetof(FMeshBone,BonePos) == 0x0c);
static_assert(offsetof(FMeshBone,ParentIndex) == 0x38);
static_assert(sizeof(FSkeletalMeshLODInfo) == 0x20);
static_assert(sizeof(FPerPolyBoneCollisionData) == 0x24);
static_assert(sizeof(USkeletalMesh) == 0x26c);
static_assert(offsetof(USkeletalMesh,Materials) == 0x58);
static_assert(offsetof(USkeletalMesh,RefSkeleton) == 0x7c);
static_assert(offsetof(USkeletalMesh,LODModels) == 0xc8);
static_assert(offsetof(USkeletalMesh,PerPolyBoneKDOPs) == 0x120);
static_assert(offsetof(USkeletalMesh,ClothMesh) == 0x144);
static_assert(offsetof(USkeletalMesh,ClothMeshScale) == 0x150);
static_assert(offsetof(USkeletalMesh,ClothTornTriMap) == 0x208);
static_assert(offsetof(USkeletalMesh,SkelMeshGUID) == 0x254);
static_assert(offsetof(USkeletalMesh,NumUVSets) == 0x264);
#endif

/*-----------------------------------------------------------------------------
	FSkeletalMeshVertexBuffer
-----------------------------------------------------------------------------*/

/**
* Constructor
*/
FSkeletalMeshVertexBuffer::FSkeletalMeshVertexBuffer() 
:	bInflucencesByteSwapped(FALSE)
,	bUseFullPrecisionUVs(FALSE)
,	bUseCPUSkinning(FALSE)
,	bUsePackedPosition(TRUE)
,	bProcessedPackedPositions(FALSE)
,	VertexData(NULL)
,	Data(NULL)
,	Stride(0)
,	NumVertices(0)
,	MeshOrigin(FVector(0.f, 0.f, 0.f))
, 	MeshExtension(FVector(1.f,1.f,1.f))
{
}

/**
* Destructor
*/
FSkeletalMeshVertexBuffer::~FSkeletalMeshVertexBuffer()
{
	CleanUp();
}

/**
* Assignment. Assumes that vertex buffer will be rebuilt 
*/
FSkeletalMeshVertexBuffer& FSkeletalMeshVertexBuffer::operator=(const FSkeletalMeshVertexBuffer& Other)
{
	VertexData = NULL;
	bUseFullPrecisionUVs = Other.bUseFullPrecisionUVs;
	bUsePackedPosition = Other.bUsePackedPosition;
	bUseCPUSkinning = Other.bUseCPUSkinning;
	return *this;
}

/**
* Constructor (copy)
*/
FSkeletalMeshVertexBuffer::FSkeletalMeshVertexBuffer(const FSkeletalMeshVertexBuffer& Other)
:	bInflucencesByteSwapped(FALSE)
,	bUseFullPrecisionUVs(Other.bUseFullPrecisionUVs)
,	bUseCPUSkinning(Other.bUseCPUSkinning)
,	bUsePackedPosition(Other.bUsePackedPosition)
,	bProcessedPackedPositions(Other.bProcessedPackedPositions)
,	VertexData(NULL)
,	Data(NULL)
,	Stride(0)
,	NumVertices(0)
,	MeshOrigin(Other.MeshOrigin)
, 	MeshExtension(Other.MeshExtension)
{
}

/**
 * @return text description for the resource type
 */
FString FSkeletalMeshVertexBuffer::GetFriendlyName() const
{ 
	return TEXT("Skeletal-mesh vertex buffer"); 
}

/** 
 * Delete existing resources 
 */
void FSkeletalMeshVertexBuffer::CleanUp()
{
	delete VertexData;
	VertexData = NULL;
}

/**
 * Initialize the RHI resource for this vertex buffer
 */
void FSkeletalMeshVertexBuffer::InitRHI()
{
	check(VertexData);
	FResourceArrayInterface* ResourceArray = VertexData->GetResourceArray();
	if( ResourceArray->GetResourceDataSize() > 0 )
	{
		// Create the vertex buffer.
		VertexBufferRHI = RHICreateVertexBuffer(ResourceArray->GetResourceDataSize(),ResourceArray,RUF_Static);
	}
}

/**
* Serializer for this class
* @param Ar - archive to serialize to
* @param B - data to serialize
*/
FArchive& operator<<(FArchive& Ar,FSkeletalMeshVertexBuffer& VertexBuffer)
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	if (Ar.Ver() < VER_USE_FLOAT16_SKELETAL_MESH_UVS)
	{
		INT DiskStride = 0;
		Ar << DiskStride;
		TArray<FSoftSkinVertex> LegacyVertices;
		Ar << LegacyVertices;
		VertexBuffer.NumTexCoords = 1;
		VertexBuffer.bUseFullPrecisionUVs = TRUE;
		VertexBuffer.Init(LegacyVertices);
		return Ar;
	}

	if (Ar.LicenseeVer() >= VER_TD_MESH_VARIABLE_UV_COUNT)
	{
		Ar << VertexBuffer.NumTexCoords;
	}
	else
	{
		VertexBuffer.NumTexCoords = 1;
	}
	Ar << VertexBuffer.bUseFullPrecisionUVs;
	VertexBuffer.bUsePackedPosition = FALSE;
	INT VertexStride = sizeof(FVector) + 2 * sizeof(FPackedNormal) + 2 * MAX_INFLUENCES +
		VertexBuffer.NumTexCoords * (VertexBuffer.bUseFullPrecisionUVs ? sizeof(FVector2D) : sizeof(FVector2DHalf));
	if (Ar.Ver() < VER_SKELETAL_MESH_REMOVE_BINORMAL_TANGENT_VECTOR)
	{
		VertexStride += sizeof(FPackedNormal);
	}
	const INT ExpectedStride = VertexStride;
	INT NumVertices = VertexBuffer.NumVertices;
	Ar << VertexStride << NumVertices;
	if (VertexStride != ExpectedStride || NumVertices < 0)
	{
		appErrorf(TEXT("Invalid retail skeletal GPU stream (stride %d, vertices %d)"),VertexStride,NumVertices);
	}
	if (Ar.IsLoading())
	{
		VertexBuffer.AllocateData();
		VertexBuffer.VertexData->ResizeBuffer(NumVertices);
		VertexBuffer.Data = NumVertices ? VertexBuffer.VertexData->GetDataPointer() : NULL;
		VertexBuffer.Stride = VertexBuffer.VertexData->GetStride();
		VertexBuffer.NumVertices = VertexBuffer.VertexData->GetNumVertices();
	}
	if (VertexBuffer.bUseFullPrecisionUVs)
	{
		SerializeRetailGpuVertices<TGPUSkinVertexFloat32Uvs>(Ar,VertexBuffer.Data,NumVertices,VertexBuffer.NumTexCoords);
	}
	else
	{
		SerializeRetailGpuVertices<TGPUSkinVertexFloat16Uvs>(Ar,VertexBuffer.Data,NumVertices,VertexBuffer.NumTexCoords);
	}
#else
	// This must be done before allocate data is called.
	if( Ar.Ver() < VER_ADDED_MULTIPLE_UVS_TO_SKELETAL_MESH )
	{
		// There is only one set of texture coordinates if this vertex buffer was saved before we supported multiple texture coordinate sets.
		VertexBuffer.NumTexCoords = 1;
	}
	else
	{
		Ar << VertexBuffer.NumTexCoords;
	}

	if( Ar.IsSaving() && (GCookingTarget & UE3::PLATFORM_Console))
	{
		// Call the correct version of convert to packed position depending on how many texture coordinates we have 
		const UINT NumTexCoords = VertexBuffer.GetNumTexCoords();
		switch( NumTexCoords )
		{
		case 1: VertexBuffer.ConvertToPackedPosition<1>(); break;
		case 2: VertexBuffer.ConvertToPackedPosition<2>(); break;
		case 3: VertexBuffer.ConvertToPackedPosition<3>(); break;
		case 4: VertexBuffer.ConvertToPackedPosition<4>(); break;
		}

		if( Ar.ForceByteSwapping() && !VertexBuffer.bInflucencesByteSwapped )
		{
			// swap order for InfluenceBones/InfluenceWeights byte entries
			for( UINT VertIdx=0; VertIdx < VertexBuffer.GetNumVertices(); VertIdx++ )
			{
				FGPUSkinVertexBase& Vert = *VertexBuffer.GetVertexPtr(VertIdx);
				for( INT i=0; i < MAX_INFLUENCES/2; i++ )
				{
					Exchange(Vert.InfluenceBones[i],Vert.InfluenceBones[MAX_INFLUENCES-1-i]);
					Exchange(Vert.InfluenceWeights[i],Vert.InfluenceWeights[MAX_INFLUENCES-1-i]);
				}
			}
			VertexBuffer.bInflucencesByteSwapped=TRUE;
		}
	}

	if( Ar.Ver() < VER_USE_FLOAT16_SKELETAL_MESH_UVS )
	{
		// handle legacy data
 		TArray<FSoftSkinVertex> LegacyVerts;
 		LegacyVerts.BulkSerialize(Ar);
		VertexBuffer.Init(LegacyVerts);
	} 
	else
	{
		Ar << VertexBuffer.bUseFullPrecisionUVs;

		// I need to know this value before AllocateData
		if ( Ar.Ver() >= VER_SKELETAL_MESH_SUPPORT_PACKED_POSITION )
		{
			Ar << VertexBuffer.bUsePackedPosition;
			// Serialize MeshExtension and Origin
			// I need to save them for console to pick it up later
			Ar << VertexBuffer.MeshExtension << VertexBuffer.MeshOrigin;
		}

		if( Ar.IsLoading() )
		{
			// allocate vertex data on load
			VertexBuffer.AllocateData();
		}

		//Only allocate render resources if not running/cooking dedicated server
#if SUPPORTS_SCRIPTPATCH_CREATION
		UBOOL bShouldLoadVertexResources = Ar.IsLoading() && !GIsSeekFreePCServer && (GPatchingTarget != UE3::PLATFORM_WindowsServer);
#else
		UBOOL bShouldLoadVertexResources = Ar.IsLoading() && !GIsSeekFreePCServer;
#endif
		UBOOL bShouldSaveVertexResources = Ar.IsSaving() && (GCookingTarget != UE3::PLATFORM_WindowsServer);
		// if Ar is counting, it still should serialize. Need to count VertexData
		if (bShouldLoadVertexResources || bShouldSaveVertexResources || Ar.IsCountingMemory())
		{
			if( VertexBuffer.VertexData != NULL )
			{
				VertexBuffer.VertexData->Serialize(Ar);	

				// update cached buffer info
				VertexBuffer.Data = VertexBuffer.VertexData->GetDataPointer();
				VertexBuffer.Stride = VertexBuffer.VertexData->GetStride();
				VertexBuffer.NumVertices = VertexBuffer.VertexData->GetNumVertices();
			}
		}
	}

#endif
	return Ar;
}

/**
* Initializes the buffer with the given vertices.
* @param InVertices - The vertices to initialize the buffer with.
*/
void FSkeletalMeshVertexBuffer::Init(const TArray<FSoftSkinVertex>& InVertices)
{
	// Make sure if this is console, use compressed otherwise, use not compressed
	AllocateData();
	
	VertexData->ResizeBuffer(InVertices.Num());
	
	Data = VertexData->GetDataPointer();
	Stride = VertexData->GetStride();
	NumVertices = VertexData->GetNumVertices();
	
	for( INT VertIdx=0; VertIdx < InVertices.Num(); VertIdx++ )
	{
		const FSoftSkinVertex& SrcVertex = InVertices(VertIdx);
		SetVertex(VertIdx,SrcVertex);
	}
}


/** 
* @param UseCPUSkinning - set to TRUE if using cpu skinning with this vertex buffer
*/
void FSkeletalMeshVertexBuffer::SetUseCPUSkinning(UBOOL UseCPUSkinning)
{
	bUseCPUSkinning = UseCPUSkinning;
}

// Handy macro for allocating the correct vertex data class (which has to be known at compile time) depending on the data type and number of UVs.  
#define ALLOCATE_VERTEX_DATA_TEMPLATE( VertexDataType, NumUVs )											\
	switch(NumUVs)																						\
	{																									\
		case 1: VertexData = new TSkeletalMeshVertexData< VertexDataType<1> >(bNeedsCPUAccess); break;	\
		case 2: VertexData = new TSkeletalMeshVertexData< VertexDataType<2> >(bNeedsCPUAccess); break;	\
		case 3: VertexData = new TSkeletalMeshVertexData< VertexDataType<3> >(bNeedsCPUAccess); break;	\
		case 4: VertexData = new TSkeletalMeshVertexData< VertexDataType<4> >(bNeedsCPUAccess); break;	\
		default: appErrorf(TEXT("Invalid number of texture coordinates"));								\
	}																									\

/** 
* Allocates the vertex data storage type. 
*/
void FSkeletalMeshVertexBuffer::AllocateData()
{
	// Clear any old VertexData before allocating.
	CleanUp();

	// only set vertex data as CPU accessible on PS3 since we can read directly from local mem (although slow)
	// otherwise treat as CPU accessible since the vertex data must persist for mesh constructioning
#if PS3
	const UBOOL bNeedsCPUAccess = bUseCPUSkinning | GSystemSettings.bForceCPUAccessToGPUSkinVerts;
#else
	const UBOOL bNeedsCPUAccess = TRUE;
#endif

	if( !bUseFullPrecisionUVs )
	{	
		if (GetUsePackedPosition())
		{
			ALLOCATE_VERTEX_DATA_TEMPLATE( TGPUSkinVertexFloat16Uvs32Xyz, NumTexCoords );
		}
		else
		{
			ALLOCATE_VERTEX_DATA_TEMPLATE( TGPUSkinVertexFloat16Uvs, NumTexCoords );
		}
	}
	else
	{
		if (GetUsePackedPosition())
		{
			ALLOCATE_VERTEX_DATA_TEMPLATE( TGPUSkinVertexFloat32Uvs32Xyz, NumTexCoords );
		}
		else
		{
			ALLOCATE_VERTEX_DATA_TEMPLATE( TGPUSkinVertexFloat32Uvs, NumTexCoords );
		}

	}
}

/** 
* Allocates the vertex data to packed position type. 
* This is to avoid confusion from using AllocateData
* This only happens during cooking and other than that this won't be used
*/
template<UINT NumTexCoordsT>
void FSkeletalMeshVertexBuffer::AllocatePackedData(const TArray< TGPUSkinVertexFloat16Uvs32Xyz<NumTexCoordsT> >& InVertices)
{
	// Clear any old VertexData before allocating.
	CleanUp();

	check ( bUsePackedPosition );
	check ( !bUseFullPrecisionUVs );
	// only set vertex data as CPU accessible on PS3 since we can read directly from local mem (although slow)
	// otherwise treat as CPU accessible since the vertex data must persist for mesh constructioning
#if PS3
	const UBOOL bNeedsCPUAccess = bUseCPUSkinning | GSystemSettings.bForceCPUAccessToGPUSkinVerts;
#else
	const UBOOL bNeedsCPUAccess = TRUE;
#endif

	ALLOCATE_VERTEX_DATA_TEMPLATE( TGPUSkinVertexFloat16Uvs32Xyz, NumTexCoords );
	*(TSkeletalMeshVertexData< TGPUSkinVertexFloat16Uvs32Xyz<NumTexCoordsT> >*)VertexData = InVertices;

	Data = VertexData->GetDataPointer();
	Stride = VertexData->GetStride();
	NumVertices = VertexData->GetNumVertices();
}

/** 
* Allocates the vertex data to packed position type. 
* This is to avoid confusion from using AllocateData
* This only happens during cooking and other than that this won't be used
*/
template<UINT NumTexCoordsT>
void FSkeletalMeshVertexBuffer::AllocatePackedData(const TArray< TGPUSkinVertexFloat32Uvs32Xyz<NumTexCoordsT> >& InVertices)
{
	// Clear any old VertexData before allocating.
	CleanUp();

	check ( bUsePackedPosition );
	check ( bUseFullPrecisionUVs );

	// only set vertex data as CPU accessible on PS3 since we can read directly from local mem (although slow)
	// otherwise treat as CPU accessible since the vertex data must persist for mesh constructioning
#if PS3
	const UBOOL bNeedsCPUAccess = bUseCPUSkinning | GSystemSettings.bForceCPUAccessToGPUSkinVerts;
#else
	const UBOOL bNeedsCPUAccess = TRUE;
#endif

	ALLOCATE_VERTEX_DATA_TEMPLATE( TGPUSkinVertexFloat32Uvs32Xyz, NumTexCoords );
	*(TSkeletalMeshVertexData< TGPUSkinVertexFloat32Uvs32Xyz<NumTexCoordsT> >*)VertexData = InVertices;

	Data = VertexData->GetDataPointer();
	Stride = VertexData->GetStride();
	NumVertices = VertexData->GetNumVertices();

}

/** 
* Copy the contents of the source vertex to the destination vertex in the buffer 
*
* @param VertexIndex - index into the vertex buffer
* @param SrcVertex - source vertex to copy from
*/
void FSkeletalMeshVertexBuffer::SetVertex(UINT VertexIndex,const FSoftSkinVertex& SrcVertex)
{
	checkSlow(VertexIndex < GetNumVertices());
	BYTE* VertBase = Data + VertexIndex * Stride;
	((FGPUSkinVertexBase*)(VertBase))->TangentX = SrcVertex.TangentX;
	((FGPUSkinVertexBase*)(VertBase))->TangentZ = SrcVertex.TangentZ;
	// store the sign of the determinant in TangentZ.W
	((FGPUSkinVertexBase*)(VertBase))->TangentZ.Vector.W = GetBasisDeterminantSignByte( SrcVertex.TangentX, SrcVertex.TangentY, SrcVertex.TangentZ );
	appMemcpy(((FGPUSkinVertexBase*)(VertBase))->InfluenceBones,SrcVertex.InfluenceBones,sizeof(SrcVertex.InfluenceBones));
	appMemcpy(((FGPUSkinVertexBase*)(VertBase))->InfluenceWeights,SrcVertex.InfluenceWeights,sizeof(SrcVertex.InfluenceWeights));
	if( !bUseFullPrecisionUVs )
	{
#if CONSOLE // I don't expect this to happen in CONSOLE. If so this won't work with PackedPosition. Having check just in case.
		check (FALSE);
#else
		((TGPUSkinVertexFloat16Uvs<MAX_TEXCOORDS>*)(VertBase))->Position = SrcVertex.Position;
		for( UINT UVIndex = 0; UVIndex < NumTexCoords; ++UVIndex )
		{
			((TGPUSkinVertexFloat16Uvs<MAX_TEXCOORDS>*)(VertBase))->UVs[UVIndex] = FVector2DHalf( SrcVertex.UVs[UVIndex] );
		}
#endif
	}
	else
	{
#if CONSOLE // I don't expect this to happen in CONSOLE. If so this won't work with PackedPosition. Having check just in case.
		check (FALSE);
#else
		((TGPUSkinVertexFloat32Uvs<MAX_TEXCOORDS>*)(VertBase))->Position = SrcVertex.Position;
		for( UINT UVIndex = 0; UVIndex < NumTexCoords; ++UVIndex )
		{
			((TGPUSkinVertexFloat32Uvs<MAX_TEXCOORDS>*)(VertBase))->UVs[UVIndex] = FVector2D( SrcVertex.UVs[UVIndex] );
		}
#endif
	}
}

/**
* Convert the existing data in this mesh from 16 bit to 32 bit UVs.
* Without rebuilding the mesh (loss of precision)
*/
template<UINT NumTexCoordsT>
void FSkeletalMeshVertexBuffer::ConvertToFullPrecisionUVs()
{
	if( !bUseFullPrecisionUVs )
	{
		if ( GetUsePackedPosition() )
		{
			TArray< TGPUSkinVertexFloat32Uvs32Xyz<NumTexCoordsT> > DestVertexData;
			TSkeletalMeshVertexData< TGPUSkinVertexFloat16Uvs32Xyz<NumTexCoordsT> >& SrcVertexData = *(TSkeletalMeshVertexData< TGPUSkinVertexFloat16Uvs32Xyz<NumTexCoordsT> >*)VertexData;			
			DestVertexData.Add(SrcVertexData.Num());
			for( INT VertIdx=0; VertIdx < SrcVertexData.Num(); VertIdx++ )
			{
				TGPUSkinVertexFloat16Uvs32Xyz<NumTexCoordsT>& SrcVert = SrcVertexData(VertIdx);
				TGPUSkinVertexFloat32Uvs32Xyz<NumTexCoordsT>& DestVert = DestVertexData(VertIdx);
				appMemcpy(&DestVert,&SrcVert,sizeof(FGPUSkinVertexBase));
				DestVert.Position = SrcVert.Position;
				for( UINT UVIndex = 0; UVIndex < NumTexCoords; ++UVIndex )
				{
					DestVert.UVs[UVIndex] = FVector2D(SrcVert.UVs[UVIndex]);
				}
			}

			bUseFullPrecisionUVs = TRUE;
			
			*this =DestVertexData;
		}
		else
		{
			TArray< TGPUSkinVertexFloat32Uvs<NumTexCoordsT> > DestVertexData;
			TSkeletalMeshVertexData< TGPUSkinVertexFloat16Uvs<NumTexCoordsT> >& SrcVertexData = *(TSkeletalMeshVertexData< TGPUSkinVertexFloat16Uvs<NumTexCoordsT> >*)VertexData;			
			DestVertexData.Add(SrcVertexData.Num());
			for( INT VertIdx=0; VertIdx < SrcVertexData.Num(); VertIdx++ )
			{
				TGPUSkinVertexFloat16Uvs<NumTexCoordsT>& SrcVert = SrcVertexData(VertIdx);
				TGPUSkinVertexFloat32Uvs<NumTexCoordsT>& DestVert = DestVertexData(VertIdx);
				appMemcpy(&DestVert,&SrcVert,sizeof(FGPUSkinVertexBase));
				DestVert.Position = SrcVert.Position;
				for( UINT UVIndex = 0; UVIndex < NumTexCoords; ++UVIndex )
				{
					DestVert.UVs[UVIndex] = FVector2D(SrcVert.UVs[UVIndex]);
				}
				
			}

			bUseFullPrecisionUVs = TRUE;
			*this = DestVertexData;
		}
	}
}

/**
* Convert the existing data in this mesh from 12 bytes to 4 bytes xyz
*/
template<UINT NumTexCoordsT>
void FSkeletalMeshVertexBuffer::ConvertToPackedPosition()
{
	// Only process position packing once 
	if (bProcessedPackedPositions)
	{
		return;
	}
	bProcessedPackedPositions = TRUE;

	// if CPU skinning, then can't use packed position, set it to FALSE
	if( GUsingMobileRHI || bUseCPUSkinning == TRUE || (GCookingTarget & UE3::PLATFORM_Mobile) ||
		// wiiu has a packed format, but the bits are wrong 10/11/11, instead of 11/11/10
		(GCookingTarget & UE3::PLATFORM_WiiU))
	{
		bUsePackedPosition = FALSE;
	}

	if ( bUsePackedPosition )
	{
		FBox ExtentBox(0);
		FPackedPosition LocalPosition;

#if !FINAL_RELEASE
		FLOAT			ErrorCheck;
#endif
		if ( bUseFullPrecisionUVs )
		{
			// Get Extension first
			TSkeletalMeshVertexData< TGPUSkinVertexFloat32Uvs<NumTexCoordsT> >& SrcVertexData = *(TSkeletalMeshVertexData< TGPUSkinVertexFloat32Uvs<NumTexCoordsT> >*)VertexData;			
			for( INT VertIdx=0; VertIdx < SrcVertexData.Num(); VertIdx++ )
			{
				TGPUSkinVertexFloat32Uvs<NumTexCoordsT>& SrcVert = SrcVertexData(VertIdx);
				ExtentBox += SrcVert.Position;
			}

			MeshOrigin = ExtentBox.GetCenter();
			MeshExtension = ExtentBox.GetExtent();
			// I need to round up ExtendVector 
			MeshExtension = FVector(appFloor(MeshExtension.X + 1.0f), appFloor(MeshExtension.Y + 1.0f), appFloor(MeshExtension.Z + 1.0f));

			// now convert position from -1 to 1 within the box
			TArray< TGPUSkinVertexFloat32Uvs32Xyz<NumTexCoordsT> > DestVertexData;
			DestVertexData.Add(SrcVertexData.Num());
			for( INT VertIdx=0; VertIdx < SrcVertexData.Num(); VertIdx++ )
			{
				TGPUSkinVertexFloat32Uvs<NumTexCoordsT>& SrcVert = SrcVertexData(VertIdx);
				TGPUSkinVertexFloat32Uvs32Xyz<NumTexCoordsT>& DestVert = DestVertexData(VertIdx);
				appMemcpy(&DestVert,&SrcVert,sizeof(FGPUSkinVertexBase));

				DestVert.Position = (SrcVert.Position-MeshOrigin)/MeshExtension;
				for( UINT UVIndex = 0; UVIndex < NumTexCoords; ++UVIndex )
				{
					DestVert.UVs[UVIndex] = SrcVert.UVs[UVIndex];
				}

#if !FINAL_RELEASE
				// error check. Sadly I don't know what skeletalmesh's name is
				ErrorCheck = (SrcVert.Position-(FVector)DestVert.Position*MeshExtension-MeshOrigin).Size();
				if (ErrorCheck > 10.f)
				{
					debugf(TEXT("Compressing error is more than 10. Verify visual glitches. "));
				}
#endif
			}

			AllocatePackedData(DestVertexData);
		}
		else
		{
			// Get Extension first
			TSkeletalMeshVertexData< TGPUSkinVertexFloat16Uvs<NumTexCoordsT> >& SrcVertexData = *(TSkeletalMeshVertexData< TGPUSkinVertexFloat16Uvs<NumTexCoordsT> >*)VertexData;			
			for( INT VertIdx=0; VertIdx < SrcVertexData.Num(); VertIdx++ )
			{
				TGPUSkinVertexFloat16Uvs<NumTexCoordsT>& SrcVert = SrcVertexData(VertIdx);
				ExtentBox += SrcVert.Position;
			}

			MeshOrigin = ExtentBox.GetCenter();
			MeshExtension = ExtentBox.GetExtent();
			// I need to round up ExtendVector
			MeshExtension = FVector(appFloor(MeshExtension.X + 1.0f), appFloor(MeshExtension.Y + 1.0f), appFloor(MeshExtension.Z + 1.0f));

			// now convert position from -1 to 1 within the box
			TArray< TGPUSkinVertexFloat16Uvs32Xyz<NumTexCoordsT> > DestVertexData;
			DestVertexData.Add(SrcVertexData.Num());
			for( INT VertIdx=0; VertIdx < SrcVertexData.Num(); VertIdx++ )
			{
				TGPUSkinVertexFloat16Uvs<NumTexCoordsT>& SrcVert = SrcVertexData(VertIdx);
				TGPUSkinVertexFloat16Uvs32Xyz<NumTexCoordsT>& DestVert = DestVertexData(VertIdx);
				appMemcpy(&DestVert,&SrcVert,sizeof(FGPUSkinVertexBase));

				DestVert.Position = (SrcVert.Position-MeshOrigin)/MeshExtension;
				
				for( UINT UVIndex = 0; UVIndex < NumTexCoords; ++UVIndex )
				{
					DestVert.UVs[UVIndex] = SrcVert.UVs[UVIndex];
				}

#if !FINAL_RELEASE
				// error check. Sadly I don't know what skeletalmesh's name is
				ErrorCheck = (SrcVert.Position-(FVector)DestVert.Position*MeshExtension-MeshOrigin).Size();
				if (ErrorCheck > 10.f)
				{
					debugf(TEXT("Compressing error is more than 10. Verify visual glitches. "));
				}
#endif
			}

			AllocatePackedData(DestVertexData);
		}
	}
	else
	{
		MeshExtension = FVector(1.f, 1.f, 1.f);
		MeshOrigin = FVector(0.f, 0.f, 0.f);
	}
}

/**
* Serializer
*
* @param Ar - archive to serialize with
* @param V - vertex to serialize
* @return archive that was used
*/
FArchive& operator<<(FArchive& Ar,FSoftSkinVertex& V)
{
	Ar << V.Position;
	Ar << V.TangentX << V.TangentY << V.TangentZ;

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	const INT NumUVs = Ar.LicenseeVer() >= VER_TD_SKIN_VERTEX_EXTRA_UVS ? RETAIL_SKIN_VERTEX_UVS : 1;
	for (INT Index = 0; Index < NumUVs; ++Index)
	{
		Ar << V.UVs[Index];
	}
	if (Ar.IsLoading())
	{
		V.Color = FColor(255,255,255);
	}
#else
	if( Ar.Ver() < VER_ADDED_MULTIPLE_UVS_TO_SKELETAL_MESH )
	{
		Ar << V.UVs[0].X << V.UVs[0].Y;
	}
	else
	{
		for( INT UVIdx = 0; UVIdx < MAX_TEXCOORDS; ++UVIdx )
		{
			Ar << V.UVs[UVIdx];
		}
	}

	// Serialize vertex color if our version is high enough, otherwise set all colors to white
	if( Ar.Ver() < VER_ADDED_SKELETAL_MESH_VERTEX_COLORS )
	{
		V.Color = FColor(255,255,255);
	}
	else
	{
		Ar << V.Color;
	}
#endif

	// serialize bone and weight BYTE arrays in order
	// this is required when serializing as bulk data memory (see TArray::BulkSerialize notes)
	for(UINT InfluenceIndex = 0;InfluenceIndex < MAX_INFLUENCES;InfluenceIndex++)
	{
		Ar << V.InfluenceBones[InfluenceIndex];
	}
	for(UINT InfluenceIndex = 0;InfluenceIndex < MAX_INFLUENCES;InfluenceIndex++)
	{
		Ar << V.InfluenceWeights[InfluenceIndex];
	}

	return Ar;
}

/**
* Serializer
*
* @param Ar - archive to serialize with
* @param V - vertex to serialize
* @return archive that was used
*/
FArchive& operator<<(FArchive& Ar,FRigidSkinVertex& V)
{
	Ar << V.Position;
	Ar << V.TangentX << V.TangentY << V.TangentZ;

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	const INT NumUVs = Ar.LicenseeVer() >= VER_TD_SKIN_VERTEX_EXTRA_UVS ? RETAIL_SKIN_VERTEX_UVS : 1;
	for (INT Index = 0; Index < NumUVs; ++Index)
	{
		Ar << V.UVs[Index];
	}
	if (Ar.IsLoading())
	{
		V.Color = FColor(255,255,255);
	}
#else
	if( Ar.Ver() < VER_ADDED_MULTIPLE_UVS_TO_SKELETAL_MESH )
	{
		Ar << V.UVs[0].X << V.UVs[0].Y;
	}
	else
	{
		for( INT UVIdx = 0; UVIdx < MAX_TEXCOORDS; ++UVIdx )
		{
			Ar << V.UVs[UVIdx];
		}
	}

	// Serialize vertex color if our version is high enough, otherwise set all colors to white
	if( Ar.Ver() < VER_ADDED_SKELETAL_MESH_VERTEX_COLORS )
	{
		V.Color = FColor(255,255,255);
	}
	else
	{
		Ar << V.Color;
	}
#endif
	
	Ar << V.Bone;

	return Ar;
}

/**
* Serializer
*
* @param Ar - archive to serialize with
*/
void FGPUSkinVertexBase::Serialize(FArchive& Ar, FVector & OutPosition)
{
	// Since previous Position was a member of FGPUSkinVertexBase
	// This need to deliver to the children (derived classes)
	if( Ar.Ver() < VER_SKELETAL_MESH_SUPPORT_PACKED_POSITION )
	{
		Ar << OutPosition;
	}

	Serialize(Ar);
}

/** 
 * Copy the contents of the source color to the destination vertex in the buffer 
 *
 * @param VertexIndex - index into the vertex buffer
 * @param SrcColor - source color to copy from
 */
void FSkeletalMeshVertexColorBuffer::SetColor( UINT VertexIndex, const FColor& SrcColor )
{
	checkSlow( VertexIndex < GetNumVertices() );
	BYTE* VertBase = Data + VertexIndex * Stride;
	((FGPUSkinVertexColor*)(VertBase))->VertexColor = SrcColor;
}

/*-----------------------------------------------------------------------------
FGPUSkinVertexBase
-----------------------------------------------------------------------------*/

void FGPUSkinVertexBase::Serialize(FArchive& Ar)
{
	Ar << TangentX;

	if( Ar.Ver() < VER_SKELETAL_MESH_REMOVE_BINORMAL_TANGENT_VECTOR )
	{
		FPackedNormal TempTangentY;
		Ar << TempTangentY;
		Ar << TangentZ;
		// store the sign of the determinant in TangentZ.W
		TangentZ.Vector.W = GetBasisDeterminantSignByte( TangentX, TempTangentY, TangentZ );
	}
	else
	{
		Ar << TangentZ;
	}

	// serialize bone and weight BYTE arrays in order
	// this is required when serializing as bulk data memory (see TArray::BulkSerialize notes)
	for(UINT InfluenceIndex = 0;InfluenceIndex < MAX_INFLUENCES;InfluenceIndex++)
	{
		Ar << InfluenceBones[InfluenceIndex];
	}
	for(UINT InfluenceIndex = 0;InfluenceIndex < MAX_INFLUENCES;InfluenceIndex++)
	{
		Ar << InfluenceWeights[InfluenceIndex];
	}
}

FArchive& operator<<(FArchive& Ar, FMultiSizeIndexContainer& Buffer)
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	Buffer.NeedsCPUAccess = TRUE;
	Buffer.DataTypeSize = sizeof(WORD);
#else
	if (Ar.IsLoading() && (Ar.Ver() < VER_DWORD_SKELETAL_MESH_INDICES))
	{
		Buffer.NeedsCPUAccess = TRUE;
		Buffer.DataTypeSize = sizeof(WORD);
	}
	else
	{
		Ar << Buffer.NeedsCPUAccess;
		Ar << Buffer.DataTypeSize;
	}

#endif

	if (!Buffer.IndexBuffer)
	{
		if (Buffer.DataTypeSize == sizeof(WORD))
		{
			Buffer.IndexBuffer = new FRawStaticIndexBuffer16or32<WORD>(Buffer.NeedsCPUAccess);
		}
		else
		{
#if !DISALLOW_32BIT_INDICES
			Buffer.IndexBuffer = new FRawStaticIndexBuffer16or32<DWORD>(Buffer.NeedsCPUAccess);
#else
			appErrorf( TEXT("When DISALLOW_32BIT_INDICES is defined, 32 bit indices should not be used") );
#endif
		}
	}
	
	Buffer.IndexBuffer->Serialize( Ar );
	
	return Ar;
}

/**
* Special serialize function passing the owning UObject along as required by FUnytpedBulkData
* serialization.
*
* @param	Ar		Archive to serialize with
* @param	Owner	UObject this structure is serialized within
* @param	Idx		Index of current array entry being serialized
*/
void FStaticLODModel::Serialize( FArchive& Ar, UObject* Owner, INT Idx )
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	USkeletalMesh* Mesh = static_cast<USkeletalMesh*>(Owner);
	Ar << Sections << MultiSizeIndexContainer << ShadowIndices << ActiveBoneIndices;
	Ar << ShadowTriangleDoubleSided << Chunks << Size << NumVertices << Edges << RequiredBones;
	LegacyRawPointIndices.Serialize(Ar,Owner);
	if (Ar.IsLoading())
	{
		VertexBufferGPUSkin.SetUseCPUSkinning(Mesh->bForceCPUSkinning);
	}
	Ar << VertexBufferGPUSkin;
	NumTexCoords = VertexBufferGPUSkin.GetNumTexCoords();
#else
	Ar << Sections;
	Ar << MultiSizeIndexContainer;
	if (Ar.Ver() < VER_REMOVED_SHADOW_VOLUMES)
	{
		TArray<WORD> LegacyShadowIndices;
		Ar << LegacyShadowIndices;
	}
	Ar << ActiveBoneIndices;
	if (Ar.Ver() < VER_REMOVED_SHADOW_VOLUMES)
	{
		TArray<BYTE> LegacyShadowTriangleDoubleSided;
		Ar << LegacyShadowTriangleDoubleSided;
	}
	Ar << Chunks;
	Ar << Size;
	Ar << NumVertices;
	if (Ar.Ver() < VER_REMOVED_SHADOW_VOLUMES)
	{
		TArray<FMeshEdge> LegacyEdges;
		Ar << LegacyEdges;
	}
	Ar << RequiredBones;

	if( Ar.IsLoading() && Ar.Ver() < VER_DWORD_SKELETAL_MESH_INDICES )
	{
		LegacyRawPointIndices.Serialize( Ar, Owner );
		WORD* Src = (WORD*)LegacyRawPointIndices.Lock(LOCK_READ_ONLY);

		RawPointIndices.Lock(LOCK_READ_WRITE);
		INT* Dest = (INT*)RawPointIndices.Realloc( LegacyRawPointIndices.GetElementCount() );
		for( INT I = 0; I < LegacyRawPointIndices.GetElementCount(); ++I )
		{
			Dest[I] = Src[I];
		}
		LegacyRawPointIndices.Unlock();
		RawPointIndices.Unlock();
	}
	else
	{
		RawPointIndices.Serialize( Ar, Owner );
	}

	USkeletalMesh* SkelMeshOwner = CastChecked<USkeletalMesh>(Owner);

	if( Ar.IsLoading() )
	{
		// set cpu skinning flag on the vertex buffer so that the resource arrays know if they need to be CPU accessible
		VertexBufferGPUSkin.SetUseCPUSkinning(SkelMeshOwner->bForceCPUSkinning);
	}
	if( Ar.Ver() < VER_ADDED_MULTIPLE_UVS_TO_SKELETAL_MESH )
	{
		// There is only one texture coordinate set if this LOD was created before we supported multiple UV's
		NumTexCoords = 1;
	}
	else
	{
		Ar << NumTexCoords;
	}

	Ar << VertexBufferGPUSkin;

	// Ensure backwards compatibility with old packages and only serialize color data if the mesh has vertex colors.
	if( Ar.Ver() >= VER_ADDED_SKELETAL_MESH_VERTEX_COLORS && SkelMeshOwner->bHasVertexColors)
	{
		Ar << ColorVertexBuffer;
	}

	if( Ar.Ver() >= VER_ADDED_EXTRA_SKELMESH_VERTEX_INFLUENCES )
	{
		Ar << VertexInfluences;
	}

	if ( Ar.Ver() >= VER_CRACK_FREE_DISPLACEMENT_SUPPORT )
	{
		Ar << AdjacencyMultiSizeIndexContainer;
	}

	// validate sections and reset incorrect sorting mode
	if ( Ar.IsLoading() )
	{
		const INT kNumIndicesPerPrimitive = 3;
		const INT kNumSetsOfIndices = 2;
		for (INT IdxSection = 0, PreLastSection = Sections.Num() - 1; IdxSection < PreLastSection; ++IdxSection)
		{
			FSkelMeshSection & Section = Sections( IdxSection );
			if (TRISORT_CustomLeftRight == Section.TriangleSorting)
			{
				DWORD IndicesInSection = Sections( IdxSection + 1 ).BaseIndex - Section.BaseIndex;
				if (Section.NumTriangles * kNumIndicesPerPrimitive * kNumSetsOfIndices > IndicesInSection)
				{
					warnf( TEXT( "Section %d in LOD model %d of object %s doesn't have enough indices (%d, while %d are needed) to allow TRISORT_CustomLeftRight mode, resetting to TRISORT_None" ),
						IdxSection, Idx, *Owner->GetName(),
						IndicesInSection, Section.NumTriangles * kNumIndicesPerPrimitive * kNumSetsOfIndices
						);
					Section.TriangleSorting = TRISORT_None;
				}
			}
		}

		// last section is special case
		FSkelMeshSection & Section = Sections( Sections.Num() - 1 );
		if (TRISORT_CustomLeftRight == Section.TriangleSorting)
		{
			DWORD IndicesInSection = MultiSizeIndexContainer.GetIndexBuffer()->Num() - Sections( Sections.Num() - 1 ).BaseIndex;
			if (Section.NumTriangles * kNumIndicesPerPrimitive * kNumSetsOfIndices > IndicesInSection)
			{
				warnf( TEXT( "Section %d in LOD model %d of object %s doesn't have enough indices (%d, while %d are needed) to allow TRISORT_CustomLeftRight mode, resetting to TRISORT_None" ),
					Sections.Num() - 1, Idx, *Owner->GetName(),
					IndicesInSection, Section.NumTriangles * kNumIndicesPerPrimitive * kNumSetsOfIndices
					);
				Section.TriangleSorting = TRISORT_None;
			}
		}
	}
#endif
}

/**
 * Returns the size of the object/ resource for display to artists/ LDs in the Editor.
 *
 * @return size of resource as to be displayed to artists/ LDs in the Editor.
 */
INT USkeletalMesh::GetResourceSize()
{
	if (GExclusiveResourceSizeMode)
	{
		return 0;
	}
	else
	{
		FArchiveCountMem CountBytesSize( this );
		INT ResourceSize = CountBytesSize.GetNum();
		return ResourceSize;
	}
}

/**
 * Operator for MemCount only, so it only serializes the arrays that needs to be counted.
 */
FArchive &operator<<( FArchive& Ar, FTriangleSortSettings& S )
{
	Ar << S.TriangleSorting;
	Ar << S.CustomLeftRightAxis;
	Ar << S.CustomLeftRightBoneName;
	return Ar;
}

FArchive &operator<<( FArchive& Ar, FSkeletalMeshLODInfo& I )
{
	Ar << I.LODMaterialMap;
	Ar << I.bEnableShadowCasting;
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	Ar << I.TriangleSortSettings;
#endif
	return Ar;
}

/** 
 * Serialize 
 */
void USkeletalMesh::Serialize( FArchive& Ar )
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	Super::Serialize(Ar);

	if (Ar.LicenseeVer() >= VER_TD_MESH_VARIABLE_UV_COUNT)
	{
		Ar << NumUVSets;
	}
	else
	{
		NumUVSets = 1;
	}
	Ar << Bounds << Materials << Origin << RotOrigin << RefSkeleton << SkeletalDepth;
	LODModels.Serialize(Ar,this);
	if (!Ar.IsLoading() && !Ar.IsSaving())
	{
		Ar << RefBasesInvMatrix;
		ClothMesh.CountBytes(Ar);
		ClothMeshScale.CountBytes(Ar);
		Ar << ClothTornTriMap;
	}
	Ar << NameIndexMap << PerPolyBoneKDOPs;

	if (Ar.IsLoading() && GIsClient && !GIsEditor && !GIsUCC)
	{
		StripData(static_cast<UE3::EPlatformType>(UE3::PLATFORM_Xbox360 | UE3::PLATFORM_PS3),FALSE);
	}
#else
	Super::Serialize(Ar);

	Ar << Bounds;
 	Ar << Materials;
	Ar << Origin << RotOrigin;
	Ar << RefSkeleton;			// Reference skeleton.
	Ar << SkeletalDepth;		// How many bones beep the heirarchy goes.
	LODModels.Serialize( Ar, this );
	// make sure we're counting properly
	if (!Ar.IsLoading() && !Ar.IsSaving())
	{
		// adding all native, but non serialized variables
		// I didn't see this gets caught here, but if gets called, I need to properly changed to right format.
		if (Ar.Ver() < VER_FBONEATOM_QUATERNION_TRANSFORM_SUPPORT)
		{
			check(0);
			TArray<FMatrix> OldRefBasesInvMatrix;
			Ar << OldRefBasesInvMatrix;
			RefBasesInvMatrix.Empty();
			RefBasesInvMatrix.Add(OldRefBasesInvMatrix.Num());
			for (INT I=0; I<OldRefBasesInvMatrix.Num(); ++I)
			{
				RefBasesInvMatrix(I) = FBoneAtom(OldRefBasesInvMatrix(I));
			}
		}
		else
		{
			Ar << RefBasesInvMatrix;
		}
		ClothMesh.CountBytes(Ar);
		ClothMeshScale.CountBytes(Ar);
		Ar << ClothTornTriMap;
		CachedSoftBodyMeshes.CountBytes(Ar);
		CachedSoftBodyMeshScales.CountBytes(Ar);
	}

	Ar << NameIndexMap;
	Ar << PerPolyBoneKDOPs;

	if (Ar.Ver() >= VER_ADDED_EXTRA_SKELMESH_VERTEX_INFLUENCE_MAPPING)
	{
		Ar << BoneBreakNames;
		if (Ar.Ver() >= VER_ADDED_EXTRA_SKELMESH_VERTEX_INFLUENCE_CUSTOM_MAPPING)
		{
			Ar << BoneBreakOptions;
		}
		else if ( Ar.IsLoading() )
		{
			BoneBreakOptions.Empty(BoneBreakNames.Num());
			// add empty ones - this is by default BONEBREAK_SoftPreferred
			BoneBreakOptions.AddZeroed(BoneBreakNames.Num());
		}
	}
	else if (Ar.IsLoading())
	{
		BoneBreakNames.Empty();
		BoneBreakOptions.Empty();
	}

	if ( Ar.Ver() < VER_APEX_CLOTHING )
	{
		ClothingAssets.Empty();
		if ( Materials.Num() > 0 )
		{
			ClothingAssets.Add( Materials.Num());
			for (INT i=0; i<Materials.Num(); i++)
			{
				ClothingAssets(i) = NULL;
			}
		}
	}
	else
	{
		Ar << ClothingAssets;
	}
	if ( Ar.Ver() >= VER_DYNAMICTEXTUREINSTANCES )
	{
		Ar << CachedStreamingTextureFactors;
	}

	if ( Ar.Ver() >= VER_SKELETAL_MESH_SIMPLIFICATION )
	{
		SourceData.Serialize( Ar, this );
	}

#if WITH_EDITOR && WITH_D3D11_TESSELLATION
	if (!GUseSeekFreeLoading && !(GCookingTarget & UE3::PLATFORM_Console))
	{
		UBOOL bShouldCheckAdjacencyInformation = FALSE;
		GConfig->GetBool( TEXT("UnrealEd.PropertyFilters"), TEXT("bShowD3D11Properties"), bShouldCheckAdjacencyInformation, GEditorUserSettingsIni );
		if ( bShouldCheckAdjacencyInformation )
		{
			for ( INT LODIndex = 0; LODIndex < LODModels.Num(); ++LODIndex )
			{
				FStaticLODModel& LODModel = LODModels( LODIndex );
				if ( !LODModel.AdjacencyMultiSizeIndexContainer.IsIndexBufferValid() )
				{
					TArray<FSoftSkinVertex> Vertices;
					FMultiSizeIndexContainerData IndexData;
					FMultiSizeIndexContainerData AdjacencyIndexData;

					warnf( TEXT("Building adjacency information for skeletal mesh '%s'."), *GetPathName() );
					LODModel.GetVertices( Vertices );
					LODModel.MultiSizeIndexContainer.GetIndexBufferData( IndexData );
					AdjacencyIndexData.bNeedsCPUAccess = IndexData.bNeedsCPUAccess;
					AdjacencyIndexData.bSetUpForInstancing = IndexData.bSetUpForInstancing;
					AdjacencyIndexData.DataTypeSize = IndexData.DataTypeSize;
					AdjacencyIndexData.NumVertsPerInstance = IndexData.NumVertsPerInstance;
					BuildSkeletalAdjacencyIndexBuffer( Vertices, LODModel.NumTexCoords, IndexData.Indices, AdjacencyIndexData.Indices );
					LODModel.AdjacencyMultiSizeIndexContainer.RebuildIndexBuffer( AdjacencyIndexData );
				}
			}
		}
	}
#endif // #if WITH_EDITOR && WITH_D3D11_TESSELLATION

#if !CONSOLE
	// Strip away loaded Editor-only data if we're a client and never care about saving.
	if( Ar.IsLoading() && GIsClient && !GIsEditor && !GIsUCC )
	{
		// Console platform is not a mistake, this ensures that as much as possible will be tossed.
		StripData( (UE3::EPlatformType)(UE3::PLATFORM_Console | UE3::PLATFORM_WindowsConsole), FALSE );
	}
#endif
#endif
}

/** Clear and create the NameIndexMap of bone name to bone index. */
void USkeletalMesh::InitNameIndexMap()
{
	// Start by clearing the current map.
	NameIndexMap.Empty();

	// Then iterate over each bone, adding the name and bone index.
	for(INT i=0; i<RefSkeleton.Num(); i++)
	{
		FName BoneName = RefSkeleton(i).Name;
		if(BoneName != NAME_None)
		{
			NameIndexMap.Set(BoneName, i);
		}
	}
}

/**
 * Match up startbone by name. Also allows the attachment tag aliases.
 * Pretty much the same as USkeletalMeshComponent::MatchRefBone
 */
INT USkeletalMesh::MatchRefBone(FName StartBoneName) const
{
	INT BoneIndex = INDEX_NONE;
	if( StartBoneName != NAME_None )
	{
		const INT* IndexPtr = NameIndexMap.Find(StartBoneName);
		if(IndexPtr)
		{
			BoneIndex = *IndexPtr;
		}
	}
	return BoneIndex;
}

/** 
 * Postload 
 */
void USkeletalMesh::PostLoad()
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	Super::PostLoad();

	if (LODInfo.Num() != LODModels.Num())
	{
		LODInfo.Empty(LODModels.Num());
		LODInfo.AddZeroed(LODModels.Num());
		for (INT Idx = 0; Idx < LODModels.Num(); ++Idx)
		{
			FSkeletalMeshLODInfo& Info = LODInfo(Idx);
			Info.LODHysteresis = 0.02f;
			const INT NumSections = LODModels(Idx).Sections.Num();
			Info.bEnableShadowCasting.Empty(NumSections);
			for (INT Section = 0; Section < NumSections; ++Section)
			{
				Info.bEnableShadowCasting.AddItem(TRUE);
			}
		}
	}
	if (!GIsCooking && !bUseFullPrecisionUVs && !GVertexElementTypeSupport.IsSupported(VET_Half2))
	{
		bUseFullPrecisionUVs = TRUE;
		for (INT Idx = 0; Idx < LODModels.Num(); ++Idx)
		{
			FSkeletalMeshVertexBuffer& Buffer = LODModels(Idx).VertexBufferGPUSkin;
			switch (Buffer.GetNumTexCoords())
			{
			case 1: Buffer.ConvertToFullPrecisionUVs<1>(); break;
			case 2: Buffer.ConvertToFullPrecisionUVs<2>(); break;
			case 3: Buffer.ConvertToFullPrecisionUVs<3>(); break;
			case 4: Buffer.ConvertToFullPrecisionUVs<4>(); break;
			}
		}
	}
	InitResources();
	CalculateInvRefMatrices();
	if (!NameIndexMap.Num())
	{
		InitNameIndexMap();
	}
	if (!SkelMeshGUID.IsValid())
	{
		SkelMeshGUID = appCreateGuid();
		MarkPackageDirty();
	}
#else
	Super::PostLoad();

#if WITH_EDITOR && !WITH_SIMPLYGON
	if ( bHasBeenSimplified && SourceData.IsInitialized() )
	{
		// All LODs need to be removed as they may have been generated by Simplygon.
		for ( INT LODIndex = LODModels.Num() - 1; LODIndex >= 0; --LODIndex )
		{
			if ( LODIndex > 0 && LODInfo.IsValidIndex( LODIndex ) && LODInfo( LODIndex ).bHasBeenSimplified == TRUE )
			{
				LODModels.Remove( LODIndex );
				LODInfo.Remove( LODIndex );
			}
		}

		if ( LODModels.Num() && LODInfo.Num() && LODInfo(0).bHasBeenSimplified == TRUE )
		{
			// Rebuild the base LOD from the source model.
			FStaticLODModel* SrcModel = SourceData.GetModel();

			// Create a new model.
			FStaticLODModel** LODModelsArray = LODModels.GetTypedData();
			delete LODModelsArray[0];
			FStaticLODModel* NewModel = new FStaticLODModel();
			LODModelsArray[0] = NewModel;

			// Bulk data arrays need to be locked before a copy can be made.
			SrcModel->RawPointIndices.Lock( LOCK_READ_ONLY );
			SrcModel->LegacyRawPointIndices.Lock( LOCK_READ_ONLY );
			*NewModel = *SrcModel;
			SrcModel->RawPointIndices.Unlock();
			SrcModel->LegacyRawPointIndices.Unlock();

			// The index buffer needs to be rebuilt on copy.
			FMultiSizeIndexContainerData IndexBufferData;
			SrcModel->MultiSizeIndexContainer.GetIndexBufferData( IndexBufferData );
			NewModel->MultiSizeIndexContainer.RebuildIndexBuffer( IndexBufferData );

			// Clear the simplified flag.
			LODInfo(0).bHasBeenSimplified = FALSE;

			// Required bones need to be recalculated.
			NewModel->RequiredBones.Empty();
			CalculateRequiredBones( 0 );

			// Build vertex buffers.
			NewModel->BuildVertexBuffers( this, !LODInfo(0).bDisableCompression );

			// Update per-poly kDOPs.
			UpdatePerPolyKDOPs();
		}

		// Clear optimization settings and the simplified flag.
		bHasBeenSimplified = FALSE;
		OptimizationSettings.Empty();

		warnf( LocalizeSecure( LocalizeUnrealEd( TEXT("MeshSimp_LicenseRequired_F") ), *GetPathName() ) );
	}
#endif // #if WITH_EDITOR && !WITH_SIMPLYGON

	// If LODInfo is missing - create array of correct size.
	if( LODInfo.Num() != LODModels.Num() )
	{
		LODInfo.Empty(LODModels.Num());
		LODInfo.AddZeroed(LODModels.Num());

		for(INT i=0; i<LODInfo.Num(); i++)
		{
			LODInfo(i).LODHysteresis = 0.02f;

			// Presize the per-section shadow array.
			LODInfo(i).bEnableShadowCasting.Empty( LODModels(i).Sections.Num() );
			for ( INT SectionIndex = 0 ; SectionIndex < LODModels(i).Sections.Num() ; ++SectionIndex )
			{
				LODInfo(i).bEnableShadowCasting.AddItem( TRUE );
			}
		}
	}

	for(INT LodIndex=0; LodIndex<LODInfo.Num(); LodIndex++)
	{
		FSkeletalMeshLODInfo& ThisLODInfo = LODInfo(LodIndex);
		FStaticLODModel& ThisLODModel = LODModels(LodIndex);

		// Presize the per-section TriangleSortSettings array
		if( ThisLODInfo.TriangleSortSettings.Num() > ThisLODModel.Sections.Num() )
		{
			ThisLODInfo.TriangleSortSettings.Remove( ThisLODModel.Sections.Num(), ThisLODInfo.TriangleSortSettings.Num()-ThisLODModel.Sections.Num() );
		}
		else
		if( ThisLODModel.Sections.Num() > ThisLODInfo.TriangleSortSettings.Num() )
		{
			ThisLODInfo.TriangleSortSettings.AddZeroed( ThisLODModel.Sections.Num()-ThisLODInfo.TriangleSortSettings.Num() );
		}
	}

	// Make sure the alternate vertex influence weight sets are updated as there are some pieces
	// of data for them that are not serialized and need to be initialized here, especially in
	// the case of custom left/right triangle sorting
	for( INT LodIndex = 0; LodIndex < LODInfo.Num(); LodIndex++ )
	{
		LODModels(LodIndex).UpdateTriangleSortingForAltVertexInfluences();
	}

	if( GetLinker() && (GetLinker()->Ver() < VER_ADDED_SKELETAL_MESH_SORTING_LEFTRIGHT_BONE) )
	{
		for(INT LodIndex=0; LodIndex<LODInfo.Num(); LodIndex++)
		{
			FSkeletalMeshLODInfo& ThisLODInfo = LODInfo(LodIndex);
			FStaticLODModel& ThisLODModel = LODModels(LodIndex);

			// Fix up any mismatch in the TriangleSorting between LODInfo and Section
			// There was a bug in the mesh reimport code that failed to update the LODInfo or 
			// initialize it
			for ( INT SectionIndex = 0 ; SectionIndex < ThisLODModel.Sections.Num() ; ++SectionIndex )
			{
				if( SectionIndex < ThisLODInfo.OLD_TriangleSorting.Num() && 
					ThisLODInfo.OLD_TriangleSorting(SectionIndex) != ThisLODModel.Sections(SectionIndex).TriangleSorting )
				{
					debugf(NAME_Warning, TEXT("Fixing up incorrect TriangleSorting setting for %s LOD %d section %d (%d vs %d)"), *GetPathName(), LodIndex, SectionIndex, ThisLODInfo.OLD_TriangleSorting(SectionIndex), ThisLODModel.Sections(SectionIndex).TriangleSorting);
					ThisLODModel.Sections(SectionIndex).TriangleSorting = TRISORT_None;
					ThisLODInfo.OLD_TriangleSorting(SectionIndex) = TRISORT_None;
				}
			}

			// Copy the data from the OLD_TriangleSorting array.
			for ( INT SectionIndex = 0 ; SectionIndex < ThisLODModel.Sections.Num() ; ++SectionIndex )
			{
				if( SectionIndex < ThisLODInfo.OLD_TriangleSorting.Num() )
				{
					ThisLODInfo.TriangleSortSettings(SectionIndex).TriangleSorting = ThisLODInfo.OLD_TriangleSorting(SectionIndex);
				}
			}
		}
	}

	// Revert to using 32 bit Float UVs on hardware that doesn't support rendering with 16 bit Float UVs 
	if( !GIsCooking && !bUseFullPrecisionUVs && !GVertexElementTypeSupport.IsSupported(VET_Half2) )
	{
		bUseFullPrecisionUVs=TRUE;
		// convert each LOD level to 32 bit UVs
		for( INT LODIdx=0; LODIdx < LODModels.Num(); LODIdx++ )
		{
			FStaticLODModel& LODModel = LODModels(LODIdx);
			// Determine the correct version of ConvertToFullPrecisionUVs based on the number of UVs in the vertex buffer
			const UINT NumTexCoords = LODModel.VertexBufferGPUSkin.GetNumTexCoords();
			switch(NumTexCoords)
			{
			case 1: LODModel.VertexBufferGPUSkin.ConvertToFullPrecisionUVs<1>(); break;
			case 2: LODModel.VertexBufferGPUSkin.ConvertToFullPrecisionUVs<2>(); break; 
			case 3: LODModel.VertexBufferGPUSkin.ConvertToFullPrecisionUVs<3>(); break; 
			case 4: LODModel.VertexBufferGPUSkin.ConvertToFullPrecisionUVs<4>(); break; 
			}
		}
	}

	//Fix up optimization setting normal mode which has now been deprecated.
	if( GetLinkerVersion() < VER_ADDED_EXTRA_MESH_OPTIMIZATION_SETTINGS )
	{
		for( INT SettingsIndex = 0; SettingsIndex < OptimizationSettings.Num(); ++SettingsIndex)
		{
			FSkeletalMeshOptimizationSettings& Settings = OptimizationSettings(SettingsIndex);
			BYTE NormalMode = Settings.NormalMode_DEPRECATED;

			const FLOAT NormalThresholdTable[] =
			{
				60.0f, // Recompute
				80.0f, // Recompute (Smooth)
				45.0f  // Recompute (Hard)
			};

			Settings.bRecalcNormals = TRUE;
			Settings.NormalsThreshold = NormalThresholdTable[NormalMode];
			
			//Set defaults
			Settings.WeldingThreshold = THRESH_POINTS_ARE_SAME * 4.0f;
			Settings.ReductionMethod = SMOT_MaxDeviation;
			Settings.NumOfTrianglesPercentage = 1.0f;
			Settings.BoneReductionRatio = 1.0f;
			Settings.MaxBonesPerVertex = 4;
		}
	}
	
	// initialize rendering resources
	if (!GIsUCC)
	{
		InitResources();
	}

	CalculateInvRefMatrices();

	// If the name->index is empty - build now (for old content)
	if(NameIndexMap.Num() == 0)
	{
		InitNameIndexMap();
	}

	// Create run time UID	
	SkelMeshRUID = appCreateRuntimeUID();
#if WITH_APEX
	if(ClothingAssets.Num() > 0 && ClothingLodMap.Num() == 0)
	{
		InitClothingLod();
	}
#endif
#endif
}

void USkeletalMesh::CalculateInvRefMatrices()
{
	if( RefBasesInvMatrix.Num() != RefSkeleton.Num() )
	{
		RefBasesInvMatrix.Empty(RefSkeleton.Num());
		RefBasesInvMatrix.Add(RefSkeleton.Num());

		// Temporary storage for calculating mesh-space ref pose
		TArray<FMatrix> RefBases;
		RefBases.Add( RefSkeleton.Num() );

		// Precompute the Mesh.RefBasesInverse.
		for( INT b=0; b<RefSkeleton.Num(); b++)
		{
			// Make sure quaternions are normalized. It's a little scary that we can get ref skeletons not normalized!
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
			FQuat Orientation = RefSkeleton(b).BonePos.Orientation;
			Orientation.Normalize();
			RefSkeleton(b).BonePos.Orientation = Orientation;
#else
			RefSkeleton(b).BonePos.Orientation.Normalize();
#endif
			// Render the default pose.
			RefBases(b) = GetRefPoseMatrix(b);

			// Construct mesh-space skeletal hierarchy.
			if( b>0 )
			{
				INT Parent = RefSkeleton(b).ParentIndex;
				RefBases(b) = RefBases(b) * RefBases(Parent);
			}

			// Precompute inverse so we can use from-refpose-skin vertices.
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
			RefBasesInvMatrix(b) = RefBases(b).Inverse();
#else
			RefBasesInvMatrix(b) = FBoneAtom(RefBases(b).Inverse());
#endif 
		}
	}
}

void FStaticLODModel::InitResources(class USkeletalMesh* Parent)
{
	check(Parent);
	INC_DWORD_STAT_BY( STAT_SkeletalMeshIndexMemory, MultiSizeIndexContainer.IsIndexBufferValid() ? (MultiSizeIndexContainer.GetIndexBuffer()->Num() * MultiSizeIndexContainer.GetDataTypeSize()) : 0 );
	
	MultiSizeIndexContainer.InitResources();

	if( !Parent->IsCPUSkinned() )
	{
		INC_DWORD_STAT_BY( STAT_SkeletalMeshVertexMemory, VertexBufferGPUSkin.GetVertexDataSize() );
        BeginInitResource(&VertexBufferGPUSkin);
	}

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	for (INT VertexInfluenceIdx = 0; VertexInfluenceIdx<VertexInfluences.Num(); VertexInfluenceIdx++)
	{
		BeginInitResource(&VertexInfluences(VertexInfluenceIdx));
	}

	if( Parent->bHasVertexColors )
	{	
		// Only init the color buffer if the mesh has vertex colors
		INC_DWORD_STAT_BY( STAT_SkeletalMeshVertexMemory, ColorVertexBuffer.GetVertexDataSize() );
		BeginInitResource(&ColorVertexBuffer);
	}

#if WITH_D3D11_TESSELLATION
	if( GRHIShaderPlatform == SP_PCD3D_SM5 ) 
	{
		AdjacencyMultiSizeIndexContainer.InitResources();
		INC_DWORD_STAT_BY( STAT_SkeletalMeshIndexMemory, AdjacencyMultiSizeIndexContainer.IsIndexBufferValid() ? (AdjacencyMultiSizeIndexContainer.GetIndexBuffer()->Num() * AdjacencyMultiSizeIndexContainer.GetDataTypeSize()) : 0 );
	}
#endif
#endif
}

void FStaticLODModel::ReleaseResources()
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	DEC_DWORD_STAT_BY(STAT_SkeletalMeshIndexMemory, MultiSizeIndexContainer.IsIndexBufferValid() ?
		MultiSizeIndexContainer.GetIndexBuffer()->Num()*MultiSizeIndexContainer.GetDataTypeSize() : 0);
	DEC_DWORD_STAT_BY(STAT_SkeletalMeshVertexMemory, VertexBufferGPUSkin.GetVertexDataSize());
	MultiSizeIndexContainer.ReleaseResources();
	BeginReleaseResource(&VertexBufferGPUSkin);
#else
	DEC_DWORD_STAT_BY( STAT_SkeletalMeshIndexMemory, MultiSizeIndexContainer.IsIndexBufferValid() ? (MultiSizeIndexContainer.GetIndexBuffer()->Num() * MultiSizeIndexContainer.GetDataTypeSize()) : 0 );
	DEC_DWORD_STAT_BY( STAT_SkeletalMeshVertexMemory, VertexBufferGPUSkin.GetVertexDataSize() );
	DEC_DWORD_STAT_BY( STAT_SkeletalMeshVertexMemory, ColorVertexBuffer.GetVertexDataSize() );

	MultiSizeIndexContainer.ReleaseResources();
	AdjacencyMultiSizeIndexContainer.ReleaseResources();

	BeginReleaseResource(&VertexBufferGPUSkin);
	BeginReleaseResource(&ColorVertexBuffer);

	for (INT VertexInfluenceIdx = 0; VertexInfluenceIdx<VertexInfluences.Num(); VertexInfluenceIdx++)
	{
		DEC_DWORD_STAT_BY( STAT_SkeletalMeshIndexMemory, AdjacencyMultiSizeIndexContainer.IsIndexBufferValid() ? (AdjacencyMultiSizeIndexContainer.GetIndexBuffer()->Num() * AdjacencyMultiSizeIndexContainer.GetDataTypeSize()) : 0 );
		BeginReleaseResource(&VertexInfluences(VertexInfluenceIdx));
	}

#endif
}

void USkeletalMesh::InitResources()
{
	// initialize resources for each lod
	for( INT LODIndex = 0;LODIndex < LODModels.Num();LODIndex++ )
	{
		LODModels(LODIndex).InitResources(this);
	}
}

void USkeletalMesh::ReleaseResources()
{
	// release resources for each lod
	for( INT LODIndex = 0;LODIndex < LODModels.Num();LODIndex++ )
	{
		LODModels(LODIndex).ReleaseResources();
	}

	// insert a fence to signal when these commands completed
	ReleaseResourcesFence.BeginFence();
}

UBOOL USkeletalMesh::IsCPUSkinned() const
{
	// Only use GPU skinning if all the chunks in the mesh use fewer than MAX_GPUSKIN_BONES simultaneous bones.
	UBOOL bUseCPUSkinning = bForceCPUSkinning;

	if (!bUseCPUSkinning && LODModels.Num())
	{
		for (INT ChunkIndex = 0; ChunkIndex < LODModels(0).Chunks.Num(); ChunkIndex++)
		{
			if (LODModels(0).Chunks(ChunkIndex).BoneMap.Num() > MAX_GPUSKIN_BONES)
			{
				debugf(TEXT("'%s' has too many bones (%d) for GPU skinning"), *GetFullName(), LODModels(0).Chunks(ChunkIndex).BoneMap.Num());
				bUseCPUSkinning = TRUE;
				break;
			}
		}
	}

	return bUseCPUSkinning;
}

FMatrix USkeletalMesh::GetRefPoseMatrix( INT BoneIndex ) const
{
	check( BoneIndex >= 0 && BoneIndex < RefSkeleton.Num() );
	return FQuatRotationTranslationMatrix( RefSkeleton(BoneIndex).BonePos.Orientation, RefSkeleton(BoneIndex).BonePos.Position );
}

void USkeletalMesh::StripData(UE3::EPlatformType PlatformsToKeep, UBOOL bStripLargeEditorData)
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	if (LODModels.Num())
	{
		const INT PlatformBias = PlatformsToKeep == UE3::PLATFORM_Xbox360 ? LODBiasXbox360 :
			PlatformsToKeep == UE3::PLATFORM_PS3 ? LODBiasPS3 : LODBiasPC;
		const INT NumRemoved = Clamp(PlatformBias,0,LODModels.Num()-1);
		for (INT Idx = 0; Idx < NumRemoved; ++Idx)
		{
			FStaticLODModel& LOD = LODModels(Idx);
			LOD.MultiSizeIndexContainer.ReleaseResources();
			BeginReleaseResource(&LOD.VertexBufferGPUSkin);
		}
		if (NumRemoved)
		{
			LODModels.Remove(0,NumRemoved);
			LODInfo.Remove(0,NumRemoved);
		}
	}
	if ((PlatformsToKeep & (UE3::PLATFORM_Xbox360 | UE3::PLATFORM_PS3)) || GIsCookingForDemo)
	{
		for (INT Idx = 0; Idx < LODModels.Num(); ++Idx)
		{
			FStaticLODModel& LOD = LODModels(Idx);
			LOD.LegacyRawPointIndices.RemoveBulkData();
			for (INT Chunk = 0; Chunk < LOD.Chunks.Num(); ++Chunk)
			{
				LOD.Chunks(Chunk).RigidVertices.Empty();
				LOD.Chunks(Chunk).SoftVertices.Empty();
			}
		}
	}
#else
	Super::StripData(PlatformsToKeep, bStripLargeEditorData); 

#if WITH_EDITORONLY_DATA
	// if we aren't keeping any non-stripped platforms, we can remove the data
	if (!(PlatformsToKeep & ~UE3::PLATFORM_Stripped) || GIsCookingForDemo)
	{
		for( INT LODIdx=0; LODIdx < LODModels.Num(); LODIdx++ )
		{
			FStaticLODModel& LODModel = LODModels(LODIdx);

			LODModel.RawPointIndices.RemoveBulkData();
			LODModel.LegacyRawPointIndices.RemoveBulkData();

			for( INT ChunkIdx=0; ChunkIdx < LODModel.Chunks.Num(); ChunkIdx++ )
			{
				FSkelMeshChunk& Chunk = LODModel.Chunks(ChunkIdx);
				// stored in vertex buffer
				Chunk.RigidVertices.Empty();
				Chunk.SoftVertices.Empty();
			}
		}

		// Source data is not needed in stripped builds.
		SourceData.Clear();
		OptimizationSettings.Empty();
	}

	// Only Windows needs the adjacency index buffer. Always strip it if tessellation is disabled.
#if WITH_D3D11_TESSELLATION
	if( !(PlatformsToKeep & (UE3::PLATFORM_Windows | UE3::PLATFORM_WindowsConsole)) )
#endif // #if WITH_D3D11_TESSELLATION
	{
		for( INT LODIdx=0; LODIdx < LODModels.Num(); LODIdx++ )
		{
			FStaticLODModel& LODModel = LODModels(LODIdx);
			LODModel.AdjacencyMultiSizeIndexContainer.StripData();
		}
	}

	//Dedicated servers don't need vertex/index buffer data, so
	// toss if the only platform to keep is WindowsServer
	if (!(PlatformsToKeep & ~UE3::PLATFORM_WindowsServer))
	{
		for( INT LODIdx=0; LODIdx < LODModels.Num(); LODIdx++ )
		{
			FStaticLODModel& LODModel = LODModels(LODIdx);
								  
			//Strip Index/Vertex buffers
			LODModel.VertexBufferGPUSkin.CleanUp();
			LODModel.ColorVertexBuffer.CleanUp();
			LODModel.MultiSizeIndexContainer.StripData();

			//Gore mesh vertex influence data
			LODModel.VertexInfluences.Empty();

			//Zero out some counts for safety
			LODModel.NumVertices = 0;
			for (INT SectionIdx = 0; SectionIdx < LODModel.Sections.Num(); SectionIdx++)
			{
				FSkelMeshSection& Section = LODModel.Sections(SectionIdx);
				Section.NumTriangles = 0;
				Section.BaseIndex = 0;
			}

			for (INT ChunkIdx = 0; ChunkIdx < LODModel.Chunks.Num(); ChunkIdx++)
			{
			   FSkelMeshChunk& Chunk = LODModel.Chunks(ChunkIdx);
			   Chunk.BaseVertexIndex = 0;
			}
		}
	}
#endif // WITH_EDITORONLY_DATA
#endif
}

void USkeletalMesh::BeginDestroy()
{
	Super::BeginDestroy();

	// Release the mesh's render resources.
	ReleaseResources();
}

UBOOL USkeletalMesh::IsReadyForFinishDestroy()
{
	// see if we have hit the resource flush fence
	return ReleaseResourcesFence.GetNumPendingFences() == 0;
}

void USkeletalMesh::PreEditChange(UProperty* PropertyAboutToChange)
{
	Super::PreEditChange(PropertyAboutToChange);

	// Release the mesh's render resources.
	ReleaseResources();

	// Flush the resource release commands to the rendering thread to ensure that the edit change doesn't occur while a resource is still
	// allocated, and potentially accessing the mesh data.
	ReleaseResourcesFence.Wait();
}

void USkeletalMesh::PostDuplicate()
{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
	Super::PostDuplicate();
	SkelMeshGUID = appCreateGuid();
#else
	Super::PostDuplicate();
	SkelMeshRUID = appCreateRuntimeUID();
#endif
}

FMultiSizeIndexContainer::~FMultiSizeIndexContainer()
{
	if (IndexBuffer)
	{
		delete IndexBuffer;
	}
}

void FMultiSizeIndexContainer::InitResources()
{
	check(IsInGameThread());
	if( IndexBuffer )
	{
		BeginInitResource( IndexBuffer );
	}
}

void FMultiSizeIndexContainer::ReleaseResources()
{
	check(IsInGameThread());
	if( IndexBuffer )
	{
		BeginReleaseResource( IndexBuffer );
	}
}

INT FStaticLODModel::GetTotalFaces()
{
	INT TotalFaces = 0;
	for(INT i=0; i<Sections.Num(); i++)
	{
		TotalFaces += Sections(i).NumTriangles;
	}

	return TotalFaces;
}

void USkeletalMesh::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	UBOOL bFullPrecisionUVsReallyChanged = FALSE;

	UProperty* PropertyThatChanged = PropertyChangedEvent.Property;

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	// reassure if UsePackedPosition == FALSE when ForceCPUSkinning == TRUE
	// if so, turn PackedPosition off to ensure users see same result as how it works internally
	if ( GIsEditor &&
		PropertyThatChanged && bForceCPUSkinning ) 
	{
		// make sure compression is disabled
		for( INT LODIndex = 0;LODIndex < LODModels.Num();LODIndex++ )
		{
			if ( !LODInfo(LODIndex).bDisableCompression )
			{
				LODInfo(LODIndex).bDisableCompression = TRUE;
				warnf(TEXT("Compression isn't supported for CPU skinning"));			
			}
		}
	}

#endif
	if( GIsEditor &&
		PropertyThatChanged &&
		PropertyThatChanged->GetFName() == FName(TEXT("bUseFullPrecisionUVs")) )
	{
		bFullPrecisionUVsReallyChanged = TRUE;
		if (!bUseFullPrecisionUVs && !GVertexElementTypeSupport.IsSupported(VET_Half2) )
		{
			bUseFullPrecisionUVs = TRUE;
			warnf(TEXT("16 bit UVs not supported. Reverting to 32 bit UVs"));			
			bFullPrecisionUVsReallyChanged = FALSE;
		}
	}

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	// Apply any triangle sorting changes
	if( PropertyThatChanged && PropertyThatChanged->GetFName() == FName(TEXT("TriangleSorting")) )
	{
		for( INT LODIndex = 0;LODIndex < LODModels.Num();LODIndex++ )
		{
			for( INT SectionIndex = 0; SectionIndex < LODModels(LODIndex).Sections.Num();SectionIndex++ )
			{
				LODModels(LODIndex).SortTriangles( this, SectionIndex, (ETriangleSortOption)LODInfo(LODIndex).TriangleSortSettings(SectionIndex).TriangleSorting );
			}
		}
	}

#endif
	// rebuild vertex buffers
	for( INT LODIndex = 0;LODIndex < LODModels.Num();LODIndex++ )
	{
#if defined(UE3_RETAIL_NATIVE_LOOKUP)
		LODModels(LODIndex).BuildVertexBuffers(this,FALSE);
#else
		LODModels(LODIndex).BuildVertexBuffers(this, !LODInfo(LODIndex).bDisableCompression);
#endif
	}

	// Reinitialize the mesh's render resources.
	InitResources();

	// Rebuild any per-poly collision data we want.
	UpdatePerPolyKDOPs();

	// invalidate the components that use the mesh 
	// when switching between cpu/gpu skinning or 16-bit UVs
 	if( ( GIsEditor && PropertyThatChanged && PropertyThatChanged->GetFName() == FName(TEXT("bForceCPUSkinning")) ) || 
		bFullPrecisionUVsReallyChanged )
	{
		TArray<AActor*> ActorsToUpdate;
		for( TObjectIterator<USkeletalMeshComponent> It; It; ++It )
		{
			USkeletalMeshComponent* MeshComponent = *It;
			if( MeshComponent && 
				!MeshComponent->IsTemplate() &&
				MeshComponent->SkeletalMesh == this )
			{
				FComponentReattachContext ReattachContext(MeshComponent);
			}
		}
	}	

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	if ( GIsEditor && PropertyThatChanged && PropertyThatChanged->GetName() == TEXT("StreamingDistanceMultiplier") )
	{
		// Allow recalculating the texture factor.
		CachedStreamingTextureFactors.Empty();
		// Recalculate in a few seconds.
		ULevel::TriggerStreamingDataRebuild();
	}
#endif

#if WITH_APEX
	if ( GIsEditor && PropertyThatChanged && PropertyThatChanged->GetName() == TEXT("ClothingAssets") )
	{
		InitClothingLod();
	}
#endif
	Super::PostEditChangeProperty(PropertyChangedEvent);
}

/** Reset the store of cooked cloth meshes. Need to make sure you are not actually using any when you call this. */
void USkeletalMesh::ClearClothMeshCache()
{
#if WITH_NOVODEX && !NX_DISABLE_CLOTH
	for (INT i = 0; i < ClothMesh.Num(); i++)
	{
		NxClothMesh* Mesh = static_cast<NxClothMesh*>(ClothMesh(i));
#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
		check(Mesh);
#endif
		GNovodexPendingKillClothMesh.AddItem(Mesh);
	}
	ClothMesh.Empty();
	ClothMeshScale.Empty();

	ClothTornTriMap.Empty();

#endif // WITH_NOVODEX
}

void USkeletalMesh::FinishDestroy()
{
	ClearClothMeshCache();
#if WITH_NOVODEX && !NX_DISABLE_SOFTBODY && !defined(UE3_RETAIL_NATIVE_LOOKUP)
	ClearSoftBodyMeshCache();
#endif	//#if WITH_NOVODEX
	Super::FinishDestroy();
}

void USkeletalMesh::PreSave()
{
	Super::PreSave();

#if WITH_EDITORONLY_DATA
	// Make sure collision data is up to date. Don't execute on default objects!
	// We also don't do this during cooking, because the chunk verts we need get stripped out.
	if(!IsTemplate() && !GIsCooking)
	{
		UpdatePerPolyKDOPs();
	}
#endif // WITH_EDITORONLY_DATA
}

FString USkeletalMesh::GetDesc()
{
	check(LODModels.Num() > 0);
	return FString::Printf( TEXT("%d Triangles, %d Bones"), LODModels(0).GetTotalFaces(), RefSkeleton.Num() );
}

FString USkeletalMesh::GetDetailedDescription( INT InIndex )
{
	FString Description = TEXT( "" );
	switch( InIndex )
	{
	case 0:
		Description = FString::Printf( TEXT( "%d Triangles" ), LODModels(0).GetTotalFaces() );
		break;
	case 1: 
		Description = FString::Printf( TEXT( "%d Bones" ), RefSkeleton.Num() );
		break;
	}
	return( Description );
}

/**
* Fill array with vertex position and tangent data from skel mesh chunks.
*
* @param Vertices Array to fill.
*/
void FStaticLODModel::GetVertices(TArray<FSoftSkinVertex>& Vertices) const
{
	Vertices.Empty(NumVertices);
	Vertices.Add(NumVertices);
        
	// Initialize the vertex data
	// All chunks are combined into one (rigid first, soft next)
	FSoftSkinVertex* DestVertex = (FSoftSkinVertex*)Vertices.GetData();
	for(INT ChunkIndex = 0;ChunkIndex < Chunks.Num();ChunkIndex++)
	{
		const FSkelMeshChunk& Chunk = Chunks(ChunkIndex);
		//check(Chunk.NumRigidVertices == Chunk.RigidVertices.Num());
		//check(Chunk.NumSoftVertices == Chunk.SoftVertices.Num());
		for(INT VertexIndex = 0;VertexIndex < Chunk.RigidVertices.Num();VertexIndex++)
		{
			const FRigidSkinVertex& SourceVertex = Chunk.RigidVertices(VertexIndex);
			DestVertex->Position = SourceVertex.Position;
			DestVertex->TangentX = SourceVertex.TangentX;
			DestVertex->TangentY = SourceVertex.TangentY;
			DestVertex->TangentZ = SourceVertex.TangentZ;
			// store the sign of the determinant in TangentZ.W
			DestVertex->TangentZ.Vector.W = GetBasisDeterminantSignByte( SourceVertex.TangentX, SourceVertex.TangentY, SourceVertex.TangentZ );

			// copy all texture coordinate sets
			appMemcpy( DestVertex->UVs, SourceVertex.UVs, sizeof(FVector2D)*MAX_TEXCOORDS );

			DestVertex->Color = SourceVertex.Color;
			DestVertex->InfluenceBones[0] = SourceVertex.Bone;
			DestVertex->InfluenceWeights[0] = 255;
			for(INT InfluenceIndex = 1;InfluenceIndex < MAX_INFLUENCES;InfluenceIndex++)
			{
				DestVertex->InfluenceBones[InfluenceIndex] = 0;
				DestVertex->InfluenceWeights[InfluenceIndex] = 0;
			}
			DestVertex++;
		}
		appMemcpy(DestVertex,Chunk.SoftVertices.GetData(),Chunk.SoftVertices.Num() * sizeof(FSoftSkinVertex));
		DestVertex += Chunk.SoftVertices.Num();
	}
}

/**
* Initialize position and tangent vertex buffers from skel mesh chunks
*
* @param Mesh Parent mesh
*/
void FStaticLODModel::BuildVertexBuffers(const class USkeletalMesh* Mesh, UBOOL bUsePackedPosition)
{
	check(Mesh);

	if( Mesh->GetOutermost()->PackageFlags & PKG_Cooked )
	{
		// Can't build vertex buffers from cooked data because 
		// chunk rigid/soft vertices are stripped by the cooker.
		return;
	}

	TArray<FSoftSkinVertex> Vertices;
	GetVertices(Vertices);

	// match UV precision for mesh vertex buffer to setting from parent mesh
	VertexBufferGPUSkin.SetUseFullPrecisionUVs(Mesh->bUseFullPrecisionUVs);
	// set CPU skinning on vertex buffer since it affects the type of TResourceArray needed
	VertexBufferGPUSkin.SetUseCPUSkinning(Mesh->IsCPUSkinned());
	// match packed position for mesh vertex buffer to setting from parent mesh if CPU skin is off
	VertexBufferGPUSkin.SetUsePackedPosition(!Mesh->IsCPUSkinned() && bUsePackedPosition);
	// Set the number of texture coordinate sets
	VertexBufferGPUSkin.SetNumTexCoords( NumTexCoords );

	// init vertex buffer with the vertex array
	VertexBufferGPUSkin.Init(Vertices);

#if !defined(UE3_RETAIL_NATIVE_LOOKUP)
	// Init the color buffer if this mesh has vertex colors.
	if( Mesh->bHasVertexColors )
	{
		ColorVertexBuffer.Init(Vertices);
	}
#endif
}

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
namespace UE3::RetailEditor
{
UBOOL HydrateRetailSkeletalMesh(USkeletalMesh& Dest, USkeletalMesh& Source)
{
	const auto Fail = [&Dest](INT LOD, const TCHAR* Why) -> UBOOL
	{
		warnf(NAME_Error, TEXT("Cannot author retail skeletal mesh %s LOD %d: %s"), *Dest.GetPathName(), LOD, Why);
		return FALSE;
	};
	if (&Dest == &Source || (Dest.GetOutermost()->PackageFlags & PKG_Cooked) ||
		!(Source.GetOutermost()->PackageFlags & PKG_Cooked) ||
		Dest.LODModels.Num() != Source.LODModels.Num() || Dest.RefSkeleton.Num() != Source.RefSkeleton.Num())
		return Fail(INDEX_NONE, TEXT("native archive did not replay into a matching editable mesh"));

	for (INT L = 0; L < Dest.LODModels.Num(); ++L)
	{
		const FStaticLODModel& Original = Source.LODModels(L);
		FStaticLODModel& Model = Dest.LODModels(L);
		const FSkeletalMeshVertexBuffer& GPU = Original.VertexBufferGPUSkin;
		const UINT Count = Original.NumVertices;
		const UINT UVs = Original.NumTexCoords;
		if (Model.NumVertices != Count || Model.NumTexCoords != UVs ||
			Model.Chunks.Num() != Original.Chunks.Num() || Model.Sections.Num() != Original.Sections.Num() ||
			GPU.GetNumVertices() != Count || Model.VertexBufferGPUSkin.GetNumVertices() != Count ||
			(Count && (!UVs || UVs != GPU.GetNumTexCoords() || UVs > RETAIL_SKIN_VERTEX_UVS)))
			return Fail(L, TEXT("render buffers or UVs do not match the native archive"));

		UINT Base = 0;
		for (INT C = 0; C < Model.Chunks.Num(); ++C)
		{
			const FSkelMeshChunk& From = Original.Chunks(C);
			FSkelMeshChunk& Chunk = Model.Chunks(C);
			if (From.BaseVertexIndex != Base || Chunk.BaseVertexIndex != Base ||
				From.NumRigidVertices < 0 || From.NumSoftVertices < 0 ||
				Chunk.NumRigidVertices != From.NumRigidVertices || Chunk.NumSoftVertices != From.NumSoftVertices ||
				!(Chunk.BoneMap == From.BoneMap))
				return Fail(L, TEXT("invalid chunk ordering, vertex counts or bone map"));
			const UINT RigidCount = From.NumRigidVertices;
			const UINT SoftCount = From.NumSoftVertices;
			if (RigidCount > Count - Base || SoftCount > Count - Base - RigidCount ||
				(From.RigidVertices.Num() && UINT(From.RigidVertices.Num()) != RigidCount) ||
				(From.SoftVertices.Num() && UINT(From.SoftVertices.Num()) != SoftCount) ||
				Chunk.RigidVertices.Num() != From.RigidVertices.Num() || Chunk.SoftVertices.Num() != From.SoftVertices.Num())
				return Fail(L, TEXT("partial native chunk vertex arrays"));
			for (INT B = 0; B < Chunk.BoneMap.Num(); ++B)
				if (INT(Chunk.BoneMap(B)) >= Dest.RefSkeleton.Num())
					return Fail(L, TEXT("chunk references a bone outside the authored skeleton"));

			const UBOOL FillRigid = RigidCount && !From.RigidVertices.Num();
			const UBOOL FillSoft = SoftCount && !From.SoftVertices.Num();
			if (FillRigid) Chunk.RigidVertices.AddZeroed(RigidCount);
			if (FillSoft) Chunk.SoftVertices.AddZeroed(SoftCount);
			const auto ReadVertex = [&](auto& V, UINT Index) -> UBOOL
			{
				const FGPUSkinVertexBase& P = *GPU.GetVertexPtr(Index);
				V.Position = GPU.GetVertexPosition(&P);
				V.TangentX = P.TangentX;
				V.TangentZ = P.TangentZ;
				const FVector Y = (FVector(P.TangentZ) ^ FVector(P.TangentX)).SafeNormal();
				if (V.Position.ContainsNaN() || Y.IsNearlyZero() || (P.TangentZ.Vector.W != 0 && P.TangentZ.Vector.W != 255))
					return FALSE;
				V.TangentY = Y * (P.TangentZ.Vector.W == 0 ? -1.f : 1.f);
				for (UINT UV = 0; UV < UVs; ++UV)
					V.UVs[UV] = GPU.GetVertexUV(Index, UV);
				V.Color = FColor(255,255,255); // The native Retail CPU archive has no vertex color channel.
				return TRUE;
			};
			for (UINT I = 0; I < RigidCount; ++I)
			{
				FRigidSkinVertex& V = Chunk.RigidVertices(I);
				if (FillRigid)
				{
					const UINT Vertex = Base + I;
					const FGPUSkinVertexBase& P = *GPU.GetVertexPtr(Vertex);
					INT Bone = INDEX_NONE;
					for (INT J = 0; J < MAX_INFLUENCES; ++J)
						if (P.InfluenceWeights[J])
						{
							if (Bone != INDEX_NONE || P.InfluenceWeights[J] != 255)
								return Fail(L, TEXT("packed rigid vertex is not fully weighted to one bone"));
							Bone = P.InfluenceBones[J];
						}
					if (Bone == INDEX_NONE || !ReadVertex(V, Vertex) ||
						GetBasisDeterminantSignByte(V.TangentX, V.TangentY, V.TangentZ) != P.TangentZ.Vector.W)
						return Fail(L, TEXT("invalid packed rigid vertex or tangent sign"));
					V.Bone = BYTE(Bone);
				}
				if (INT(V.Bone) >= Chunk.BoneMap.Num())
					return Fail(L, TEXT("rigid vertex has an invalid chunk-local bone index"));
			}
			for (UINT I = 0; I < SoftCount; ++I)
			{
				FSoftSkinVertex& V = Chunk.SoftVertices(I);
				if (FillSoft)
				{
					const UINT Vertex = Base + RigidCount + I;
					const FGPUSkinVertexBase& P = *GPU.GetVertexPtr(Vertex);
					if (!ReadVertex(V, Vertex))
						return Fail(L, TEXT("invalid packed soft vertex or tangent basis"));
					appMemcpy(V.InfluenceBones, P.InfluenceBones, sizeof(V.InfluenceBones));
					appMemcpy(V.InfluenceWeights, P.InfluenceWeights, sizeof(V.InfluenceWeights));
				}
				UINT TotalWeight = 0;
				for (INT J = 0; J < MAX_INFLUENCES; ++J)
				{
					if (V.InfluenceWeights[J] && INT(V.InfluenceBones[J]) >= Chunk.BoneMap.Num())
						return Fail(L, TEXT("soft vertex has an invalid chunk-local bone index"));
					TotalWeight += V.InfluenceWeights[J];
				}
				if (TotalWeight != 255)
					return Fail(L, TEXT("soft vertex weights do not total 255"));
			}
			Base += RigidCount + SoftCount;
		}
		if (Base != Count)
			return Fail(L, TEXT("chunks do not cover the entire packed vertex stream"));
		const FRawStaticIndexBuffer16or32Interface* Indices = Model.MultiSizeIndexContainer.IsIndexBufferValid()
			? Model.MultiSizeIndexContainer.GetIndexBuffer() : NULL;
		const UINT NumIndices = Indices ? UINT(Indices->Num()) : 0;
		for (INT S = 0; S < Model.Sections.Num(); ++S)
		{
			const FSkelMeshSection& Section = Model.Sections(S);
			if (!Section.NumTriangles) continue;
			if (INT(Section.ChunkIndex) >= Model.Chunks.Num() || Section.BaseIndex > NumIndices ||
				Section.NumTriangles > (NumIndices - Section.BaseIndex) / 3)
				return Fail(L, TEXT("section has an invalid native index range"));
			const FSkelMeshChunk& Chunk = Model.Chunks(Section.ChunkIndex);
			for (UINT I = Section.BaseIndex; I < Section.BaseIndex + Section.NumTriangles * 3; ++I)
			{
				const DWORD Vertex = Indices->Get(I);
				if (Vertex < Chunk.BaseVertexIndex || Vertex - Chunk.BaseVertexIndex >= UINT(Chunk.GetNumVertices()))
					return Fail(L, TEXT("section index lies outside its native skin chunk"));
			}
		}
	}
	Dest.SkelMeshGUID = Source.SkelMeshGUID;
	return TRUE;
}
}
#endif
