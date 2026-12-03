/*=============================================================================
    Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#if UE3_RETAIL_TD
#include "EnginePrivate.h"

BEGIN_COMMANDLET(FixupSourceUVs,Editor)
	virtual void FixupUVs(INT Step, FStaticMeshTriangle* RawTriangles, INT NumTriangles);
	virtual UBOOL FindUV(const FStaticMeshTriangle* RawTriangles, INT UVChannel, INT NumTriangles, const FVector2D& UV);
	virtual UBOOL ValidateUVChannels(const FStaticMeshTriangle* RawTriangles, INT NumTriangles);
	virtual UBOOL CheckFixableType(INT Step, const FStaticMeshTriangle* RawTriangles, INT NumTriangles);
	virtual INT CheckFixable(const FStaticMeshTriangle* RawTriangles, INT NumTriangles);
	virtual UBOOL CheckUVs(FStaticMeshRenderData* RenderData, const FStaticMeshTriangle* RawTriangles);
END_COMMANDLET

static_assert(sizeof(UFixupSourceUVsCommandlet) == 0x7c);
static_assert(sizeof(FStaticMeshTriangle) == 0x100 && __builtin_offsetof(FStaticMeshTriangle, NumUVs) == 0xfc);
#else
#include "UnrealEd.h"
#endif

#include "../Inc/SavePackageHelper.h"

namespace
{
const FVector2D& SourceUV(const FStaticMeshTriangle& Triangle, INT Index)
{
	constexpr INT UVsPerVertex = ARRAY_COUNT(Triangle.UVs[0]);
	return Triangle.UVs[Index / UVsPerVertex][Index % UVsPerVertex];
}
}

INT UFixupSourceUVsCommandlet::Main( const FString & Params )
{
	// Parse command line args.
	FString			FullyQualified;
	TArray<FString> Tokens;
	TArray<FString> Switches;
	TArray<FString> FilesInPath;
	UBOOL			bResult, bPackageDirty;
	INT				Incorrect, Failed, FixType, i;

	const TCHAR * Parms = *Params;
	ParseCommandLine( Parms, Tokens, Switches );

	if( Tokens.Num() > 0 )
	{
		for( i = 0; i < Tokens.Num(); i++ )
		{
			GPackageFileCache->FindPackageFile( *Tokens( i ), NULL, FullyQualified );
			new( FilesInPath ) FString( FullyQualified );
		}
	}
	else
	{
		FilesInPath = GPackageFileCache->GetPackageFileList();
	}

	if( FilesInPath.Num() == 0 )
	{
		warnf( NAME_Warning, TEXT( "No packages found" ) );
		return 1;
	}

	Incorrect = 0;
	Failed = 0;

	// Iterate over all files checking for incorrect source UVs
	for( INT FileIndex = 0; FileIndex < FilesInPath.Num(); FileIndex++ )
	{
		const FFilename & Filename = FilesInPath( FileIndex );
		warnf( NAME_Log, TEXT( "Loading %s" ), *Filename );
		bPackageDirty = FALSE;

		UPackage * Package = UObject::LoadPackage( NULL, *Filename, LOAD_None );
		if( Package == NULL )
		{
			warnf( NAME_Error, TEXT( "Error loading %s!" ), *Filename );
			continue;
		}

		for( TObjectIterator<UStaticMesh>It; It; ++It )
		{
			UStaticMesh * StaticMesh = *It;
			if( StaticMesh->IsIn( Package ) )
			{
				FStaticMeshRenderData * StaticMeshRenderData = &StaticMesh->LODModels( 0 );
				FStaticMeshTriangle * RawTriangleData = ( FStaticMeshTriangle * )StaticMeshRenderData->RawTriangles.Lock( LOCK_READ_ONLY );

				if( RawTriangleData->NumUVs < 0 || RawTriangleData->NumUVs > 8 )
				{
					warnf( NAME_Warning, TEXT( "Bad number of raw UV channels (%d) in %s" ), RawTriangleData->NumUVs, *StaticMesh->GetName() );
					StaticMeshRenderData->RawTriangles.Unlock();
					continue;	
				}

				bResult = CheckUVs( StaticMeshRenderData, RawTriangleData );
				StaticMeshRenderData->RawTriangles.Unlock();

				if( !bResult )
				{
					warnf( NAME_Log, TEXT( "UV source data incorrect in %s - fixing" ), *StaticMesh->GetName() );
					Incorrect++;

					FStaticMeshTriangle* RawTriangleData = ( FStaticMeshTriangle* )StaticMeshRenderData->RawTriangles.Lock( LOCK_READ_WRITE );
					FixType = CheckFixable( RawTriangleData, StaticMeshRenderData->RawTriangles.GetElementCount() );
					if( FixType < 0 )
					{
						warnf( NAME_Warning, TEXT( "UV source data degenerate or invalid in %s - please reimport" ), *StaticMesh->GetName() );
						Failed++;
					}
					else
					{
						FixupUVs( FixType, RawTriangleData, StaticMeshRenderData->RawTriangles.GetElementCount() );
						bPackageDirty = TRUE;
					}

					StaticMeshRenderData->RawTriangles.Unlock();
				}
			}
		}

		// Write out the package if necessary
		if( bPackageDirty )
		{
			bResult = SavePackageHelper(Package, Filename);

			if( !bResult )
			{
				warnf( NAME_Log, TEXT( "Failed to save: %s" ), *Filename );
			}
		}

		UObject::CollectGarbage( RF_Native );
	}

	warnf( NAME_Log, TEXT( "%d source static mesh(es) with incorrect UV data, %d failed to fix up" ), Incorrect, Failed );
	return( 0 );
}

/**
 *	FixupUVs
 *
 *  Actually remap the UV coords
 */
