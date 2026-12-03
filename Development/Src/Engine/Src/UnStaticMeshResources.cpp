/*=============================================================================
	UnStaticMeshResources.cpp: Static mesh LOD archives and render resources.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"

/** The implementation of the static mesh vertex data storage type. */
template<typename VertexDataType>
class TStaticMeshVertexData :
	public FStaticMeshVertexDataInterface,
	public TResourceArray<VertexDataType,VERTEXBUFFER_ALIGNMENT>
{
public:

	typedef TResourceArray<VertexDataType,VERTEXBUFFER_ALIGNMENT> ArrayType;

	/**
	* Constructor
	* @param InNeedsCPUAccess - TRUE if resource array data should be CPU accessible
	*/
	TStaticMeshVertexData(UBOOL InNeedsCPUAccess=FALSE)
		:	TResourceArray<VertexDataType,VERTEXBUFFER_ALIGNMENT>(InNeedsCPUAccess)
	{
	}

	/**
	* Resizes the vertex data buffer, discarding any data which no longer fits.
	*
	* @param NumVertices - The number of vertices to allocate the buffer for.
	*/
	virtual void ResizeBuffer(UINT NumVertices)
	{
		if((UINT)ArrayType::Num() < NumVertices)
		{
			// Enlarge the array.
			ArrayType::Add(NumVertices - ArrayType::Num());
		}
		else if((UINT)ArrayType::Num() > NumVertices)
		{
			// Shrink the array.
			ArrayType::Remove(NumVertices,ArrayType::Num() - NumVertices);
		}
	}
	/**
	* @return stride of the vertex type stored in the resource data array
	*/
	virtual UINT GetStride() const
	{
		return sizeof(VertexDataType);
	}
	/**
	* @return BYTE pointer to the resource data array
	*/
	virtual BYTE* GetDataPointer()
	{
		return reinterpret_cast<BYTE*>(ArrayType::GetData());
	}
	/**
	* @return resource array interface access
	*/
	virtual FResourceArrayInterface* GetResourceArray()
	{
		return this;
	}
	/**
	* Serializer for this class
	*
	* @param Ar - archive to serialize to
	* @param B - data to serialize
	*/
	virtual void Serialize(FArchive& Ar)
	{
		TResourceArray<VertexDataType,VERTEXBUFFER_ALIGNMENT>::BulkSerialize(Ar);
	}
	/**
	* Assignment operator. This is currently the only method which allows for
	* modifying an existing resource array
	*/
	TStaticMeshVertexData<VertexDataType>& operator=(const TArray<VertexDataType>& Other)
	{
		TResourceArray<VertexDataType,VERTEXBUFFER_ALIGNMENT>::operator=(Other);
		return *this;
	}
};



/*-----------------------------------------------------------------------------
	FPositionVertexBuffer
-----------------------------------------------------------------------------*/

/** The implementation of the static mesh position-only vertex data storage type. */
class FPositionVertexData :
	public TStaticMeshVertexData<FPositionVertex>
{
public:
	FPositionVertexData( UBOOL InNeedsCPUAccess=FALSE )
		: TStaticMeshVertexData<FPositionVertex>( InNeedsCPUAccess )
	{
	}
};


FPositionVertexBuffer::FPositionVertexBuffer():
	VertexData(NULL),
	Data(NULL),
	Stride(0),
	NumVertices(0)
{}

FPositionVertexBuffer::~FPositionVertexBuffer()
{
	CleanUp();
}

/** Delete existing resources */
void FPositionVertexBuffer::CleanUp()
{
	if (VertexData)
	{
		delete VertexData;
		VertexData = NULL;
	}
}

/**
 * Initializes the buffer with the given vertices, used to convert legacy layouts.
 * @param InVertices - The vertices to initialize the buffer with.
 */
void FPositionVertexBuffer::Init(const TArray<FStaticMeshBuildVertex>& InVertices)
{
#if UE3_RETAIL_TD
	NumVertices = 2 * InVertices.Num();
#else
	NumVertices = InVertices.Num();
#endif

	// Allocate the vertex data storage type.
	AllocateData();

	// Allocate the vertex data buffer.
	VertexData->ResizeBuffer(NumVertices);
	Data = VertexData->GetDataPointer();

	// Copy the vertices into the buffer.
	for(INT VertexIndex = 0;VertexIndex < InVertices.Num();VertexIndex++)
	{
		const FStaticMeshBuildVertex& SourceVertex = InVertices(VertexIndex);
		const UINT DestVertexIndex = VertexIndex;
		VertexPosition(DestVertexIndex) = SourceVertex.Position;
#if UE3_RETAIL_TD
		VertexPosition(DestVertexIndex + InVertices.Num()) = SourceVertex.Position;
#endif
	}
}

/**
 * Initializes this vertex buffer with the contents of the given vertex buffer.
 * @param InVertexBuffer - The vertex buffer to initialize from.
 */
void FPositionVertexBuffer::Init(const FPositionVertexBuffer& InVertexBuffer)
{
	NumVertices = InVertexBuffer.GetNumVertices();
	if ( NumVertices )
	{
		AllocateData();
		check( Stride == InVertexBuffer.GetStride() );
		VertexData->ResizeBuffer(NumVertices);
		Data = VertexData->GetDataPointer();
		const BYTE* InData = InVertexBuffer.Data;
		appMemcpy( Data, InData, Stride * NumVertices );
	}
}

/**
* Removes the cloned vertices used for extruding shadow volumes.
* @param NumVertices - The real number of static mesh vertices which should remain in the buffer upon return.
*/
void FPositionVertexBuffer::RemoveLegacyShadowVolumeVertices(UINT InNumVertices)
{
	check(VertexData);
	VertexData->ResizeBuffer(InNumVertices);
	NumVertices = InNumVertices;

	// Make a copy of the vertex data pointer.
	Data = VertexData->GetDataPointer();
}

/**
* Serializer
*
* @param	Ar				Archive to serialize with
* @param	bNeedsCPUAccess	Whether the elements need to be accessed by the CPU
*/
void FPositionVertexBuffer::Serialize( FArchive& Ar, UBOOL bNeedsCPUAccess )
{
	Ar << Stride << NumVertices;

	if(Ar.IsLoading())
	{
		// Allocate the vertex data storage type.
		AllocateData( bNeedsCPUAccess );
	}

	if(VertexData != NULL)
	{
		// Serialize the vertex data.
		VertexData->Serialize(Ar);

		// Make a copy of the vertex data pointer.
		Data = VertexData->GetDataPointer();
	}
}

/**
* Specialized assignment operator, only used when importing LOD's.
*/
void FPositionVertexBuffer::operator=(const FPositionVertexBuffer &Other)
{
	//VertexData doesn't need to be allocated here because Build will be called next,
	VertexData = NULL;
}

void FPositionVertexBuffer::InitRHI()
{
	check(VertexData);
	FResourceArrayInterface* ResourceArray = VertexData->GetResourceArray();
	if(ResourceArray->GetResourceDataSize())
	{
		// Create the vertex buffer.
		VertexBufferRHI = RHICreateVertexBuffer(ResourceArray->GetResourceDataSize(),ResourceArray,RUF_Static);
	}
}

void FPositionVertexBuffer::AllocateData( UBOOL bNeedsCPUAccess /*= TRUE*/ )
{
	// Clear any old VertexData before allocating.
	CleanUp();

	VertexData = new FPositionVertexData(bNeedsCPUAccess);
	// Calculate the vertex stride.
	Stride = VertexData->GetStride();
}



