/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "../Inc/CookPackageInputs.h"
#include "../Inc/CookPackagePlan.h"
#include "../Inc/CookPackagesOptions.h"
#include "../Inc/PersistentCookerData.h"

namespace UE3::RetailEditor
{
namespace
{
UBOOL IsWrongCookLanguage(const FString& PackageName, const TCHAR* Language)
{
	const INT Separator = PackageName.InStr(TEXT("_"), TRUE);
	if (Separator == INDEX_NONE)
	{
		return FALSE;
	}
	const FString Suffix = PackageName.Right(PackageName.Len() - Separator - 1);
	return appGetRetailCookedLanguageExtensions().ContainsItem(Suffix) && Suffix != Language;
}

UBOOL AreSeekFreeDependenciesNewer(const FFilename& SourceFilename, DOUBLE DestinationTime)
{
	UObject::BeginLoad();
	ULinkerLoad* Linker = UObject::GetPackageLinker(NULL, *SourceFilename, LOAD_NoVerify, NULL, NULL);
	UObject::EndLoad();

	TSet<FDependencyRef> Exports;
	for (INT ExportIndex = 0; ExportIndex < Linker->ExportMap.Num(); ++ExportIndex)
	{
		Linker->GatherExportDependencies(ExportIndex, Exports);
	}

	TArray<FName> Packages;
	for (TSet<FDependencyRef>::TConstIterator It(Exports); It; ++It)
	{
		Packages.AddUniqueItem(It->Linker->LinkerRoot->GetFName());
	}

	for (INT PackageIndex = 0; PackageIndex < Packages.Num(); ++PackageIndex)
	{
		FString Filename;
		if (GPackageFileCache->FindPackageFile(*Packages(PackageIndex).ToString(), NULL, Filename)
			&& GFileManager->GetFileTimestamp(*Filename) > DestinationTime)
		{
			return TRUE;
		}
	}
	return FALSE;
}

struct FCookPackageGroups
{
	TArray<FPackageToCook> Optional;
	TArray<FPackageToCook> Required;
	TArray<FPackageToCook> Script;
	TArray<FPackageToCook> Startup;
	TArray<FPackageToCook> StandaloneSeekFree;
	TArray<FPackageToCook> Maps;
	TArray<FPackageToCook> MultiplayerMaps;