void UFixupSourceUVsCommandlet::FixupUVs( INT step, FStaticMeshTriangle * RawTriangleData, INT NumRawTriangles )
{
	INT			i, j, k;

	for( i = 0; i < NumRawTriangles; i++ )
	{
		check( RawTriangleData[i].NumUVs < 3 );

		// Copy in the valid UVs
		for( j = 0; j < RawTriangleData[i].NumUVs; j++ )
		{
			for( k = 0; k < 3; k++ )
			{
				RawTriangleData[i].UVs[k][j] = SourceUV(RawTriangleData[i], k * step);
			}
		}

		// Zero out the remainder
		for( j = RawTriangleData[i].NumUVs; j < 8; j++ )
		{
			for( k = 0; k < 3; k++ )
			{
				RawTriangleData[i].UVs[k][j].X = 0.0f;
				RawTriangleData[i].UVs[k][j].Y = 0.0f;
			}
		}
	}
}

/**
 *	ValidateUVChannels
 *
 *  Make sure there are a valid number of UV channels that can be fixed up
 */
UBOOL UFixupSourceUVsCommandlet::ValidateUVChannels( const FStaticMeshTriangle * RawTriangleData, INT NumRawTriangles )
{
	INT			i, UVChannelCount;

	UVChannelCount = RawTriangleData[0].NumUVs;
	check( UVChannelCount > 0 );
	if( UVChannelCount > 2 )
	{
		return( FALSE );
	}

	// Check to make sure all source tris have the same number of UV channels
	for( i = 0; i < NumRawTriangles; i++ )
	{
		if( RawTriangleData[i].NumUVs != UVChannelCount )
		{
			return( FALSE );
		}
	}

	return( TRUE );
}

/**
 *	CheckFixableType
 *
 *  Check to see if the UVs were serialized out incorrectly
 */