/*-----------------------------------------------------------------------------
	FColorVertexBuffer
-----------------------------------------------------------------------------*/

/** The implementation of the static mesh color-only vertex data storage type. */
class FColorVertexData :
	public TStaticMeshVertexData<FColor>
{
public:
	FColorVertexData( UBOOL InNeedsCPUAccess=FALSE )
		: TStaticMeshVertexData<FColor>( InNeedsCPUAccess )
	{
	}

	/**
	* Assignment operator. This is currently the only method which allows for
	* modifying an existing resource array
	*/
	TStaticMeshVertexData<FColor>& operator=(const TArray<FColor>& Other)
	{
		TStaticMeshVertexData<FColor>::operator=(Other);
		return *this;
	}
};


FColorVertexBuffer::FColorVertexBuffer():
	VertexData(NULL),
	Data(NULL),
	Stride(0),
	NumVertices(0)
{
}

FColorVertexBuffer::FColorVertexBuffer( const FColorVertexBuffer &rhs ):
	VertexData(NULL),
	Data(NULL),
	Stride(0),
	NumVertices(0)
{
	InitFromColorArray(*rhs.VertexData);
}

FColorVertexBuffer::~FColorVertexBuffer()
{
	CleanUp();
}

/** Delete existing resources */
void FColorVertexBuffer::CleanUp()
{
	if (VertexData)
	{
		delete VertexData;
		VertexData = NULL;
	}
}

/**
 * Initializes the buffer with the given vertices, used to convert legacy layouts.
 * @param InVertices - The vertices to initialize the buffer with.
 */
void FColorVertexBuffer::Init(const TArray<FStaticMeshBuildVertex>& InVertices)
{
	// First, make sure that there is at least one non-default vertex color in the original data.
	const INT InVertexCount = InVertices.Num();
	UBOOL bAllColorsAreOpaqueWhite = TRUE;
	UBOOL bAllColorsAreEqual = TRUE;

	if( InVertexCount > 0 )
	{
		const FColor FirstColor = InVertices( 0 ).Color;

		for( INT CurVertexIndex = 0; CurVertexIndex < InVertexCount; ++CurVertexIndex )
		{
			const FColor CurColor = InVertices( CurVertexIndex ).Color;

			if( CurColor.R != 255 || CurColor.G != 255 || CurColor.B != 255 || CurColor.A != 255 )
			{
				bAllColorsAreOpaqueWhite = FALSE;
			}

			if( CurColor.R != FirstColor.R || CurColor.G != FirstColor.G || CurColor.B != FirstColor.B || CurColor.A != FirstColor.A )
			{
				bAllColorsAreEqual = FALSE;
			}

			if( !bAllColorsAreEqual && !bAllColorsAreOpaqueWhite )
			{
				break;
			}
		}
	}

	if( bAllColorsAreOpaqueWhite )
	{
		// Ensure no vertex data is allocated.
		CleanUp();

		// Clear the vertex count and stride.
		Stride = 0;
		NumVertices = 0;
	}
	else
	{
		NumVertices = InVertexCount;

		// Allocate the vertex data storage type.
		AllocateData();

		// Allocate the vertex data buffer.
		VertexData->ResizeBuffer(NumVertices);
		Data = VertexData->GetDataPointer();

		// Copy the vertices into the buffer.
		for(INT VertexIndex = 0;VertexIndex < InVertices.Num();VertexIndex++)
		{
			const FStaticMeshBuildVertex& SourceVertex = InVertices(VertexIndex);
			const UINT DestVertexIndex = VertexIndex;
			VertexColor(DestVertexIndex) = SourceVertex.Color;
		}
	}
}

/**
 * Initializes this vertex buffer with the contents of the given vertex buffer.
 * @param InVertexBuffer - The vertex buffer to initialize from.
 */
void FColorVertexBuffer::Init(const FColorVertexBuffer& InVertexBuffer)
{
	NumVertices = InVertexBuffer.GetNumVertices();
	if ( NumVertices )
	{
		AllocateData();
		check( Stride == InVertexBuffer.GetStride() );
		VertexData->ResizeBuffer(NumVertices);
		Data = VertexData->GetDataPointer();
		const BYTE* InData = InVertexBuffer.Data;
		appMemcpy( Data, InData, Stride * NumVertices );
	}
}

/**
* Removes the cloned vertices used for extruding shadow volumes.
* @param NumVertices - The real number of static mesh vertices which should remain in the buffer upon return.
*/
void FColorVertexBuffer::RemoveLegacyShadowVolumeVertices(UINT InNumVertices)
{
	if( VertexData != NULL )
	{
		VertexData->ResizeBuffer(InNumVertices);
		NumVertices = InNumVertices;

		// Make a copy of the vertex data pointer.
		Data = VertexData->GetDataPointer();
	}
}

/**
* Serializer
*
* @param	Ar				Archive to serialize with
* @param	bNeedsCPUAccess	Whether the elements need to be accessed by the CPU
*/
void FColorVertexBuffer::Serialize( FArchive& Ar, UBOOL bNeedsCPUAccess )
{
	// Only allocate render resources if not running/patching/cooking dedicated server
	// Skipped because dedicated cooking clears this data (UStaticMesh::StripData())
#if SUPPORTS_SCRIPTPATCH_CREATION
	UBOOL bShouldLoadVertexResources = Ar.IsLoading() && !GIsSeekFreePCServer && (GPatchingTarget != UE3::PLATFORM_WindowsServer);
#else
	UBOOL bShouldLoadVertexResources = Ar.IsLoading() && !GIsSeekFreePCServer;
#endif
	UBOOL bShouldSaveVertexResources = Ar.IsSaving() && (GCookingTarget != UE3::PLATFORM_WindowsServer);

	// If we are saving, have a non-zero vertex count, yet have no vertex data...
	if ( bShouldSaveVertexResources && NumVertices > 0 && VertexData == NULL )
	{
		// ...serialize as if the vertex count were zero. Else on load serialization breaks.
		// This situation should never occur because VertexData should not be null if NumVertices
		// is greater than zero. So really this should be a checkf but I don't want to crash
		// the Editor when saving a package.
		warnf( TEXT("Color vertex buffer being saved with NumVertices=%d Stride=%d VertexData=NULL. This should never happen."),
			NumVertices, Stride );

		INT SerializedStride = 0;
		INT SerializedNumVertices = 0;
		Ar << SerializedStride << SerializedNumVertices;
	}
	else
	{
	Ar << Stride << NumVertices;

	if( Ar.IsLoading() && NumVertices > 0 )
	{
		// Allocate the vertex data storage type.
		AllocateData( bNeedsCPUAccess );
	}

	if (bShouldLoadVertexResources || bShouldSaveVertexResources || Ar.IsCountingMemory())
	{
		if( VertexData != NULL )
		{
			// Serialize the vertex data.
			VertexData->Serialize(Ar);

			// Make a copy of the vertex data pointer.
			Data = VertexData->GetDataPointer();
		}
	}
}
}


/** Export the data to a string, used for editor Copy&Paste. */
void FColorVertexBuffer::ExportText(FString &ValueStr) const
{
	// the following code only works if there is data and this method should only be called if there is data
	check(NumVertices);

	ValueStr += FString::Printf(TEXT("ColorVertexData(%i)=("), NumVertices);

	// 9 characters per color (ARGB in hex plus comma)
	ValueStr.Reserve(ValueStr.Len() + NumVertices * 9);

	for(UINT i = 0; i < NumVertices; ++i)
	{
		UINT Raw = VertexColor(i).DWColor();
		// does not handle endianess
		// order: ARGB
		TCHAR ColorString[10];

		// does not use FString::Printf for performance reasons
		appSprintf(ColorString, TEXT("%.8x,"), Raw);
		ValueStr += ColorString;
	}

	// replace , by )
	ValueStr[ValueStr.Len() - 1] = ')';
}



