/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "UnNet.h"
#include "ScopedPointer.h"
#include "SystemSettings.h"
#include "RetailShaderArchive.h"
#include "ShaderCache.h"
#include "../Inc/CookPackagesOptions.h"
#include "../Inc/CookPackagesMain.h"
#include "../Inc/CookJobs.h"
#include "../Inc/CookPackageAssets.h"
#include "../Inc/CookerTextureFileCache.h"
#include "../Inc/PersistentCookerData.h"

namespace
{
UBOOL GeneratePCConfig()
{
	TArray<FString> Files;
	appFindFilesInDirectory(Files, *appGameConfigDir(), FALSE, TRUE);
	UINT Answer = ART_No;
	for (INT Index = 0; Index < Files.Num(); ++Index)
	{
		const FFilename File(Files(Index));
		const FString Name = File.GetCleanFilename();
		if (File.GetExtension() == TEXT("ini") && Name.StartsWith(PC_DEFAULT_INI_PREFIX))
		{
			TCHAR Generated[MAX_SPRINTF], Source[MAX_SPRINTF];
			appCreateIniNames(Generated, Source, NULL, NULL, *Name.Mid(appStrlen(PC_DEFAULT_INI_PREFIX)),
				PC_DEFAULT_INI_PREFIX, PC_INI_PREFIX);
			appCheckIniForOutdatedness(Generated, Source, FALSE, Answer);
			if (GFileManager->FileSize(Generated) < 0)
			{
				warnf(NAME_Error, TEXT("Failed to generate %s from %s"), Generated, Source);
				return FALSE;
			}
		}
	}
	return TRUE;
}
UBOOL ValidateSourcePackages(const TArray<FString>& Tokens)
{
	for (INT Index = 0; Index < Tokens.Num(); ++Index)
	{
		const FString& Token = Tokens(Index);
		if (Token.InStr(TEXT("=")) != INDEX_NONE)
		{
			continue;
		}
		FString Source;
		if (!GPackageFileCache->FindPackageFile(*Token, NULL, Source))
		{
			warnf(NAME_Error, TEXT("Cook source package not found: %s"), *Token);
			return FALSE;
		}
		TScopedPointer<FArchive> Reader(GFileManager->CreateFileReader(*Source));
		FPackageFileSummary Summary;
		if (Reader)
		{
			*Reader << Summary;
		}
		if (!Reader || Reader->IsError() || (Summary.PackageFlags & PKG_Cooked))
		{
			warnf(NAME_Error, TEXT("Expected an uncooked package: %s"), *Source);
			return FALSE;
		}
	}
	return TRUE;
}

}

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
	using namespace UE3::RetailEditor;

	FCookPackagesOptions Options;
	if (!Options.SelectPlatform(*Params))
	{
		warnf(NAME_Error, TEXT("CookPackages requires a recognized PLATFORM."));
		return 1;
	}
	Options.ParseCommandLine(Params);

	if (Options.Platform != UE3::PLATFORM_Windows)
	{
		warnf(NAME_Error, TEXT("The PC cooker does not target %s."), Options.GetPlatformName());
		return 1;
	}
	switch (Options.PrepareOutput(Params))
	{
	case FCookPackagesOptions::EInitialization::Failed: return 1;
	case FCookPackagesOptions::EInitialization::GeneratedJobs: return 0;
	case FCookPackagesOptions::EInitialization::Ready: break;
	}
	if (!GeneratePCConfig())
	{
		return 1;
	}
	if (Options.bIniFilesOnly)
	{
		return 0;
	}
	if (!Options.bMergeJobs && !Options.bCookUserMod && !ValidateSourcePackages(Options.GetTokens()))
	{
		return 1;
	}
	UPersistentCookerData* ShippingData = NULL;
	if (Options.bCookUserMod && !Options.bMergeJobs)
	{
		const FString Source = (appGameDir() + TEXT("CookedPC")) * Options.GetPersistentCookerFilename();
		ShippingData = UPersistentCookerData::CreateInstance(*Source, FALSE);
		if (!ShippingData)
		{
			warnf(NAME_Error, TEXT("Can't load cooker data: %s"), *Source);
			return 1;
		}
	}
	const FString DataFile = Options.CookedOutputDirectory * Options.GetPersistentCookerFilename();
	UPersistentCookerData* Data = UPersistentCookerData::CreateInstance(*DataFile, ShippingData == NULL);
	if (!Data && ShippingData)
	{
		Data = UPersistentCookerData::CreateInstance(*ShippingData->Filename, FALSE);
		if (Data)
		{
			Data->Filename = DataFile;
		}
	}
	if (!Data)
	{
		if (ShippingData)
		{
			ShippingData->RemoveFromRoot();
		}
		return 1;
	}
	const FString GuidFile = Options.CookedOutputDirectory * Options.GetGuidCacheFilename();
	UGuidCache* GuidCache = UGuidCache::CreateInstance(*GuidFile);

	FCookerTextureFileCache Textures(Options.CookedOutputDirectory, FALSE);
	UBOOL bSucceeded;
	if (Options.bMergeJobs)
	{
		bSucceeded = MergeCookJobs(Options, *Data, *GuidCache, Textures);
	}
	else
	{
		FCookPackageSelection Selection;
		bSucceeded = TRUE;
		if (Options.bCookUserMod)
		{
			bSucceeded = Selection.InitializeUserCook(Options, GEngineIni, *GuidCache);
		}
		else
		{
			Selection.InitializeStandardCook(Options, Options.GetTokens(), GEngineIni);
		}
		if (bSucceeded)
		{
			FCookPackagesMain Cooker(Options, Selection, GEngineIni, *Data);
			FCookPackageAssets Assets(Options, GSystemSettings.TextureLODSettings, GSystemSettings.DetailMode,
				Cooker.bUseTextureFileCache, *Data, Textures, ShippingData, GEngineIni);
			bSucceeded = Cooker.CookPackages(Options, *GuidCache, Assets, *Data, Textures);
		}
	}
	bSucceeded = Textures.Close() && bSucceeded;
	if (bSucceeded && !Options.bMergeJobs)
	{
		bSucceeded = GuidCache->SaveToDisk(FALSE) && Data->SaveToDisk();
	}
	if (bSucceeded && !Options.bCookUserMod)
	{
		for (EShaderPlatform Platform : UE3::RetailShaderArchive::PCProfiles)
		{
			const FFilename Basename(GetReferenceShaderCacheFilename(Platform));
			const FString* Physical = Options.ProductPaths.Find(FName(*Basename.GetBaseFilename()));
			const FString Filename = Options.CookedOutputDirectory * (Physical ? *Physical : FString(Basename));
			if (!SaveCookedReferenceShaderCache(Platform, Filename, Options.bCookAllMaps && !Options.bDistributed && Options.ProductPaths.Num()))
			{
				warnf(NAME_Error, TEXT("Failed to publish %s"), *Filename);
				bSucceeded = FALSE;
				break;
			}
		}
	}
	bSucceeded = SaveLocalShaderCaches() && bSucceeded;
	GuidCache->RemoveFromRoot();
	Data->RemoveFromRoot();
	if (ShippingData)
	{
		ShippingData->RemoveFromRoot();
	}
	return bSucceeded ? 0 : 1;
}

IMPLEMENT_CLASS(UCookPackagesCommandlet)

namespace UE3::RetailEditor
{
UClass* StaticClassCookPackagesCommandlet()
{
	return UCookPackagesCommandlet::StaticClass();
}
}
