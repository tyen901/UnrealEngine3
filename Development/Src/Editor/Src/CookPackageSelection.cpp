/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "ScopedPointer.h"
#include "../Inc/CookPackageInputs.h"
#include "../Inc/CookPackagePlan.h"
#include "../Inc/CookPackagesOptions.h"

namespace UE3::RetailEditor
{
namespace
{
void CollectCookerGarbage()
{
	GWorld->ClearComponents();
	UObject::CollectGarbage(RF_Native);
	for (TObjectIterator<UWorld> It; It; ++It)
	{
		UWorld* World = *It;
		if (World != GWorld)
		{
			UObject::StaticExec(*FString::Printf(TEXT("OBJ REFS CLASS=WORLD NAME=%s.TheWorld"),
				*World->GetOutermost()->GetName()));
			const TMap<UObject*,UProperty*> Route = FArchiveTraceRoute::FindShortestRootPath(
				World, TRUE, GARBAGE_COLLECTION_KEEPFLAGS);
			FArchiveTraceRoute::PrintRootPath(Route, World);
		}
	}
}

void AppendLegacyStreamingPackages(TArray<FString>& Filenames, const FString& SourceFilename)
{
	UPackage* Package = UObject::LoadPackage(NULL, *SourceFilename, LOAD_None);
	for (TObjectIterator<UWorld> It; It; ++It)
	{
		if (It->IsIn(Package))
		{
			const TArrayNoInit<ULevelStreaming*>& StreamingLevels = It->GetWorldInfo()->StreamingLevels;
			for (INT LevelIndex = 0; LevelIndex < StreamingLevels.Num(); ++LevelIndex)
			{
				if (ULevelStreaming* StreamingLevel = StreamingLevels(LevelIndex))
				{
					FString Filename;
					if (GPackageFileCache->FindPackageFile(*StreamingLevel->PackageName.ToString(), NULL, Filename))
					{
						Filenames.AddItem(Filename);
					}
				}
			}
		}
	}
	CollectCookerGarbage();
}
}

void FCookPackageSelection::InitializeStandardCook(const FCookPackagesOptions& Options,
	const TArray<FString>& Tokens, const TCHAR* PlatformEngineConfigFilename)
{
	bOnlyCookDependencies = FALSE;
	GConfig->GetBool(TEXT("Engine.Engine"), TEXT("bCookSeparateSharedMPResources"),
		bCookSeparateSharedMPResources, GEngineIni);
	TArray<FString> PackageNames = Tokens;
	if (!Options.bDistributed)
	{
		GetConfiguredCookPackages(PackageNames, TEXT("Engine.PackagesToAlwaysCook"), TEXT("Package"),
			PlatformEngineConfigFilename);
	}

	for (INT TokenIndex = 0; TokenIndex < PackageNames.Num(); ++TokenIndex)
	{
		FString Filename;
		if (!GPackageFileCache->FindPackageFile(*PackageNames(TokenIndex), NULL, Filename))
		{
			continue;
		}

		FPackageFileSummary Summary;
		{
			TScopedPointer<FArchive> Reader(GFileManager->CreateFileReader(*Filename));
			if (!Reader)
			{
				continue;
			}
			*Reader << Summary;
		}

		TArray<FString>& Selected = (Summary.PackageFlags & PKG_ContainsMap) ? TokenMaps
			: (Summary.PackageFlags & PKG_ContainsScript) ? TokenScripts : TokenContent;
		Selected.AddItem(Filename);
		if (Summary.HasAdditionalPackagesToCookField())
		{
			for (INT PackageIndex = 0; PackageIndex < Summary.AdditionalPackagesToCook.Num(); ++PackageIndex)
			{
				if (GPackageFileCache->FindPackageFile(*Summary.AdditionalPackagesToCook(PackageIndex), NULL, Filename))
				{
					Selected.AddItem(Filename);
				}
			}
		}
		else if (&Selected == &TokenMaps)
		{
			AppendLegacyStreamingPackages(TokenMaps, Filename);
		}
	}
}

}