/** Export the data from a string, used for editor Copy&Paste. */
void FColorVertexBuffer::ImportText(const TCHAR* SourceText)
{
	check(SourceText);
	check(!VertexData);

	DWORD VertexCount;

	if (Parse(SourceText, TEXT("ColorVertexData("), VertexCount))
	{
		while(*SourceText && *SourceText != TEXT(')'))
		{
			++SourceText;
		}

		while(*SourceText && *SourceText != TEXT('('))
		{
			++SourceText;
		}

		check(*SourceText == TEXT('('));
		++SourceText;

		NumVertices = VertexCount;
		AllocateData();
		VertexData->ResizeBuffer(NumVertices);
		BYTE *Dst = (BYTE *)VertexData->GetDataPointer();

		// 9 characters per color (ARGB in hex plus comma)
		for( UINT i = 0; i < NumVertices; ++i)
		{
			// does not handle endianess or malformed input
			*Dst++ = ParseHexDigit(SourceText[6]) * 16 + ParseHexDigit(SourceText[7]);
			*Dst++ = ParseHexDigit(SourceText[4]) * 16 + ParseHexDigit(SourceText[5]);
			*Dst++ = ParseHexDigit(SourceText[2]) * 16 + ParseHexDigit(SourceText[3]);
			*Dst++ = ParseHexDigit(SourceText[0]) * 16 + ParseHexDigit(SourceText[1]);
			SourceText += 9;
		}
		check(*(SourceText - 1) == TCHAR(')'));

		// Make a copy of the vertex data pointer.
		Data = VertexData->GetDataPointer();

		BeginInitResource(this);
	}
}

/**
* Specialized assignment operator, only used when importing LOD's.
*/
void FColorVertexBuffer::operator=(const FColorVertexBuffer &Other)
{
	//VertexData doesn't need to be allocated here because Build will be called next,
	VertexData = NULL;
}

/** Default constructor */
/** Load from raw color array */
void FColorVertexBuffer::InitFromColorArray( const FColor *InColors, const UINT Count, const UINT Stride )
{
	check( Count > 0 );

	NumVertices = Count;

	// Allocate the vertex data storage type.
	AllocateData();

	// Copy the colors
	{
		VertexData->Add(Count);

		const BYTE *Src = (const BYTE *)InColors;
		FColor *Dst = (FColor *)VertexData->GetDataPointer();

		for( UINT i = 0; i < Count; ++i)
		{
			*Dst++ = (const FColor &)*Src;

			Src += Stride;
		}
	}

	// Make a copy of the vertex data pointer.
	Data = VertexData->GetDataPointer();
}

UINT FColorVertexBuffer::GetAllocatedSize() const
{
	if(VertexData)
	{
		return VertexData->GetAllocatedSize();
	}
	else
	{
		return 0;
	}
}


/** Load from legacy vertex data */
void FColorVertexBuffer::InitFromLegacyData( const FLegacyStaticMeshVertexBuffer& InLegacyData )
{
	// First, make sure that there is at least one non-default vertex color in the original data.
	const INT LegacyVertexCount = InLegacyData.GetNumVertices();

	UBOOL bAllColorsAreOpaqueWhite = TRUE;
	UBOOL bAllColorsAreEqual = TRUE;
	if( LegacyVertexCount > 0 )
	{
		const FColor FirstColor = InLegacyData.VertexColor( 0 );

		for( INT CurVertexIndex = 0; CurVertexIndex < LegacyVertexCount; ++CurVertexIndex )
		{
			const FColor CurColor = InLegacyData.VertexColor( CurVertexIndex );

			if( CurColor.R != 255 || CurColor.G != 255 || CurColor.B != 255 || CurColor.A != 255 )
			{
				bAllColorsAreOpaqueWhite = FALSE;
			}

			if( CurColor.R != FirstColor.R || CurColor.G != FirstColor.G || CurColor.B != FirstColor.B || CurColor.A != FirstColor.A )
			{
				bAllColorsAreEqual = FALSE;
			}

			if( !bAllColorsAreEqual && !bAllColorsAreOpaqueWhite )
			{
				break;
			}
		}
	}

	if( !bAllColorsAreOpaqueWhite )
	{
		NumVertices = LegacyVertexCount;

		// Allocate the vertex data storage type.
		AllocateData();

		// Make a copy of the vertex data pointer.
		VertexData->ResizeBuffer(NumVertices);
		Data = VertexData->GetDataPointer();


		// Copy the data over
		for( UINT CurVertexIndex = 0; CurVertexIndex < NumVertices; ++CurVertexIndex )
		{
			VertexColor( CurVertexIndex ) = InLegacyData.VertexColor( CurVertexIndex );
		}
	}

}


void FColorVertexBuffer::InitRHI()
{
	if( VertexData != NULL )
	{
		FResourceArrayInterface* ResourceArray = VertexData->GetResourceArray();
		if(ResourceArray->GetResourceDataSize())
		{
			// Create the vertex buffer.
			VertexBufferRHI = RHICreateVertexBuffer(ResourceArray->GetResourceDataSize(),ResourceArray,RUF_Static);
		}
	}
}

void FColorVertexBuffer::AllocateData( UBOOL bNeedsCPUAccess /*= TRUE*/ )
{
	// Clear any old VertexData before allocating.
	CleanUp();

	VertexData = new FColorVertexData(bNeedsCPUAccess);
	// Calculate the vertex stride.
	Stride = VertexData->GetStride();
}




/*-----------------------------------------------------------------------------
	FLegacyStaticMeshVertexBuffer
-----------------------------------------------------------------------------*/

FLegacyStaticMeshVertexBuffer::FLegacyStaticMeshVertexBuffer():
	VertexData(NULL),
	Data(NULL),
	Stride(0),
	NumVertices(0),
	bUseFullPrecisionUVs(FALSE)
{}

FLegacyStaticMeshVertexBuffer::~FLegacyStaticMeshVertexBuffer()
{
	CleanUp();
}

/** Delete existing resources */
void FLegacyStaticMeshVertexBuffer::CleanUp()
{
	delete VertexData;
	VertexData = NULL;
}


/**
* Serializer
*
* @param	Ar				Archive to serialize with
* @param	bNeedsCPUAccess	Whether the elements need to be accessed by the CPU
*/
void FLegacyStaticMeshVertexBuffer::Serialize( FArchive& Ar, UBOOL bNeedsCPUAccess )
{
	Ar << NumTexCoords << Stride << NumVertices;
	Ar << bUseFullPrecisionUVs;

	if( Ar.IsLoading() )
	{
		// Allocate the vertex data storage type.
		AllocateData( bNeedsCPUAccess );
	}

	// Serialize the vertex data.
	VertexData->Serialize(Ar);

	// Make a copy of the vertex data pointer.
	Data = VertexData->GetDataPointer();
}


