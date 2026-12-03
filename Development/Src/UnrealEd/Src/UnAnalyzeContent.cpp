/*=============================================================================
UnAnalyzeContent.cpp: Level content usage commandlet
Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/
#if UE3_RETAIL_TD
#include "EnginePrivate.h"
#include "EngineMaterialClasses.h"
#include "UnModelResources.h"

BEGIN_COMMANDLET(AnalyzeContent,Editor)
	void StaticInitialize();
END_COMMANDLET

static_assert(sizeof(UAnalyzeContentCommandlet) == 0x7c);
#else
#include "UnrealEd.h"
#include "EngineMaterialClasses.h"
#include "UnModelResources.h"
#endif

/*-----------------------------------------------------------------------------
AnalyzeContent commandlet.
-----------------------------------------------------------------------------*/

/**
* Helper structure to hold level/ usage count information.
*/
struct FLevelResourceStat
{
	/** Level package.						*/
	UObject*	LevelPackage;
	/** Usage count in above level package.	*/
	INT			Count;

	/**
	* Constructor, initializing Count to 1 and setting package.
	*
	* @param InLevelPackage	Level package to use
	*/
	FLevelResourceStat( UObject* InLevelPackage )
		: LevelPackage( InLevelPackage )
		, Count( 1 )
	{}
};
/**
* Helper structure containing usage information for a single resource and multiple levels.
*/
struct FResourceStat
{
	/** Resource object.											*/
	UObject*					Resource;
	/** Total number this resource is used across all levels.		*/
	INT							TotalCount;
	/** Array of detailed per level resource usage breakdown.		*/
	TArray<FLevelResourceStat>	LevelResourceStats;

	/**
	* Constructor
	*
	* @param	InResource		Resource to use
	* @param	LevelPackage	Level package to use
	*/
	FResourceStat( UObject* InResource, UObject* LevelPackage )
		:	Resource( InResource )
		,	TotalCount( 1 )
	{
		// Create initial stat entry.
		LevelResourceStats.AddItem( FLevelResourceStat( LevelPackage ) );
	}

	/**
	* Increment usage count by one
	*
	* @param	LevelPackage	Level package using the resource.
	*/
	void IncrementUsage( UObject* LevelPackage )
	{
		// Iterate over all level resource stats to find existing entry.
		UBOOL bFoundExisting = FALSE;
		for( INT LevelIndex=0; LevelIndex<LevelResourceStats.Num(); LevelIndex++ )
		{
			FLevelResourceStat& LevelResourceStat = LevelResourceStats(LevelIndex);
			// We found a match.
			if( LevelResourceStat.LevelPackage == LevelPackage )
			{
				// Increase its count and exit loop.
				LevelResourceStat.Count++;
				bFoundExisting = TRUE;
				break;
			}
		}
		// No existing entry has been found, add new one.
		if( !bFoundExisting )
		{
			LevelResourceStats.AddItem( FLevelResourceStat( LevelPackage ) );
		}
		// Increase total count.
		TotalCount++;
	}
};
/** Compare function used by sort. Sorts in descending order. */
IMPLEMENT_COMPARE_CONSTREF( FResourceStat, UnPackageUtilities, { return B.TotalCount - A.TotalCount; } );

/**
* Class encapsulating stats functionality.
*/
class FResourceStatContainer
{
public:
	/**
	* Constructor
	*
	* @param	InDescription	Description used for dumping stats.
	*/
	FResourceStatContainer( const TCHAR* InDescription )
		:	Description( InDescription )
	{}

	/**
	* Function called when a resource is encountered in a level to increment count.
	*
	* @param	Resource		Encountered resource.
	* @param	LevelPackage	Level package resource was encountered in.
	*/
	void EncounteredResource( UObject* Resource, UObject* LevelPackage )
	{
		FResourceStat* ResourceStatPtr = ResourceToStatMap.Find( Resource );
		// Resource has existing stat associated.
		if( ResourceStatPtr != NULL )
		{
			ResourceStatPtr->IncrementUsage( LevelPackage );
		}
		// Associate resource with new stat.
		else
		{
			FResourceStat ResourceStat( Resource, LevelPackage );
			ResourceToStatMap.Set( Resource, ResourceStat );
		}
	}

