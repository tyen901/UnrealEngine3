/*=============================================================================
    Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#if UE3_RETAIL_TD
#include "EnginePrivate.h"

BEGIN_COMMANDLET(DumpLightmapInfo,Editor)
END_COMMANDLET

static_assert(sizeof(UDumpLightmapInfoCommandlet) == 0x7c);
#else
#include "UnrealEd.h"
#endif

#include "UnTerrain.h"
#include "SpeedTree.h"
#include "PerfMem.h"
#include "../Inc/PackageHelperFunctions.h"

/* ==========================================================================================================
	UDumpLightmapInfoCommandlet
========================================================================================================== */
INT UDumpLightmapInfoCommandlet::Main( const FString& Params )
{
	TArray<FString> Tokens, Switches, Unused;
	ParseCommandLine(*Params, Tokens, Switches);

	// assume the first token is the map wildcard/pathname
	FString MapWildcard = Tokens.Num() > 0 ? Tokens(0) : FString(TEXT("*.")) + FURL::DefaultMapExt;
	TArray<FFilename> MapNames;
	NormalizePackageNames( Unused, MapNames, MapWildcard, NORMALIZE_ExcludeContentPackages);

	INT GCIndex=0;
	INT TotalMapsChecked=0;

	// Get time as a string
	FString CurrentTime = appSystemTimeString();

	for ( INT MapIndex = 0; MapIndex < MapNames.Num(); MapIndex++ )
	{
		const FFilename& Filename = MapNames(MapIndex);
		warnf( TEXT("Loading  %s...  (%i / %i)"), *Filename, MapIndex, MapNames.Num() );

		// NOTE: This check for autosaves maps assumes that there will never be a map
		// or directory that holds a map with the 'autosaves' sub-string in it!
		if (Filename.GetPath().InStr(TEXT("Autosaves"), FALSE, TRUE) != -1)
		{
			warnf(NAME_Log, TEXT("Skipping autosave map %s"), *Filename);
			continue;
		}

		UPackage* Package = UObject::LoadPackage( NULL, *Filename, LOAD_NoWarn );
		if ( Package == NULL )
		{
			warnf( NAME_Error, TEXT("Error loading %s!"), *Filename );
			continue;
		}

		// skip packages in the trashcan or PIE packages
		if ( (Package->PackageFlags&(PKG_Trash|PKG_PlayInEditor)) != 0 )
		{
			warnf(TEXT("Skipping %s (%s)"), *Filename, (Package->PackageFlags&PKG_Trash) != 0 ? TEXT("Trashcan Map") : TEXT("PIE Map"));
			UObject::CollectGarbage(RF_Native);
			continue;
		}

		// Find the world and load all referenced levels.
		UWorld* World = FindObjectChecked<UWorld>( Package, TEXT("TheWorld") );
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
						warnf(NAME_Log, TEXT("\tLoading sub-level %s"), *Filename);
						LoadPackage( NULL, *Filename, LOAD_None );
					}
				}
			}
		}
		else
		{
			warnf( NAME_Error, TEXT("Can't find TheWorld in %s!"), *Filename );
			continue;
		}

		TotalMapsChecked++;

		warnf(TEXT("Checking %s..."), *Filename);

		FString		CSVDirectory	= appGameLogDir() + TEXT("MapLightMapData") PATH_SEPARATOR;
		FString		CSVFilename		= TEXT("");
		FArchive*	CSVFile			= NULL;

		// Create CSV folder in case it doesn't exist yet.
		GFileManager->MakeDirectory( *CSVDirectory );

		// CSV: Human-readable spreadsheet format.
		CSVFilename	= FString::Printf(TEXT("%s%s-%s-%i-%s.csv"), *CSVDirectory, *(Filename.GetBaseFilename()), GGameName, GetChangeListNumberForPerfTesting(), *CurrentTime);
		CSVFile		= GFileManager->CreateFileWriter( *CSVFilename );
		if (CSVFile == NULL)
		{
			warnf(NAME_Log, TEXT("\t\tFailed to create CSV data file... check log for results!"));
		}
		else
		{
			// Write out header row.
			FString HeaderRow = FString::Printf(TEXT("Component,Resource,Lightmap Width, Lightmap Height, Lightmap (kB)%s"),LINE_TERMINATOR);
			CSVFile->Serialize( TCHAR_TO_ANSI( *HeaderRow ), HeaderRow.Len() );
		}

		// Iterate over all primitive components.
		for( TObjectIterator<UPrimitiveComponent> It; It; ++It )
		{
			UPrimitiveComponent*	PrimitiveComponent		= *It;
			UStaticMeshComponent*	StaticMeshComponent		= Cast<UStaticMeshComponent>(*It);
			UModelComponent*		ModelComponent			= Cast<UModelComponent>(*It);
			USkeletalMeshComponent*	SkeletalMeshComponent	= Cast<USkeletalMeshComponent>(*It);
			UTerrainComponent*		TerrainComponent		= Cast<UTerrainComponent>(*It);
			USpeedTreeComponent*	SpeedTreeComponent		= Cast<USpeedTreeComponent>(*It);
			UObject*				Resource				= NULL;
			AActor*					ActorOuter				= Cast<AActor>(PrimitiveComponent->GetOuter());

			// The static mesh is a static mesh component's resource.
			if( StaticMeshComponent )
			{
				Resource = StaticMeshComponent->StaticMesh;
			}
			// A model component is its own resource.
			else if( ModelComponent )			
			{
				// Make sure model component is referenced by level.
				ULevel* Level = CastChecked<ULevel>(ModelComponent->GetOuter());
				if( Level->ModelComponents.FindItemIndex( ModelComponent ) != INDEX_NONE )
				{
					Resource = ModelComponent;
				}
			}
			// The skeletal mesh of a skeletal mesh component is its resource.
			else if( SkeletalMeshComponent )
			{
				Resource = SkeletalMeshComponent->SkeletalMesh;
			}
			// A terrain component's resource is the terrain actor.
			else if( TerrainComponent )
			{
				Resource = TerrainComponent->GetTerrain();
			}
			// The speed tree actor of a speed tree component is its resource.
			else if( SpeedTreeComponent )
			{
				Resource = SpeedTreeComponent->SpeedTree;
			}

			// Dont' care about components without a resource.
			if(	!Resource )
			{
				continue;
			}

			// Require actor association for selection and to disregard mesh emitter components. The exception being model components.
			if (!(ActorOuter || ModelComponent))
			{
				continue;
			}

			// Don't list pending kill components.
			if (PrimitiveComponent->IsPendingKill())
			{
				continue;
			}

			// Figure out memory used by light and shadow maps and light/ shadow map resolution.
			INT LightMapWidth	= 0;
			INT LightMapHeight	= 0;
			PrimitiveComponent->GetLightMapResolution( LightMapWidth, LightMapHeight );
			INT LMSMResolution	= appSqrt( LightMapHeight * LightMapWidth );
			INT LightMapData	= 0;
			INT ShadowMapData	= 0;
			PrimitiveComponent->GetLightAndShadowMapMemoryUsage( LightMapData, ShadowMapData );

			if ((LightMapWidth != 0) && (LightMapHeight != 0))
			{
				warnf(TEXT("%4dx%4d - %s (%s)"),
					LightMapWidth, LightMapHeight, *(PrimitiveComponent->GetName()), *(Resource->GetFullName()));
				if( CSVFile )
				{	
					FString HeaderRow = FString::Printf(TEXT("Component,Resource,Lightmap Width, Lightmap Height, Lightmap (kB)"));
					FString OutString = FString::Printf(TEXT("%s,%s,%d,%d,%d%s"),
						*(PrimitiveComponent->GetName()), *(Resource->GetFullName()),
						LightMapWidth, LightMapHeight, LightMapData, LINE_TERMINATOR);
					CSVFile->Serialize( TCHAR_TO_ANSI( *OutString ), OutString.Len() );
				}
			}
		}

		if (CSVFile)
		{
			// Close and delete archive.
			CSVFile->Close();
			delete CSVFile;
		}

		// collecting garbage every N maps instead of every map makes the commandlet run much faster
		if( (++GCIndex % 1) == 0 )
		{
			UObject::CollectGarbage(RF_Native);
		}
	}

	return 0;
}
IMPLEMENT_CLASS(UDumpLightmapInfoCommandlet);

#if UE3_RETAIL_TD
namespace UE3::RetailEditor
{
UClass* StaticClassDumpLightmapInfoCommandlet()
{
    return UDumpLightmapInfoCommandlet::StaticClass();
}
}
#endif