void FLegacyStaticMeshVertexBuffer::AllocateData( UBOOL bNeedsCPUAccess /*= TRUE*/ )
{
	// Clear any old VertexData before allocating.
	CleanUp();

	if( !bUseFullPrecisionUVs )
	{
		switch(NumTexCoords)
		{
		case 1: VertexData = new TStaticMeshVertexData< TLegacyStaticMeshFullVertexFloat16UVs<1> >(bNeedsCPUAccess); break;
		case 2: VertexData = new TStaticMeshVertexData< TLegacyStaticMeshFullVertexFloat16UVs<2> >(bNeedsCPUAccess); break;
		case 3: VertexData = new TStaticMeshVertexData< TLegacyStaticMeshFullVertexFloat16UVs<3> >(bNeedsCPUAccess); break;
		case 4: VertexData = new TStaticMeshVertexData< TLegacyStaticMeshFullVertexFloat16UVs<4> >(bNeedsCPUAccess); break;
		default: appErrorf(TEXT("Invalid number of texture coordinates"));
		};
	}
	else
	{
		switch(NumTexCoords)
		{
		case 1: VertexData = new TStaticMeshVertexData< TLegacyStaticMeshFullVertexFloat32UVs<1> >(bNeedsCPUAccess); break;
		case 2: VertexData = new TStaticMeshVertexData< TLegacyStaticMeshFullVertexFloat32UVs<2> >(bNeedsCPUAccess); break;
		case 3: VertexData = new TStaticMeshVertexData< TLegacyStaticMeshFullVertexFloat32UVs<3> >(bNeedsCPUAccess); break;
		case 4: VertexData = new TStaticMeshVertexData< TLegacyStaticMeshFullVertexFloat32UVs<4> >(bNeedsCPUAccess); break;
		default: appErrorf(TEXT("Invalid number of texture coordinates"));
		};
	}

	// Calculate the vertex stride.
	Stride = VertexData->GetStride();
}


/*-----------------------------------------------------------------------------
	FStaticMeshVertexBuffer
-----------------------------------------------------------------------------*/

FStaticMeshVertexBuffer::FStaticMeshVertexBuffer():
	VertexData(NULL),
	Data(NULL),
	Stride(0),
	NumVertices(0),
	bUseFullPrecisionUVs(FALSE)
{}

FStaticMeshVertexBuffer::~FStaticMeshVertexBuffer()
{
	CleanUp();
}

/** Delete existing resources */
void FStaticMeshVertexBuffer::CleanUp()
{
	delete VertexData;
	VertexData = NULL;
}

/**
* Initializes the buffer with the given vertices.
* @param InVertices - The vertices to initialize the buffer with.
* @param InNumTexCoords - The number of texture coordinate to store in the buffer.
*/
void FStaticMeshVertexBuffer::Init(const TArray<FStaticMeshBuildVertex>& InVertices,UINT InNumTexCoords)
{
	NumTexCoords = InNumTexCoords;
	NumVertices = InVertices.Num();

	// Allocate the vertex data storage type.
	AllocateData();

	// Allocate the vertex data buffer.
	VertexData->ResizeBuffer(NumVertices);
	Data = VertexData->GetDataPointer();

	// Copy the vertices into the buffer.
	for(INT VertexIndex = 0;VertexIndex < InVertices.Num();VertexIndex++)
	{
		const FStaticMeshBuildVertex& SourceVertex = InVertices(VertexIndex);
		const UINT DestVertexIndex = VertexIndex;
		VertexTangentX(DestVertexIndex) = SourceVertex.TangentX;
		VertexTangentZ(DestVertexIndex) = SourceVertex.TangentZ;
#if UE3_RETAIL_TD
		VertexColor(DestVertexIndex) = SourceVertex.Color;
#endif

		// store the sign of the determinant in TangentZ.W
		VertexTangentZ(DestVertexIndex).Vector.W = GetBasisDeterminantSignByte(
			SourceVertex.TangentX, SourceVertex.TangentY, SourceVertex.TangentZ );

		for(UINT UVIndex = 0;UVIndex < NumTexCoords;UVIndex++)
		{
			SetVertexUV(DestVertexIndex,UVIndex,SourceVertex.UVs[UVIndex]);
		}
	}
}

/**
 * Initializes this vertex buffer with the contents of the given vertex buffer.
 * @param InVertexBuffer - The vertex buffer to initialize from.
 */
void FStaticMeshVertexBuffer::Init(const FStaticMeshVertexBuffer& InVertexBuffer)
{
	NumTexCoords = InVertexBuffer.GetNumTexCoords();
	NumVertices = InVertexBuffer.GetNumVertices();
	bUseFullPrecisionUVs = InVertexBuffer.GetUseFullPrecisionUVs();
	if ( NumVertices )
	{
		AllocateData();
		check( GetStride() == InVertexBuffer.GetStride() );
		VertexData->ResizeBuffer(NumVertices);
		Data = VertexData->GetDataPointer();
		const BYTE* InData = InVertexBuffer.GetRawVertexData();
		appMemcpy( Data, InData, Stride * NumVertices );
	}
}

/**
* Removes the cloned vertices used for extruding shadow volumes.
* @param NumVertices - The real number of static mesh vertices which should remain in the buffer upon return.
*/
void FStaticMeshVertexBuffer::RemoveLegacyShadowVolumeVertices(UINT InNumVertices)
{
	check(VertexData);
	VertexData->ResizeBuffer(InNumVertices);
	NumVertices = InNumVertices;

	// Make a copy of the vertex data pointer.
	Data = VertexData->GetDataPointer();
}

/**
* Convert the existing data in this mesh from 16 bit to 32 bit UVs.
* Without rebuilding the mesh (loss of precision)
*/
template<INT NumTexCoordsT>
void FStaticMeshVertexBuffer::ConvertToFullPrecisionUVs()
{
	if( !bUseFullPrecisionUVs )
	{
		check(NumTexCoords == NumTexCoordsT);
		// create temp array to store 32 bit values
		TArray< TStaticMeshFullVertexFloat32UVs<NumTexCoordsT> > DestVertexData;
		// source vertices
		TStaticMeshVertexData< TStaticMeshFullVertexFloat16UVs<NumTexCoordsT> >& SrcVertexData =
			*(TStaticMeshVertexData< TStaticMeshFullVertexFloat16UVs<NumTexCoordsT> >*)VertexData;
		// copy elements from source vertices to temp data
		DestVertexData.Add(SrcVertexData.Num());
		for( INT VertIdx=0; VertIdx < SrcVertexData.Num(); VertIdx++ )
		{
			TStaticMeshFullVertexFloat32UVs<NumTexCoordsT>& DestVert = DestVertexData(VertIdx);
			TStaticMeshFullVertexFloat16UVs<NumTexCoordsT>& SrcVert = SrcVertexData(VertIdx);
			appMemcpy(&DestVert,&SrcVert,sizeof(FStaticMeshFullVertex));
			for( INT UVIdx=0; UVIdx < NumTexCoordsT; UVIdx++ )
			{
				DestVert.UVs[UVIdx] = FVector2D(SrcVert.UVs[UVIdx]);
			}
		}
		// force 32 bit UVs
		bUseFullPrecisionUVs = TRUE;

		AllocateData( FALSE );

		*(TStaticMeshVertexData< TStaticMeshFullVertexFloat32UVs<NumTexCoordsT> >*)VertexData = DestVertexData;
		Data = VertexData->GetDataPointer();
		Stride = VertexData->GetStride();
	}
}

