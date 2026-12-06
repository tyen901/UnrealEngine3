/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "ScopedPointer.h"
#include "../Inc/CookPackageInputs.h"
#include "../Inc/CookPackageIO.h"
#include "../Inc/CookPackagePlan.h"
#include "../Inc/CookPackagesOptions.h"

namespace UE3::RetailEditor
{
namespace
{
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

void FCookPackageSelection::InitializeUserCook(const FCookPackagesOptions& Options,
	const TCHAR* EngineConfigFilename, UGuidCache& GuidCache)
{
	bOnlyCookDependencies = TRUE;
	TSet<FString> ExistingPackages;
	for (FObjectIterator It; It; ++It)
	{
		if (ULinkerLoad* Linker = It->GetLinker())
		{
			ExistingPackages.Add(Linker->Filename);
		}
	}

	TMap<FName, TArray<FName> > ForcedPackages;
	GConfig->Parse1ToNSectionOfNames(TEXT("Engine.PackagesToForceCookPerMap"), TEXT("Map"),
		TEXT("Package"), ForcedPackages, EngineConfigFilename);
	for (INT Index = 0; Index < Options.GetTokens().Num(); ++Index)
	{
		FString Filename;
		if (!GPackageFileCache->FindPackageFile(*Options.GetTokens()(Index), NULL, Filename))
		{
			continue;
		}
		UPackage* Package = LoadPackageForCooking(*Filename, Options, GuidCache);
		if (!Package)
		{
			continue;
		}
		TArray<FString>& Selected = (Package->PackageFlags & PKG_ContainsMap) ? TokenMaps
			: (Package->PackageFlags & PKG_ContainsScript) ? TokenScripts : TokenContent;
		Selected.AddItem(Filename);
		if (const TArray<FName>* Forced = ForcedPackages.Find(Package->GetFName()))
		{
			for (INT ForcedIndex = 0; ForcedIndex < Forced->Num(); ++ForcedIndex)
			{
				if (GPackageFileCache->FindPackageFile(*(*Forced)(ForcedIndex).ToString(), NULL, Filename))
				{
					LoadPackageForCooking(*Filename, Options, GuidCache);
				}
			}
		}
	}

	TArray<FString> Streaming;
	for (TObjectIterator<UWorld> It; It; ++It)
	{
		AWorldInfo* WorldInfo = It->GetWorldInfo();
		for (INT Index = 0; Index < WorldInfo->StreamingLevels.Num(); ++Index)
		{
			const ULevelStreaming* Level = WorldInfo->StreamingLevels(Index);
			FString Filename;
			if (Level && GPackageFileCache->FindPackageFile(*Level->PackageName.ToString(), NULL, Filename))
			{
				Streaming.AddUniqueItem(Filename);
			}
		}
	}
	for (INT Index = 0; Index < Streaming.Num(); ++Index)
	{
		LoadPackageForCooking(*Streaming(Index), Options, GuidCache);
	}

	for (FObjectIterator It; It; ++It)
	{
		ULinkerLoad* Linker = It->GetLinker();
		if (Linker && !ExistingPackages.Contains(Linker->Filename)
			&& !(It->GetOutermost()->PackageFlags & PKG_Cooked) && !(Linker->Summary.PackageFlags & PKG_Cooked))
		{
			Dependencies.Set(Linker->Filename, 0);
		}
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