	/**
	* Dumps all the stats information sorted to the log.
	*/
	void DumpStats()
	{
		// Copy TMap data into TArray so it can be sorted.
		TArray<FResourceStat> SortedList;
		for( TMap<UObject*,FResourceStat>::TIterator It(ResourceToStatMap); It; ++It )
		{
			SortedList.AddItem( It.Value() );
		}
		// Sort the list in descending order by total count.
		Sort<USE_COMPARE_CONSTREF(FResourceStat,UnPackageUtilities)>( SortedList.GetTypedData(), SortedList.Num() );

#if !UE3_RETAIL_TD
		warnf( NAME_Log, TEXT("") );
		warnf( NAME_Log, TEXT("") );
		warnf( NAME_Log, TEXT("Stats for %s."), *Description );
		warnf( NAME_Log, TEXT("") );

		// Iterate over all entries and dump info.
		for( INT i=0; i<SortedList.Num(); i++ )
		{
			const FResourceStat& ResourceStat = SortedList(i);
			warnf( NAME_Log, TEXT("%4i use%s%4i level%s for%s   %s"),
				ResourceStat.TotalCount,
				ResourceStat.TotalCount > 1 ? TEXT("s in") : TEXT(" in "),
				ResourceStat.LevelResourceStats.Num(),
				ResourceStat.LevelResourceStats.Num() > 1 ? TEXT("s") : TEXT(""),
				ResourceStat.LevelResourceStats.Num() > 1 ? TEXT("") : TEXT(" "),
				*ResourceStat.Resource->GetFullName() );

			for( INT LevelIndex=0; LevelIndex<ResourceStat.LevelResourceStats.Num(); LevelIndex++ )
			{
				const FLevelResourceStat& LevelResourceStat = ResourceStat.LevelResourceStats(LevelIndex);
				warnf( NAME_Log, TEXT("    %4i use%s: %s"),
					LevelResourceStat.Count,
					LevelResourceStat.Count > 1 ? TEXT("s in") : TEXT("  in"),
					*LevelResourceStat.LevelPackage->GetName() );
			}
		}
#endif
	}
private:
	/** Map from resource to stat helper structure. */
	TMap<UObject*,FResourceStat>	ResourceToStatMap;
	/** Description used for dumping stats.			*/
	FString							Description;
};

void UAnalyzeContentCommandlet::StaticInitialize()
{
	ShowErrorCount = FALSE;
}

