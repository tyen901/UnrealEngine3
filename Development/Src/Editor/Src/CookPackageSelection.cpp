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

UBOOL FCookPackageSelection::InitializeUserCook(const FCookPackagesOptions& Options,
	const TCHAR* EngineConfigFilename, UGuidCache& GuidCache)
{
	bOnlyCookDependencies = TRUE;
	TSet<FString> LoadedAtStartup;
	for (FObjectIterator It; It; ++It)
	{
		if (ULinkerLoad* Linker = It->GetLinker())
		{
			LoadedAtStartup.Add(Linker->Filename);
		}
	}

	TMap<FName, TArray<FName> > ForcedPackages;
	GConfig->Parse1ToNSectionOfNames(TEXT("Engine.PackagesToForceCookPerMap"), TEXT("Map"),
		TEXT("Package"), ForcedPackages, EngineConfigFilename);
	for (INT Index = 0; Index < Options.GetTokens().Num(); ++Index)
	{
		const FString& Token = Options.GetTokens()(Index);
		if (Token.InStr(TEXT("=")) != INDEX_NONE)
		{
			continue;
		}

		FString Filename;
		if (!GPackageFileCache->FindPackageFile(*Token, NULL, Filename))
		{
			warnf(NAME_Error, TEXT("Cook source package not found: %s"), *Token);
			return FALSE;
		}
		UPackage* Package = LoadPackageForCooking(*Filename, Options, GuidCache);
		if (!Package || (Package->PackageFlags & PKG_Cooked))
		{
			warnf(NAME_Error, TEXT("Expected an uncooked package: %s"), *Filename);
			return FALSE;
		}
		TArray<FString>& Selected = (Package->PackageFlags & PKG_ContainsMap) ? TokenMaps
			: (Package->PackageFlags & PKG_ContainsScript) ? TokenScripts : TokenContent;
		Selected.AddUniqueItem(Filename);
		if (const TArray<FName>* Forced = ForcedPackages.Find(Package->GetFName()))
		{
			for (INT ForcedIndex = 0; ForcedIndex < Forced->Num(); ++ForcedIndex)
			{
				const FString Name = (*Forced)(ForcedIndex).ToString();
				FString ForcedFilename;
				if (!GPackageFileCache->FindPackageFile(*Name, NULL, ForcedFilename)
					|| !LoadPackageForCooking(*ForcedFilename, Options, GuidCache))
				{
					warnf(NAME_Error, TEXT("Could not load forced cook package: %s"), *Name);
					return FALSE;
				}
			}
		}

		// Load sublevels before collecting live linker dependencies.
		TArray<FString> Sublevels;
		for (TObjectIterator<UWorld> World; World; ++World)
		{
			if (!World->IsIn(Package) || !World->PersistentLevel)
				continue;
			AWorldInfo* Info = World->GetWorldInfo();
			for (INT LevelIndex = 0; LevelIndex < Info->StreamingLevels.Num(); ++LevelIndex)
			{
				ULevelStreaming* Level = Info->StreamingLevels(LevelIndex);
				if (!Level || Level->PackageName == NAME_None)
					continue;
				FString Sublevel;
				if (!GPackageFileCache->FindPackageFile(*Level->PackageName.ToString(), NULL, Sublevel))
				{
					warnf(NAME_Error, TEXT("Cannot resolve streaming level %s in %s"),
						*Level->PackageName.ToString(), *Filename);
					return FALSE;
				}
				Sublevels.AddUniqueItem(Sublevel);
			}
		}
		for (INT SubIndex = 0; SubIndex < Sublevels.Num(); ++SubIndex)
		{
			if (!LoadPackageForCooking(*Sublevels(SubIndex), Options, GuidCache))
			{
				warnf(NAME_Error, TEXT("Could not load cook sublevel: %s"), *Sublevels(SubIndex));
				return FALSE;
			}
			TokenMaps.AddUniqueItem(Sublevels(SubIndex));
		}
		for (FObjectIterator It; It; ++It)
		{
			ULinkerLoad* Linker = It->GetLinker();
			if (Linker && !LoadedAtStartup.Contains(Linker->Filename) &&
				!(Linker->Summary.PackageFlags & PKG_Cooked) && !(It->GetOutermost()->PackageFlags & PKG_Cooked))
			{
				Dependencies.Set(Linker->Filename, 0);
			}
		}
		CollectCookerGarbage();
	}
	if (!TokenMaps.Num() && !TokenScripts.Num() && !TokenContent.Num())
	{
		warnf(NAME_Error, TEXT("Specify an authored PC package to cook."));
		return FALSE;
	}
	return TRUE;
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
		// Overlay tokens already identify individual language carriers, including sublevels.
		if (Options.bLocalizedOnly)
		{
			continue;
		}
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