/**
* Serializer
*
* @param	Ar				Archive to serialize with
* @param	bNeedsCPUAccess	Whether the elements need to be accessed by the CPU
*/
void FStaticMeshVertexBuffer::Serialize( FArchive& Ar, UBOOL bNeedsCPUAccess )
{
	Ar << NumTexCoords << Stride << NumVertices;
	Ar << bUseFullPrecisionUVs;

	if( Ar.IsLoading() )
	{
		// Allocate the vertex data storage type.
		AllocateData( bNeedsCPUAccess );
	}

#if UE3_RETAIL_TD
	VertexData->Serialize(Ar);
	Data = VertexData->GetDataPointer();
#else
	// Only allocate render resources if not running/patching/cooking dedicated server
	// Skipped because dedicated cooking clears this data (UStaticMesh::StripData())
#if SUPPORTS_SCRIPTPATCH_CREATION
	UBOOL bShouldLoadVertexResources = Ar.IsLoading() && !GIsSeekFreePCServer && (GPatchingTarget != UE3::PLATFORM_WindowsServer);
#else
	UBOOL bShouldLoadVertexResources = Ar.IsLoading() && !GIsSeekFreePCServer;
#endif
	UBOOL bShouldSaveVertexResources = Ar.IsSaving() && (GCookingTarget != UE3::PLATFORM_WindowsServer);
	if (bShouldLoadVertexResources || bShouldSaveVertexResources || Ar.IsCountingMemory())
	{
		if( VertexData != NULL )
		{
			// Serialize the vertex data.
			VertexData->Serialize(Ar);

			// Make a copy of the vertex data pointer.
			Data = VertexData->GetDataPointer();
		}
	}
#endif
}


/** Load from legacy vertex data */
void FStaticMeshVertexBuffer::InitFromLegacyData( const FLegacyStaticMeshVertexBuffer& InLegacyData )
{
	NumTexCoords = InLegacyData.GetNumTexCoords();
	NumVertices = InLegacyData.GetNumVertices();
	bUseFullPrecisionUVs = InLegacyData.GetUseFullPrecisionUVs();

	// Allocate the vertex data storage type.
	AllocateData();

	// Make a copy of the vertex data pointer.
	VertexData->ResizeBuffer(NumVertices);
	Data = VertexData->GetDataPointer();

	// Copy the data over
	for( UINT CurVertexIndex = 0; CurVertexIndex < NumVertices; ++CurVertexIndex )
	{
		VertexTangentX( CurVertexIndex ) = InLegacyData.VertexTangentX( CurVertexIndex );
		VertexTangentZ( CurVertexIndex ) = InLegacyData.VertexTangentZ( CurVertexIndex );
		for( UINT CurUVIndex = 0; CurUVIndex < NumTexCoords; ++CurUVIndex )
		{
			SetVertexUV( CurVertexIndex, CurUVIndex, InLegacyData.GetVertexUV( CurVertexIndex, CurUVIndex ) );
		}
	}
}

/**
* Specialized assignment operator, only used when importing LOD's.
*/
void FStaticMeshVertexBuffer::operator=(const FStaticMeshVertexBuffer &Other)
{
	//VertexData doesn't need to be allocated here because Build will be called next,
	VertexData = NULL;
	bUseFullPrecisionUVs = Other.bUseFullPrecisionUVs;
}

void FStaticMeshVertexBuffer::InitRHI()
{
	check(VertexData);
	FResourceArrayInterface* ResourceArray = VertexData->GetResourceArray();
	if(ResourceArray->GetResourceDataSize())
	{
		// Create the vertex buffer.
		VertexBufferRHI = RHICreateVertexBuffer(ResourceArray->GetResourceDataSize(),ResourceArray,RUF_Static);
	}
}

void FStaticMeshVertexBuffer::AllocateData( UBOOL bNeedsCPUAccess /*= TRUE*/ )
{
	// Clear any old VertexData before allocating.
	CleanUp();

	if( !bUseFullPrecisionUVs )
	{
		switch(NumTexCoords)
		{
		case 1: VertexData = new TStaticMeshVertexData< TStaticMeshFullVertexFloat16UVs<1> >(bNeedsCPUAccess); break;
		case 2: VertexData = new TStaticMeshVertexData< TStaticMeshFullVertexFloat16UVs<2> >(bNeedsCPUAccess); break;
		case 3: VertexData = new TStaticMeshVertexData< TStaticMeshFullVertexFloat16UVs<3> >(bNeedsCPUAccess); break;
		case 4: VertexData = new TStaticMeshVertexData< TStaticMeshFullVertexFloat16UVs<4> >(bNeedsCPUAccess); break;
		default: appErrorf(TEXT("Invalid number of texture coordinates"));
		};
	}
	else
	{
		switch(NumTexCoords)
		{
		case 1: VertexData = new TStaticMeshVertexData< TStaticMeshFullVertexFloat32UVs<1> >(bNeedsCPUAccess); break;
		case 2: VertexData = new TStaticMeshVertexData< TStaticMeshFullVertexFloat32UVs<2> >(bNeedsCPUAccess); break;
		case 3: VertexData = new TStaticMeshVertexData< TStaticMeshFullVertexFloat32UVs<3> >(bNeedsCPUAccess); break;
		case 4: VertexData = new TStaticMeshVertexData< TStaticMeshFullVertexFloat32UVs<4> >(bNeedsCPUAccess); break;
		default: appErrorf(TEXT("Invalid number of texture coordinates"));
		};
	}

	// Calculate the vertex stride.
	Stride = VertexData->GetStride();
}

/*-----------------------------------------------------------------------------
	FLegacyShadowExtrusionVertexData
-----------------------------------------------------------------------------*/

/** The implementation of the static mesh position-only vertex data storage type. */
class FLegacyShadowExtrusionVertexData :
	public TStaticMeshVertexData<FLegacyShadowExtrusionVertex>
{
public:
	FLegacyShadowExtrusionVertexData( UBOOL InNeedsCPUAccess=FALSE )
		: TStaticMeshVertexData<FLegacyShadowExtrusionVertex>( InNeedsCPUAccess )
	{
	}
};

FArchive& operator<<(FArchive& Ar,FLegacyExtrusionVertexBuffer& VertexBuffer)
{
	UINT Stride;
	UINT NumVertices;

	Ar << Stride << NumVertices;

	FLegacyShadowExtrusionVertexData LegacyData;
	LegacyData.Serialize(Ar);

	return Ar;
}

/*-----------------------------------------------------------------------------
	FPlatformMeshData
-----------------------------------------------------------------------------*/

FPlatformStaticMeshData::~FPlatformStaticMeshData(void)
{

}

/*-----------------------------------------------------------------------------
	FStaticMeshRenderData
-----------------------------------------------------------------------------*/

#if UE3_RETAIL_TD
FExtrusionVertexBuffer::~FExtrusionVertexBuffer()
{
	delete VertexData;
}

void FExtrusionVertexBuffer::AllocateData()
{
	delete VertexData;
	VertexData = new FLegacyShadowExtrusionVertexData(TRUE);
	Stride = VertexData->GetStride();
}

void FExtrusionVertexBuffer::Serialize(FArchive& Ar)
{
	Ar << Stride << NumVertices;
	if (Ar.IsLoading())
	{
		AllocateData();
	}
	VertexData->Serialize(Ar);
	Data = VertexData->GetDataPointer();
}

void FExtrusionVertexBuffer::Init(UINT InNumVertices)
{
	NumVertices = 2 * InNumVertices;
	AllocateData();
	VertexData->ResizeBuffer(NumVertices);
	Data = VertexData->GetDataPointer();
	FLegacyShadowExtrusionVertex* Vertices = reinterpret_cast<FLegacyShadowExtrusionVertex*>(Data);
	for (UINT Index = 0; Index < InNumVertices; ++Index)
	{
		Vertices[Index].ShadowExtrusionPredicate = 0.0f;
		Vertices[Index + InNumVertices].ShadowExtrusionPredicate = 1.0f;
	}
}

