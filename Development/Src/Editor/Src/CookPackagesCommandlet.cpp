/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "UnNet.h"
#include "ScopedPointer.h"
#include "SystemSettings.h"
#include "../Inc/CookJobs.h"
#include "../Inc/CookPackageAssets.h"
#include "../Inc/CookPackagesMain.h"
#include "../Inc/CookPackagesOptions.h"
#include "../Inc/CookerTextureFileCache.h"
#include "../Inc/PersistentCookerData.h"

class UCookPackagesCommandlet : public UCommandlet
{
	DECLARE_CLASS_INTRINSIC(UCookPackagesCommandlet,UCommandlet,CLASS_Transient,Editor);

	void StaticConstructor();
	void CreateCustomEngine() override;
	INT Main(const FString& Params) override;
};

void UCookPackagesCommandlet::StaticConstructor()
{
	IsServer = IsClient = IsEditor = ShowErrorCount = TRUE;
	LogToConsole = FALSE;
}

void UCookPackagesCommandlet::CreateCustomEngine()
{
	UE3::RetailEditor::FCookPackagesOptions Options;
	Options.SelectPlatform(appCmdLine());
	GIsCooking = TRUE;
	GCookingTarget = Options.Platform;
	appSetCompatibilityLevel(FCompatibilityLevelInfo(5, 5, 5), FALSE);
}

INT UCookPackagesCommandlet::Main(const FString& Params)
{
	using UE3::RetailEditor::FCookPackagesOptions;

	FCookPackagesOptions Options;
	if (!Options.SelectPlatform(*Params))
	{
		warnf(NAME_Error, TEXT("CookPackages requires a recognized PLATFORM."));
		return 1;
	}
	Options.ParseCommandLine(Params);

	if (Options.Platform != UE3::PLATFORM_Windows)
	{
		warnf(NAME_Error, TEXT("This target cooks PC packages."));
		return 1;
	}
	switch (Options.PrepareOutput(Params))
	{
	case FCookPackagesOptions::EInitialization::Failed: return 1;
	case FCookPackagesOptions::EInitialization::GeneratedJobs: return 0;
	case FCookPackagesOptions::EInitialization::Ready: break;
	}

	using namespace UE3::RetailEditor;
	const FString Dest = Options.CookedOutputDirectory * Options.GetPersistentCookerFilename();
	const FString GuidFilename = Options.CookedOutputDirectory * Options.GetGuidCacheFilename();
	UGuidCache* Guids = UGuidCache::CreateInstance(*GuidFilename);
	if (!Guids)
		return 1;
	FCookerTextureFileCache Textures(Options.CookedOutputDirectory, FALSE);

	UPersistentCookerData* Shipping = NULL;
	if (Options.bCookUserMod)
	{
		const FString ShippingFile = appGameDir() * TEXT("CookedPC") * Options.GetPersistentCookerFilename();
		Shipping = UPersistentCookerData::CreateInstance(*ShippingFile, FALSE);
		if (!Shipping)
		{
			warnf(NAME_Error, TEXT("Could not load shipping cooker data: %s"), *ShippingFile);
			return 1;
		}
	}
	UPersistentCookerData* Data = UPersistentCookerData::CreateInstance(*Dest, FALSE);
	if (!Data && Shipping)
	{
		Data = UPersistentCookerData::CreateInstance(
			*(appGameDir() * TEXT("CookedPC") * Options.GetPersistentCookerFilename()), FALSE);
		if (!Data)
			return 1;
		Data->Filename = Dest;
	}
	if (!Data)
		Data = UPersistentCookerData::CreateInstance(*Dest, TRUE);
	if (!Data)
		return 1;
	if (Options.bMergeJobs)
	{
		MergeCookJobs(Options, *Data, *Guids, Textures);
		return 0;
	}
	if (Options.bIniFilesOnly)
	{
		warnf(NAME_Error, TEXT("INI-only cooking is not available in the PC package target."));
		return 1;
	}

	const TArray<FString>& Tokens = Options.GetPackageTokens();
	for (INT Index = 0; Index < Tokens.Num(); ++Index)
	{
		if (Tokens(Index).InStr(TEXT("=")) != INDEX_NONE) continue;
		FString Source;
		if (!GPackageFileCache->FindPackageFile(*Tokens(Index), NULL, Source))
		{
			warnf(NAME_Error, TEXT("Cook source package not found: %s"), *Tokens(Index));
			return 1;
		}
		TScopedPointer<FArchive> Reader(GFileManager->CreateFileReader(*Source));
		FPackageFileSummary Summary;
		if (Reader) *Reader << Summary;
		if (!Reader || Reader->IsError() || (Summary.PackageFlags & PKG_Cooked))
		{
			warnf(NAME_Error, TEXT("Expected an uncooked package: %s"), *Source);
			return 1;
		}
	}
	FCookPackageSelection Selection;
	if (Options.bCookUserMod && !Selection.InitializeUserCook(Options, *Guids))
		return 1;
	FCookPackagesMain Cook(Options, Selection, Options.GetPackageTokens(), GEngineIni, *Data);
	FCookPackageAssets Assets(Options, GSystemSettings.TextureLODSettings, GSystemSettings.DetailMode,
		Cook.bUseTextureFileCache, *Data, Textures, Shipping, GEngineIni);
	if (!Cook.CookPackages(Options, *Guids, Assets, *Data, Textures))
		return 1;
	Textures.Close();
	Guids->SaveToDisk(FALSE);
	Data->SaveToDisk();
	return 0;
}

IMPLEMENT_CLASS(UCookPackagesCommandlet)

namespace UE3::RetailEditor
{
UClass* StaticClassCookPackagesCommandlet()
{
	return UCookPackagesCommandlet::StaticClass();
}
}