INT UAnalyzeContentCommandlet::Main( const FString& Params )
{
	// Parse command line.
	TArray<FString> Tokens;
	TArray<FString> Switches;

	const TCHAR* Parms = *Params;
	ParseCommandLine(Parms, Tokens, Switches);

	// Retrieve all package file names and iterate over them, comparing them to tokens.
	TArray<FString> PackageFileList = GPackageFileCache->GetPackageFileList();
	for( INT PackageIndex=0; PackageIndex<PackageFileList.Num(); PackageIndex++ )
	{
		// Tokens on the command line are package names.
		for( INT TokenIndex=0; TokenIndex<Tokens.Num(); TokenIndex++ )
		{
			// Compare the two and see whether we want to include this package in the analysis.
			FFilename PackageName = PackageFileList( PackageIndex );
			if( Tokens(TokenIndex) == PackageName.GetBaseFilename() )
			{
				UPackage* Package = UObject::LoadPackage( NULL, *PackageName, LOAD_None );
				if( Package != NULL )
				{
					// Find the world and load all referenced levels.
#if UE3_RETAIL_TD
					UWorld* World = FindObject<UWorld>( Package, TEXT("TheWorld") );
#else
					warnf( NAME_Log, TEXT("Loading %s"), *PackageName );
					UWorld* World = FindObjectChecked<UWorld>( Package, TEXT("TheWorld") );
#endif
					if( World )
					{
						AWorldInfo* WorldInfo	= World->GetWorldInfo();
						// Iterate over streaming level objects loading the levels.
						for( INT LevelIndex=0; LevelIndex<WorldInfo->StreamingLevels.Num(); LevelIndex++ )
						{
							ULevelStreaming* StreamingLevel = WorldInfo->StreamingLevels(LevelIndex);
							if( StreamingLevel )
							{
								// Load package if found.
								FString Filename;
								if( GPackageFileCache->FindPackageFile( *StreamingLevel->PackageName.ToString(), NULL, Filename ) )
								{
#if !UE3_RETAIL_TD
									warnf(NAME_Log, TEXT("Loading sub-level %s"), *Filename);
#endif
									LoadPackage( NULL, *Filename, LOAD_None );
								}
							}
						}
					}
				}
#if !UE3_RETAIL_TD
				else
				{
					warnf( NAME_Error, TEXT("Error loading %s!"), *PackageName );
				}
#endif
			}
		}
	}

	// By now all objects are in memory.

	FResourceStatContainer StaticMeshMaterialStats( TEXT("materials applied to static meshes") );
	FResourceStatContainer StaticMeshStats( TEXT("static meshes placed in levels") );
	FResourceStatContainer BSPMaterialStats( TEXT("materials applied to BSP surfaces") );

	// Iterate over all static mesh components and add their materials and static meshes.
	for( TObjectIterator<UStaticMeshComponent> It; It; ++It )
	{
		UStaticMeshComponent*	StaticMeshComponent = *It;
		UPackage*				LevelPackage		= StaticMeshComponent->GetOutermost();

		// Only add if the outer is a map package.
		if( LevelPackage->ContainsMap() )
		{
			if( StaticMeshComponent->StaticMesh && StaticMeshComponent->StaticMesh->LODModels.Num() )
			{
				// Populate materials array, avoiding duplicate entries.
				TArray<UMaterial*> Materials;
				INT MaterialCount = StaticMeshComponent->StaticMesh->LODModels(0).Elements.Num();
				for( INT MaterialIndex=0; MaterialIndex<MaterialCount; MaterialIndex++ )
				{
					UMaterialInterface* MaterialInterface = StaticMeshComponent->GetMaterial( MaterialIndex );
					if( MaterialInterface && MaterialInterface->GetMaterial() )
					{
						Materials.AddUniqueItem( MaterialInterface->GetMaterial() );
					}
				}

				// Iterate over materials and create/ update associated stats.
				for( INT MaterialIndex=0; MaterialIndex<Materials.Num(); MaterialIndex++ )
				{
					UMaterial* Material = Materials(MaterialIndex);
					// Track materials applied to static meshes.
					StaticMeshMaterialStats.EncounteredResource( Material, LevelPackage );
				}
			}

			// Track static meshes used by static mesh components.
			if( StaticMeshComponent->StaticMesh )
			{
				StaticMeshStats.EncounteredResource( StaticMeshComponent->StaticMesh, LevelPackage );
			}
		}
	}

	for( TObjectIterator<ABrush> It; It; ++It )
	{
		ABrush*		BrushActor		= *It;
		UPackage*	LevelPackage	= BrushActor->GetOutermost();

		// Only add if the outer is a map package.
		if( LevelPackage->ContainsMap() )
		{
			if( BrushActor->Brush && BrushActor->Brush->Polys )
			{
				UPolys* Polys = BrushActor->Brush->Polys;

				// Populate materials array, avoiding duplicate entries.
				TArray<UMaterial*> Materials;
				for( INT ElementIndex=0; ElementIndex<Polys->Element.Num(); ElementIndex++ )
				{
					const FPoly& Poly = Polys->Element(ElementIndex);
					if( Poly.Material && Poly.Material->GetMaterial() )
					{
						Materials.AddUniqueItem( Poly.Material->GetMaterial() );
					}
				}

				// Iterate over materials and create/ update associated stats.
				for( INT MaterialIndex=0; MaterialIndex<Materials.Num(); MaterialIndex++ )
				{
					UMaterial* Material = Materials(MaterialIndex);
					// Track materials applied to BSP.
					BSPMaterialStats.EncounteredResource( Material, LevelPackage );
				}
			}
		}
	}

	// Dump stat summaries.
	StaticMeshMaterialStats.DumpStats();
	StaticMeshStats.DumpStats();
	BSPMaterialStats.DumpStats();

	return 0;
}
IMPLEMENT_CLASS(UAnalyzeContentCommandlet)

#if UE3_RETAIL_TD
namespace UE3::RetailEditor
{
UClass* StaticClassAnalyzeContentCommandlet()
{
	return UAnalyzeContentCommandlet::StaticClass();
}
}
#endif