void FExtrusionVertexBuffer::DiscardVertices()
{
	VertexData->ResizeBuffer(0);
	NumVertices = 0;
	Data = NULL;
}

void FExtrusionVertexBuffer::InitRHI()
{
	FResourceArrayInterface* ResourceArray = VertexData->GetResourceArray();
	if (ResourceArray->GetResourceDataSize())
	{
		VertexBufferRHI = RHICreateVertexBuffer(ResourceArray->GetResourceDataSize(),ResourceArray,RUF_Static);
	}
}

#if PLATFORM_32BITS
static_assert(sizeof(FStaticMeshRenderData) == 0x544, "Retail static mesh LOD allocation");
static_assert(offsetof(FStaticMeshRenderData,PositionVertexBuffer) == 0x30, "Retail static mesh positions");
static_assert(offsetof(FStaticMeshRenderData,ShadowExtrusionVertexBuffer) == 0x58, "Retail static mesh extrusion");
static_assert(offsetof(FStaticMeshRenderData,IndexBuffer) == 0x84, "Retail static mesh indices");
static_assert(offsetof(FStaticMeshRenderData,Elements) == 0xd4, "Retail static mesh sections");
static_assert(offsetof(FStaticMeshRenderData,Edges) == 0xe0, "Retail static mesh shadow edges");
static_assert(offsetof(FStaticMeshRenderData,RawTriangles) == 0xf8, "Retail static mesh source triangles");
static_assert(offsetof(FStaticMeshRenderData,VertexFactory) == 0x128, "Retail static mesh vertex factory");
static_assert(offsetof(FStaticMeshRenderData,ShadowVertexFactory) == 0x368, "Retail static mesh shadow vertex factory");
#endif
#endif

FStaticMeshRenderData::FStaticMeshRenderData()
#if UE3_RETAIL_TD
	: NumVertices(0)
	, IndexBuffer(TRUE)
#else
	: bNeedsCPUAccess(TRUE)
	, IndexBuffer(TRUE)
	, AdjacencyIndexBuffer(TRUE)
#endif
{
}

/**
 * Special serialize function passing the owning UObject along as required by FUnytpedBulkData
 * serialization.
 *
 * @param	Ar		Archive to serialize with
 * @param	Owner	UObject this structure is serialized within
 * @param	Idx		Index of current array entry being serialized
 */
void FStaticMeshRenderData::Serialize( FArchive& Ar, UObject* Owner, INT Idx )
{
#if UE3_RETAIL_TD
	SerializeSource(Ar,Owner);
	PositionVertexBuffer.Serialize(Ar,TRUE);
	VertexBuffer.Serialize(Ar,TRUE);
	ShadowExtrusionVertexBuffer.Serialize(Ar);
	Ar << NumVertices;
	if (Ar.IsLoading() && !GIsCooking && !GVertexElementTypeSupport.IsSupported(VET_Half2))
	{
		switch (VertexBuffer.GetNumTexCoords())
		{
		case 1: VertexBuffer.ConvertToFullPrecisionUVs<1>(); break;
		case 2: VertexBuffer.ConvertToFullPrecisionUVs<2>(); break;
		case 3: VertexBuffer.ConvertToFullPrecisionUVs<3>(); break;
		case 4: VertexBuffer.ConvertToFullPrecisionUVs<4>(); break;
		}
	}
	IndexBuffer.Serialize(Ar,TRUE);
	Ar << WireframeIndexBuffer;
	Edges.BulkSerialize(Ar);
	Ar << ShadowTriangleDoubleSided;
#else
	UStaticMesh* StaticMesh = Cast<UStaticMesh>( Owner );
	if( StaticMesh )
	{
		bNeedsCPUAccess = !StaticMesh->bStripkDOPForConsole;
	}

	SerializeSource( Ar, Owner );
	PositionVertexBuffer.Serialize( Ar, bNeedsCPUAccess );
	if( Ar.Ver() < VER_MESH_PAINT_SYSTEM_ENUM )
	{
		// Backwards compatibility for old static meshes where vertex color was interleaved with
		// tangents and UVs.  We'll load the old format and move the color data to it's own stream.
		check( !Ar.IsSaving() );

		// Load the old data
		FLegacyStaticMeshVertexBuffer LegacyVertexBuffer;
		LegacyVertexBuffer.Serialize( Ar, bNeedsCPUAccess );

		// Convert it to the new format
		VertexBuffer.InitFromLegacyData( LegacyVertexBuffer );
		ColorVertexBuffer.InitFromLegacyData( LegacyVertexBuffer );
	}
	else
	{
		VertexBuffer.Serialize( Ar, bNeedsCPUAccess );

		// Some color buffers have been incorrectly serialized with non-zero vertex counts
		// and no data causing serialization crashes. Fix up these broken assets.
		if ( Ar.Ver() < VER_FIX_BROKEN_COLOR_VERTEX_BUFFERS && Ar.IsLoading() )
		{
			// Save the position in the archive and see what the stride and count of the color buffer will be.
			INT ArPos = Ar.Tell();
			INT ExpectedVertCount = VertexBuffer.GetNumVertices();
			INT ColorBufferVertCount = 0;
			INT ColorBufferStride = 0;
			Ar << ColorBufferStride << ColorBufferVertCount;

			// Speculatively read the stride of the bulk vertex color data.
			INT ColorBulkDataStride = 0;
			if ( Ar.Ver() >= VER_REMOVED_SHADOW_VOLUMES )
			{
				INT ArPos2 = Ar.Tell();
				Ar << ColorBulkDataStride;
				Ar.Seek( ArPos2 );
			}

			if ( ColorBufferVertCount == ExpectedVertCount || ( ColorBufferVertCount > 0 && ColorBulkDataStride == ColorBufferStride ) )
			{
				// The count is what we expect it to be, or at least it looks like the data has been serialized.
				// There is one corner case:
				//   ExpectedVertCount == 4 && ColorBufferVertCount > 0 && ColorBufferVertCount != 4 && ColorBufferStride == 4 && this->NumVertices == 4
				// In this case, it could be a broken buffer but we can't tell for sure so do the conservative thing: try serializing it.
				Ar.Seek( ArPos );
				ColorVertexBuffer.Serialize( Ar, bNeedsCPUAccess );
			}
		}
		else
		{
		// NOTE: This color vertex buffer may actually be empty (zero vertices) for static meshes which
		//		 don't make use of vertex colors
		ColorVertexBuffer.Serialize( Ar, bNeedsCPUAccess );
	}
	}

	if (Ar.Ver() < VER_REMOVED_SHADOW_VOLUMES)
	{
		FLegacyExtrusionVertexBuffer ShadowExtrusionVertexBuffer;
		Ar << ShadowExtrusionVertexBuffer;
	}

	Ar	<< NumVertices;

	IndexBuffer.Serialize( Ar, bNeedsCPUAccess );
	Ar << WireframeIndexBuffer;
	if (Ar.Ver() < VER_REMOVED_SHADOW_VOLUMES)
	{
		TArray<FMeshEdge> LegacyEdges;
		LegacyEdges.BulkSerialize( Ar );
		TArray<BYTE> LegacyShadowTriangleDoubleSided;
		Ar << LegacyShadowTriangleDoubleSided;
	}

	if (Ar.Ver() >= VER_CRACK_FREE_DISPLACEMENT_SUPPORT)
	{
		AdjacencyIndexBuffer.Serialize( Ar, bNeedsCPUAccess );
	}

	if (Ar.IsLoading())
	{
		if (PositionVertexBuffer.GetNumVertices() != NumVertices)
		{
			PositionVertexBuffer.RemoveLegacyShadowVolumeVertices(NumVertices);
		}
		if (VertexBuffer.GetNumVertices() != NumVertices)
		{
			VertexBuffer.RemoveLegacyShadowVolumeVertices(NumVertices);
		}
		if (VertexBuffer.GetNumVertices() != NumVertices)
		{
			ColorVertexBuffer.RemoveLegacyShadowVolumeVertices(NumVertices);
		}
	}
#endif
}