	FCookPackagePlan Order(const FCookPackageInputs& Inputs, UBOOL bDistributed, UBOOL bRecookStartup)
	{
		FCookPackagePlan Plan;
		Plan.Packages += Optional;
		Plan.FirstRequiredPackage = Plan.Packages.Num();
		Plan.Packages += Required;
		Plan.FirstScriptPackage = Plan.Packages.Num();
		if (Script.Num())
		{
			Plan.FirstGameScriptPackage = Plan.FirstScriptPackage + Inputs.TargetScripts.EngineNative.Num();
			TArray<FString> ScriptNames = Inputs.TargetScripts.EngineNative;
			ScriptNames += Inputs.TargetScripts.GameNative;
			for (INT NameIndex = 0; NameIndex < ScriptNames.Num(); ++NameIndex)
			{
				for (INT PackageIndex = 0; PackageIndex < Script.Num(); ++PackageIndex)
				{
					if (Script(PackageIndex).SourceFilename.GetBaseFilename() == ScriptNames(NameIndex))
					{
						Plan.Packages.AddItem(Script(PackageIndex));
						break;
					}
				}
			}
		}

		Plan.FirstStartupPackage = Plan.Packages.Num();
		if (!bDistributed)
		{
			if (bRecookStartup || StandaloneSeekFree.Num() || Maps.Num() || MultiplayerMaps.Num())
			{
				if (!bRecookStartup)
				{
					for (INT PackageIndex = 0; PackageIndex < Startup.Num(); ++PackageIndex)
					{
						Startup(PackageIndex).bShouldOnlyLoad = TRUE;
					}
				}
				Plan.Packages += Startup;
			}
			Plan.Packages += StandaloneSeekFree;
		}

		if (Maps.Num())
		{
			Plan.FirstMapPackage = Plan.Packages.Num();
			Plan.Packages += Maps;
		}
		if (MultiplayerMaps.Num())
		{
			Plan.FirstMultiplayerMapPackage = Plan.Packages.Num();
			Plan.Packages += MultiplayerMaps;
		}
		return Plan;
	}
};

UBOOL IsRecognizedScript(const FCookScriptPackages& Scripts, const FString& Name)
{
	return Scripts.EngineNative.ContainsItem(Name) || Scripts.GameNative.ContainsItem(Name)
		|| Scripts.Game.ContainsItem(Name);
}
}

FCookPackagePlan GeneratePackageList(const FCookPackagesOptions& Options, const FCookPackageInputs& Inputs,
	const FCookPackageSelection& Selection, UPersistentCookerData& CookerData)
{
	FCookPackageGroups Groups;
	const UBOOL bLocalizedCook = appStricmp(UObject::GetLanguage(), TEXT("INT")) != 0;
	UBOOL bRecookNativeScript = Options.bForceRecookSeekFree || bLocalizedCook;
	const UBOOL bRecookMaps = bRecookNativeScript;
	UBOOL bRecookStartup = bRecookNativeScript;

	for (INT Pass = 0; Pass < 2; ++Pass)
	{
		for (INT FileIndex = 0; FileIndex < Inputs.SourceFiles.Num(); ++FileIndex)
		{
			const FCookPackageFiles Files(Options, Inputs.SourceFiles(FileIndex));
			const FFilename& Source = Files.SourceFilename;
			const FFilename& Destination = Files.DestinationFilename;
			const FString Name = Source.GetBaseFilename();
			if (!Options.IsSelectedPackage(Source) || !Destination.Len())
			{
				continue;
			}

			const FString UpperPath = Source.ToUpper();
			const UBOOL bShaderCache = UpperPath.InStr(TEXT("SHADERCACHE")) != INDEX_NONE;
			const UBOOL bAutosave = UpperPath.InStr(TEXT("AUTOSAVES")) != INDEX_NONE;
			const UBOOL bPlayInEditor = bAutosave && Source.InStr(TEXT("UED")) != INDEX_NONE;
			const UBOOL bDependency = Selection.Dependencies.Find(Source) != NULL;
			const UBOOL bGameNativeScript = Inputs.TargetScripts.GameNative.ContainsItem(Name);
			const UBOOL bNativeScript = bGameNativeScript || Inputs.TargetScripts.EngineNative.ContainsItem(Name);
			const UBOOL bGameContentScript = !bGameNativeScript && Inputs.TargetScripts.Game.ContainsItem(Name);
			const UBOOL bOffPlatformScript = !bNativeScript && !bGameContentScript
				&& IsRecognizedScript(Inputs.AllScripts, Name);
			const UBOOL bScript = bNativeScript || bGameContentScript || bOffPlatformScript;
			const UBOOL bEntry = Name == TEXT("Entry");
			UBOOL bMap = Source.GetExtension() == FURL::DefaultMapExt || bEntry;
			const UBOOL bConfiguredStartup = Inputs.StartupPackages.ContainsItem(Name);
			const UBOOL bStartup = bConfiguredStartup && !bMap && !bScript;
			const UBOOL bNeverCompress = Inputs.NeverCompress.ContainsItem(Name);
			const UBOOL bStandaloneSeekFree = Inputs.SeekFreeAlwaysCook.ContainsItem(Name);
			const UBOOL bSeekFree = bMap || bNativeScript || bStartup || bStandaloneSeekFree;
			if (Pass == (bMap ? 0 : 1) && !bStartup && !bNativeScript)
			{
				continue;
			}

			UBOOL bTokenMap = Selection.TokenMaps.ContainsItem(Source);
			const UBOOL bTokenScript = Selection.TokenScripts.ContainsItem(Source);
			const UBOOL bTokenContent = Selection.TokenContent.ContainsItem(Source);
			const FCookPackageFiles::FState Cooked = Files.GetCookedState(CookerData);
			if (FindObject<UWorld>(NULL, *FString::Printf(TEXT("%s.TheWorld"), *Name)))
			{
				bMap = TRUE;
			}
			if (bEntry)
			{
				bMap = TRUE;
				bTokenMap = bTokenMap || bTokenContent;
			}

			if (bShaderCache || (Selection.bOnlyCookDependencies && !bDependency)
				|| (Options.bSkipCookingMaps && bMap) || (Options.bCookMapsOnly && !bMap)
				|| (!Options.bCookAllMaps && bMap && (!bTokenMap || (Options.bDistributed && !Options.bCookMapsOnly)))
				|| (bAutosave && !bPlayInEditor) || bOffPlatformScript
				|| (Options.bCookUserMod && (bConfiguredStartup || bScript))
				|| (!Options.bDistributed && IsWrongCookLanguage(Name, UObject::GetLanguage())))
			{
				continue;
			}

			const UBOOL bVersionOutdated = Cooked.bExists
				&& CookerData.GetFileCookedVersion(*Destination) < GPackageFileCookedContentVersion;
			if (Cooked.bUpToDate && !bVersionOutdated && (!bMap || !bRecookMaps)
				&& (!bNativeScript || !bRecookNativeScript)
				&& (!bStandaloneSeekFree || !Options.bForceRecookSeekFree) && !bStartup)
			{
				if (!bSeekFree || !Cooked.bExists)
				{
					continue;
				}
				const FFilename SeekFreeFilename = bStandaloneSeekFree ? Files.GetStandaloneSeekFreeFilename() : Destination;
				if (!AreSeekFreeDependenciesNewer(Source, GFileManager->GetFileTimestamp(*SeekFreeFilename)))
				{
					continue;
				}
			}

			if (Source.InStr(*Options.GetCookedDirectory()) != INDEX_NONE)
			{
				continue;
			}

			const FPackageToCook Regular = { Source, Destination, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE };
			if (bMap || bTokenMap)
			{
				TArray<FPackageToCook>& Maps = Selection.bCookSeparateSharedMPResources && Name.StartsWith(TEXT("MP_"))
					? Groups.MultiplayerMaps : Groups.Maps;
				Maps.AddItem({ Source, Destination, TRUE, FALSE, FALSE, FALSE, FALSE, FALSE });
			}
			else if (bNativeScript)
			{
				if (Pass == 0)
				{
					bRecookNativeScript = TRUE;
				}
				else
				{
					Groups.Script.AddItem({ Source, Destination, TRUE, TRUE, FALSE, FALSE, FALSE, bNeverCompress });
				}
			}
			else if (bStartup)
			{
				if (Pass == 0)
				{
					const FFilename Startup = GetCookedStartupFilename(Options, UObject::GetLanguage());
					const DOUBLE StartupTime = GFileManager->GetFileTimestamp(*Startup);
					if (GFileManager->FileSize(*Startup) <= 0 || StartupTime < 0 || StartupTime < Cooked.SourceTime)
					{
						bRecookStartup = TRUE;
					}
					if (!Cooked.bUpToDate || bVersionOutdated)
					{
						Groups.Optional.AddItem(Regular);
					}
				}
				else
				{
					Groups.Startup.AddItem({ Source, Destination, TRUE, TRUE, TRUE, FALSE, FALSE, FALSE });
				}
			}
			else if ((!Options.bCookUserMod && bStandaloneSeekFree)
				|| (Options.bCookUserMod && (bTokenScript || bTokenContent)))
			{
				Groups.StandaloneSeekFree.AddItem({ Source, Destination, TRUE, FALSE, FALSE, TRUE, FALSE, FALSE });
				if (!Cooked.bUpToDate || bVersionOutdated)
				{
					Groups.Optional.AddItem(Regular);
				}
			}
			else if (bTokenContent || bTokenScript || Selection.RequiredPackages.ContainsItem(Name.ToUpper()))
			{
				Groups.Required.AddItem(Regular);
			}
			else
			{
				Groups.Optional.AddItem(Regular);
			}
		}
		if (Groups.Optional.Num() || Groups.Required.Num())
		{
			bRecookStartup = TRUE;
			CookerData.UpdateCookTimestamp();
		}
	}

	return Groups.Order(Inputs, Options.bDistributed, bRecookStartup);
}

#if defined(_WIN32) && !defined(_WIN64)
static_assert(sizeof(FPackageToCook) == 0x30);
static_assert(offsetof(FPackageToCook, bShouldOnlyLoad) == 0x28);
static_assert(offsetof(FPackageToCook, bNeverCompress) == 0x2c);
#endif
}