UBOOL UFixupSourceUVsCommandlet::CheckFixableType( INT step, const FStaticMeshTriangle * RawTriangleData, INT NumRawTriangles )
{
	INT			i, j, UVChannelCount;
	INT			NullCounts[6];

	UVChannelCount = RawTriangleData[0].NumUVs;
	for( j = 0; j < UVChannelCount * 3; j++ )
	{
		NullCounts[j] = 0;
	}

	for( i = 0; i < NumRawTriangles; i++ )
	{
		// Check to make sure the UVs are all valid
		for( j = 0; j < UVChannelCount * 3; j++ )
		{
			const FVector2D& UV = SourceUV(RawTriangleData[i], j * step);
			if( appIsNaN( UV.X ) || appIsNaN( UV.Y ) )
			{
				return( FALSE );
			}

			if( !appIsFinite( UV.X ) && !appIsFinite( UV.Y ) )
			{
				return( FALSE );
			}

			// Cull 0.0 and #DEN
			if( fabs( UV.X ) > SMALL_NUMBER || fabs( UV.Y ) > SMALL_NUMBER )
			{
				continue;
			}

			NullCounts[j]++;
		}
	}

	// If any coord is zeroed out more than half the time, it's likley incorrect
	for( j = 0; j < UVChannelCount * 3; j++ )
	{
		if( NullCounts[j] > NumRawTriangles / 2 )
		{
			return( FALSE );
		}
	}

	return( TRUE );
}

/**
 *	CheckFixable
 */
INT UFixupSourceUVsCommandlet::CheckFixable( const FStaticMeshTriangle * RawTriangleData, INT NumRawTriangles )
{
	INT		i;

	if( !ValidateUVChannels( RawTriangleData, NumRawTriangles ) )
	{
		return( -1 );
	}

	for( i = 1; i < 4; i++ )
	{
		if( CheckFixableType( i, RawTriangleData, NumRawTriangles ) )
		{
			return( i );
		}
	}

	return( -1 );
}

/**
 *	FindUV
 *
 *  Find if a UV coord exists anywhere in the source static mesh data
 */
UBOOL UFixupSourceUVsCommandlet::FindUV( const FStaticMeshTriangle * RawTriangleData, INT UVChannel, INT NumRawTriangles, const FVector2D & UV )
{
	INT		i;

	for( i = 0; i < NumRawTriangles; i++ )
	{
		if( RawTriangleData[i].UVs[0][UVChannel] == UV )
		{
			return( TRUE );
		}

		if( RawTriangleData[i].UVs[1][UVChannel] == UV )
		{
			return( TRUE );
		}

		if( RawTriangleData[i].UVs[2][UVChannel] == UV )
		{
			return( TRUE );
		}
	}

	return( FALSE );
}

/**
 *	CheckUVs
 *
 *  Iterate over the final mesh data and check to see if every element of UV data exists somewhere in the source static mesh
 */
UBOOL UFixupSourceUVsCommandlet::CheckUVs( FStaticMeshRenderData * StaticMeshRenderData, const FStaticMeshTriangle * RawTriangleData )
{
	// As the conversion from raw triangles to indexed elements is non trivial and we are checking for a transposition error, just make sure
	// every UV pair in the final data exists somewhere in the raw data.
	INT NumRawTriangles = StaticMeshRenderData->RawTriangles.GetElementCount();

	for( UINT i = 0; i < StaticMeshRenderData->VertexBuffer.GetNumTexCoords(); i++ )
	{
		for( UINT j = 0; j < StaticMeshRenderData->NumVertices; j++ )
		{
			if( !FindUV( RawTriangleData, i, NumRawTriangles, StaticMeshRenderData->VertexBuffer.GetVertexUV(j,i) ) )
			{
				return( FALSE );
			}
		}
	}
	
	return( TRUE );
}

IMPLEMENT_CLASS( UFixupSourceUVsCommandlet );

#if UE3_RETAIL_TD
namespace UE3::RetailEditor
{
UClass* StaticClassFixupSourceUVsCommandlet()
{
	return UFixupSourceUVsCommandlet::StaticClass();
}
}
#endif