/**
 * Configures a vertex factory for rendering this static mesh
 *
 * @param	InOutVertexFactory				The vertex factory to configure
 * @param	InParentMesh					Parent static mesh
 * @param	InOverrideColorVertexBuffer		Optional color vertex buffer to use *instead* of the color vertex stream associated with this static mesh
 */
void FStaticMeshRenderData::SetupVertexFactory( FLocalVertexFactory& InOutVertexFactory, UStaticMesh* InParentMesh, FColorVertexBuffer* InOverrideColorVertexBuffer )
{
	check( InParentMesh != NULL );

	struct InitStaticMeshVertexFactoryParams
	{
		FLocalVertexFactory* VertexFactory;
		FStaticMeshRenderData* RenderData;
		FColorVertexBuffer* OverrideColorVertexBuffer;
		UStaticMesh* Parent;
	} Params;

	Params.VertexFactory = &InOutVertexFactory;
	Params.RenderData = this;
	Params.OverrideColorVertexBuffer = InOverrideColorVertexBuffer;
	Params.Parent = InParentMesh;

	// Initialize the static mesh's vertex factory.
	ENQUEUE_UNIQUE_RENDER_COMMAND_ONEPARAMETER(
		InitStaticMeshVertexFactory,
		InitStaticMeshVertexFactoryParams,Params,Params,
		{
			FLocalVertexFactory::DataType Data;
			Data.PositionComponent = FVertexStreamComponent(
				&Params.RenderData->PositionVertexBuffer,
				STRUCT_OFFSET(FPositionVertex,Position),
				Params.RenderData->PositionVertexBuffer.GetStride(),
				VET_Float3
				);
			Data.TangentBasisComponents[0] = FVertexStreamComponent(
				&Params.RenderData->VertexBuffer,
				STRUCT_OFFSET(FStaticMeshFullVertex,TangentX),
				Params.RenderData->VertexBuffer.GetStride(),
				VET_PackedNormal
				);
			Data.TangentBasisComponents[1] = FVertexStreamComponent(
				&Params.RenderData->VertexBuffer,
				STRUCT_OFFSET(FStaticMeshFullVertex,TangentZ),
				Params.RenderData->VertexBuffer.GetStride(),
				VET_PackedNormal
				);

#if UE3_RETAIL_TD
			Data.ColorComponent = FVertexStreamComponent(
				&Params.RenderData->VertexBuffer,
				STRUCT_OFFSET(FStaticMeshFullVertex,Color),
				Params.RenderData->VertexBuffer.GetStride(),
				VET_Color);
#else
			// Use the "override" color vertex buffer if one was supplied.  Otherwise, the color vertex stream
			// associated with the static mesh is used.
			FColorVertexBuffer* ColorVertexBuffer = &Params.RenderData->ColorVertexBuffer;
			if( Params.OverrideColorVertexBuffer != NULL )
			{
				ColorVertexBuffer = Params.OverrideColorVertexBuffer;
			}
			if( ColorVertexBuffer->GetNumVertices() > 0 )
			{
				Data.ColorComponent = FVertexStreamComponent(
					ColorVertexBuffer,
					0,	// Struct offset to color
					ColorVertexBuffer->GetStride(),
					VET_Color
					);
			}

#endif

			Data.TextureCoordinates.Empty();

			if( !Params.RenderData->VertexBuffer.GetUseFullPrecisionUVs() )
			{
				for(UINT UVIndex = 0;UVIndex < Params.RenderData->VertexBuffer.GetNumTexCoords();UVIndex++)
				{
					Data.TextureCoordinates.AddItem(FVertexStreamComponent(
						&Params.RenderData->VertexBuffer,
						STRUCT_OFFSET(TStaticMeshFullVertexFloat16UVs<MAX_TEXCOORDS>,UVs) + sizeof(FVector2DHalf) * UVIndex,
						Params.RenderData->VertexBuffer.GetStride(),
						VET_Half2
						));
				}
				if(	Params.Parent->LightMapCoordinateIndex >= 0 && (UINT)Params.Parent->LightMapCoordinateIndex < Params.RenderData->VertexBuffer.GetNumTexCoords())
				{
					Data.ShadowMapCoordinateComponent = FVertexStreamComponent(
						&Params.RenderData->VertexBuffer,
						STRUCT_OFFSET(TStaticMeshFullVertexFloat16UVs<MAX_TEXCOORDS>,UVs) + sizeof(FVector2DHalf) * Params.Parent->LightMapCoordinateIndex,
						Params.RenderData->VertexBuffer.GetStride(),
						VET_Half2
						);
				}
			}
			else
			{
				for(UINT UVIndex = 0;UVIndex < Params.RenderData->VertexBuffer.GetNumTexCoords();UVIndex++)
				{
					Data.TextureCoordinates.AddItem(FVertexStreamComponent(
						&Params.RenderData->VertexBuffer,
						STRUCT_OFFSET(TStaticMeshFullVertexFloat32UVs<MAX_TEXCOORDS>,UVs) + sizeof(FVector2D) * UVIndex,
						Params.RenderData->VertexBuffer.GetStride(),
						VET_Float2
						));
				}

				if(	Params.Parent->LightMapCoordinateIndex >= 0 && (UINT)Params.Parent->LightMapCoordinateIndex < Params.RenderData->VertexBuffer.GetNumTexCoords())
				{
					Data.ShadowMapCoordinateComponent = FVertexStreamComponent(
						&Params.RenderData->VertexBuffer,
						STRUCT_OFFSET(TStaticMeshFullVertexFloat32UVs<MAX_TEXCOORDS>,UVs) + sizeof(FVector2D) * Params.Parent->LightMapCoordinateIndex,
						Params.RenderData->VertexBuffer.GetStride(),
						VET_Float2
						);
				}
			}
			Params.VertexFactory->SetData(Data);
		});
}

#if UE3_RETAIL_TD
UBOOL FStaticMeshRenderData::ShouldKeepShadowVolumeData()
{
	const UBOOL bConsoleTarget = (GCookingTarget & (UE3::PLATFORM_Xbox360 | UE3::PLATFORM_PS3)) != 0;
	return (GIsEditor && !bConsoleTarget) || (GAllowShadowVolumes && (GIsGame || bConsoleTarget));
}

void FStaticMeshRenderData::InitResources(UStaticMesh* Parent)
{
	BeginInitResource(&IndexBuffer);
	if (WireframeIndexBuffer.Indices.Num())
	{
		BeginInitResource(&WireframeIndexBuffer);
	}
	BeginInitResource(&VertexBuffer);
	BeginInitResource(&PositionVertexBuffer);

	const UBOOL bUseShadowVolumeResources = ShouldKeepShadowVolumeData();
	if (bUseShadowVolumeResources)
	{
		BeginInitResource(&ShadowExtrusionVertexBuffer);
	}

	SetupVertexFactory(VertexFactory,Parent,NULL);
	BeginInitResource(&VertexFactory);

	if (bUseShadowVolumeResources)
	{
		ENQUEUE_UNIQUE_RENDER_COMMAND_ONEPARAMETER(
			InitStaticMeshShadowVertexFactory,
			FStaticMeshRenderData*,LOD,this,
			{
				FLocalShadowVertexFactory::DataType Streams;
				Streams.PositionComponent = FVertexStreamComponent(
					&LOD->PositionVertexBuffer,0,LOD->PositionVertexBuffer.GetStride(),VET_Float3);
				Streams.ExtrusionComponent = FVertexStreamComponent(
					&LOD->ShadowExtrusionVertexBuffer,0,LOD->ShadowExtrusionVertexBuffer.GetStride(),VET_Float1);
				LOD->ShadowVertexFactory.SetData(Streams);
			});
		BeginInitResource(&ShadowVertexFactory);
	}
}
#else
/**
 * Initializes the LOD's render resources.
 * @param Parent Parent mesh
 */
void FStaticMeshRenderData::InitResources(UStaticMesh* Parent)
{
	if (Parent->bUsedForInstancing &&
		VertexBuffer.GetNumVertices() &&
		Elements.Num() == 1 // You really can't use hardware instancing on the consoles with multiple elements because they share the same index buffer.
		// The mesh emitter doesn't bother to enforce this; it will just render wrong, even on the PC.
		)
	{
		if (IndexBuffer.Indices.Num())
		{
			IndexBuffer.SetupForInstancing(VertexBuffer.GetNumVertices(), Parent->ConsolePreallocateInstanceCount);
		}

		if (AdjacencyIndexBuffer.Indices.Num())
		{
			AdjacencyIndexBuffer.SetupForInstancing(VertexBuffer.GetNumVertices(), Parent->ConsolePreallocateInstanceCount);
		}
	}

	// Initialize the vertex and index buffers.
	BeginInitResource(&IndexBuffer);
	if( WireframeIndexBuffer.Indices.Num() )
	{
		BeginInitResource(&WireframeIndexBuffer);
	}
	BeginInitResource(&VertexBuffer);
	BeginInitResource(&PositionVertexBuffer);
	if( ColorVertexBuffer.GetNumVertices() > 0 )
	{
		BeginInitResource(&ColorVertexBuffer);
	}

#if WITH_D3D11_TESSELLATION
	if( GRHIShaderPlatform == SP_PCD3D_SM5 )
	{
		BeginInitResource(&AdjacencyIndexBuffer);
	}
#endif

	SetupVertexFactory( VertexFactory, Parent, NULL );
	BeginInitResource(&VertexFactory);

	const DWORD StaticMeshVertexMemory =
		VertexBuffer.GetStride() * VertexBuffer.GetNumVertices() +
		PositionVertexBuffer.GetStride() * PositionVertexBuffer.GetNumVertices();
	const DWORD StaticMeshIndexMemory = (IndexBuffer.Indices.Num() + WireframeIndexBuffer.Indices.Num()) * 2 +
#if WITH_D3D11_TESSELLATION
		( (GRHIShaderPlatform == SP_PCD3D_SM5) ? (AdjacencyIndexBuffer.Indices.Num() * 2) : (0) );
#else // #if WITH_D3D11_TESSELLATION
		0;
#endif // #if WITH_D3D11_TESSELLATION
	const DWORD ResourceVertexColorMemory = ColorVertexBuffer.GetStride() * ColorVertexBuffer.GetNumVertices();

#if PS3
	INC_DWORD_STAT_BY( bNeedsCPUAccess == FALSE ? STAT_StaticMeshVideoMemory : STAT_StaticMeshVertexMemory, StaticMeshVertexMemory );
	INC_DWORD_STAT_BY( bNeedsCPUAccess == FALSE ? STAT_ResourceVertexColorVideoMemory : STAT_ResourceVertexColorMemory, ResourceVertexColorMemory );
	INC_DWORD_STAT_BY( bNeedsCPUAccess == FALSE ? STAT_StaticMeshIndexVideoMemory : STAT_StaticMeshIndexMemory, StaticMeshIndexMemory );
#else
	INC_DWORD_STAT_BY( STAT_StaticMeshVertexMemory, StaticMeshVertexMemory );
	INC_DWORD_STAT_BY( STAT_ResourceVertexColorMemory, ResourceVertexColorMemory );
	INC_DWORD_STAT_BY( STAT_StaticMeshIndexMemory, StaticMeshIndexMemory );
#endif // PS3
}
#endif

/**
 * Releases the LOD's render resources.
 */
void FStaticMeshRenderData::ReleaseResources()
{
#if UE3_RETAIL_TD
	BeginReleaseResource(&IndexBuffer);
	BeginReleaseResource(&WireframeIndexBuffer);
	BeginReleaseResource(&VertexBuffer);
	BeginReleaseResource(&PositionVertexBuffer);
	BeginReleaseResource(&ShadowExtrusionVertexBuffer);
	BeginReleaseResource(&VertexFactory);
	BeginReleaseResource(&ShadowVertexFactory);
#else
	const DWORD StaticMeshVertexMemory =
		VertexBuffer.GetStride() * VertexBuffer.GetNumVertices() +
		PositionVertexBuffer.GetStride() * PositionVertexBuffer.GetNumVertices();
	const DWORD StaticMeshIndexMemory = (IndexBuffer.Indices.Num() + WireframeIndexBuffer.Indices.Num()) * 2 +
#if WITH_D3D11_TESSELLATION
		( (GRHIShaderPlatform == SP_PCD3D_SM5) ? (AdjacencyIndexBuffer.Indices.Num() * 2) : (0) );
#else // #if WITH_D3D11_TESSELLATION
		0;
#endif // #if WITH_D3D11_TESSELLATION
	const DWORD ResourceVertexColorMemory = ColorVertexBuffer.GetStride() * ColorVertexBuffer.GetNumVertices();

#if PS3
	DEC_DWORD_STAT_BY( bNeedsCPUAccess == FALSE ? STAT_StaticMeshVideoMemory : STAT_StaticMeshVertexMemory, StaticMeshVertexMemory );
	DEC_DWORD_STAT_BY( bNeedsCPUAccess == FALSE ? STAT_ResourceVertexColorVideoMemory : STAT_ResourceVertexColorMemory, ResourceVertexColorMemory );
	DEC_DWORD_STAT_BY( bNeedsCPUAccess == FALSE ? STAT_StaticMeshIndexVideoMemory : STAT_StaticMeshIndexMemory, StaticMeshIndexMemory );
#else
	DEC_DWORD_STAT_BY( STAT_StaticMeshVertexMemory, StaticMeshVertexMemory );
	DEC_DWORD_STAT_BY( STAT_ResourceVertexColorMemory, ResourceVertexColorMemory );
	DEC_DWORD_STAT_BY( STAT_StaticMeshIndexMemory, StaticMeshIndexMemory );
#endif // PS3

	// Release the vertex and index buffers.
#if WITH_D3D11_TESSELLATION
	if( GRHIShaderPlatform == SP_PCD3D_SM5 )
	{
		BeginReleaseResource(&AdjacencyIndexBuffer);
	}
#endif

	BeginReleaseResource(&IndexBuffer);
	BeginReleaseResource(&WireframeIndexBuffer);
	BeginReleaseResource(&VertexBuffer);
	BeginReleaseResource(&PositionVertexBuffer);
	BeginReleaseResource(&ColorVertexBuffer);

	// Release the vertex factories.
	BeginReleaseResource(&VertexFactory);
#endif
}

