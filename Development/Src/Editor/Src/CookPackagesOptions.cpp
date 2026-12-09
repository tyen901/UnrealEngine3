/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "ScopedPointer.h"
#include "UnConsoleTools.h"
#include "UnConsoleSupportContainer.h"
#include "../Inc/CookPackagesOptions.h"
#include "../Inc/RetailStaticMeshCooker.h"

namespace UE3::RetailEditor
{
namespace
{
UBOOL HasSwitch(const TArray<FString>& Switches, const TCHAR* Switch)
{
	return Switches.FindItemIndex(Switch) != INDEX_NONE;
}

void SelectJobBucket(const TArray<FString>& Packages, INT Bucket, FLOAT PackagesPerBucket, TSet<FString>& Selection)
{
	const FLOAT Start = Bucket * PackagesPerBucket;
	const INT End = static_cast<INT>(Start + PackagesPerBucket);
	for (INT Index = static_cast<INT>(Start); Index < End; ++Index)
	{
		Selection.Add(Packages(Index));
	}
}

void WriteAnsi(FArchive& Writer, const FString& Line)
{
	Writer.Serialize(TCHAR_TO_ANSI(*Line), Line.Len());
}
}

const TCHAR* FCookPackagesOptions::GetPlatformName() const
{
	switch (Platform)
	{
	case PLATFORM_Windows: return TEXT("PC");
	case PLATFORM_Xbox360: return TEXT("Xenon");
	case PLATFORM_PS3: return TEXT("PS3");
	case PLATFORM_Linux: return TEXT("Linux");
	case PLATFORM_MacOSX: return TEXT("MacOSX");
	default: return TEXT("");
	}
}

FString FCookPackagesOptions::GetCookedDirectory() const
{
	if (!bCookUserMod)
	{
		return FString(TEXT("Cooked")) + GetPlatformName();
	}
	switch (Platform)
	{
	case PLATFORM_Windows: return TEXT("Published\\CookedPC");
	case PLATFORM_PS3: return FString(TEXT("Mods\\PS3\\")) + UserModName;
	default: return TEXT("");
	}
}

FString FCookPackagesOptions::GetGuidCacheFilename() const
{
	FString Filename(TEXT("GuidCache"));
	if (bCookUserMod && UserModName.Len())
	{
		Filename += TEXT("_");
		Filename += UserModName;
	}
	return Filename + (Platform == PLATFORM_Windows
		? FString(TEXT(".")) + GSys->Extensions(0)
		: FString(TEXT(".xxx")));
}

const TCHAR* FCookPackagesOptions::GetPersistentCookerFilename() const
{
	return bCookUserMod && Platform == PLATFORM_PS3
		? TEXT("GlobalPersistentCookerDataPS3.upk") : TEXT("GlobalPersistentCookerData.upk");
}

UBOOL FCookPackagesOptions::SelectPlatform(const TCHAR* Params)
{
	FString Name;
	if (!Parse(Params, TEXT("PLATFORM="), Name))
	{
		return FALSE;
	}
	if (Name == TEXT("PC") || Name == TEXT("Win32"))
	{
		Platform = PLATFORM_Windows;
		ShaderPlatform = SP_PCD3D_SM3;
		bNoPackedMipTail = TRUE;
	}
	else if (Name == TEXT("PS3"))
	{
		Platform = PLATFORM_PS3;
		ShaderPlatform = SP_PS3;
		bNoPackedMipTail = TRUE;
	}
	else if (Name == TEXT("Xenon") || Name == TEXT("Xbox360"))
	{
		Platform = PLATFORM_Xbox360;
		ShaderPlatform = SP_XBOXD3D;
		bNoPackedMipTail = FALSE;
	}
	else
	{
		return FALSE;
	}
	return TRUE;
}

UBOOL FCookPackagesOptions::BindConsoleCookers()
{
	if (Platform != PLATFORM_Xbox360 && Platform != PLATFORM_PS3)
	{
		return TRUE;
	}

	FConsoleSupportContainer* Supports = FConsoleSupportContainer::GetConsoleSupportContainer();
	Supports->LoadAllConsoleSupportModules();
	ConsoleSupport = Supports->GetConsoleSupport(GetPlatformName());
	if (!ConsoleSupport)
	{
		warnf(TEXT("Couldn't bind to support DLL for %s."), GetPlatformName());
		return FALSE;
	}

	TextureCooker = ConsoleSupport->GetGlobalTextureCooker();
	SoundCooker = ConsoleSupport->GetGlobalSoundCooker();
	SkeletalMeshCooker = ConsoleSupport->GetGlobalSkeletalMeshCooker();
	StaticMeshCooker = StaticMeshCookerABI::Get(*ConsoleSupport);
	GConsoleShaderPrecompilers[ShaderPlatform] = ConsoleSupport->GetGlobalShaderPrecompiler();
	if (!TextureCooker || !SoundCooker || !SkeletalMeshCooker || !StaticMeshCooker || !GConsoleShaderPrecompilers[ShaderPlatform])
	{
		warnf(TEXT("Couldn't create platform cooker singletons."));
		return FALSE;
	}
	return TRUE;
}

void FCookPackagesOptions::ParseCommandLine(const FString& Params)
{
	appParseCommandLine(*Params, Tokens, Switches);

	bSkipCookingMaps = HasSwitch(Switches, TEXT("SKIPMAPS"));
	bIniFilesOnly = HasSwitch(Switches, TEXT("INISONLY"));
	bSkipSavingMaps = HasSwitch(Switches, TEXT("SKIPSAVINGMAPS"));
	bLocalizedOnly = HasSwitch(Switches, TEXT("LOCALIZEDONLY"));
	bSkipNotRequiredPackages = HasSwitch(Switches, TEXT("SKIPNOTREQUIREDPACKAGES"));
	bCookAllMaps = HasSwitch(Switches, TEXT("COOKALLMAPS"));
	bForceRecookSeekFree = HasSwitch(Switches, TEXT("RECOOKSEEKFREE"));
	bDistributed = HasSwitch(Switches, TEXT("DISTRIBUTED"));
	bMergeJobs = HasSwitch(Switches, TEXT("MERGEJOBS"));
	bCookMapsOnly = HasSwitch(Switches, TEXT("MAPSONLY"));
	bDumpBulkData = HasSwitch(Switches, TEXT("DUMPBULK"));
	// Shipping PC cooks installed add-ons. A developer build publishes the title
	// unless an installed/mod cook was requested (UnContentCookers).
#if SHIPPING_PC_GAME && !DEDICATED_SERVER
	bCookUserMod = TRUE;
#else
	bCookUserMod = HasSwitch(Switches, TEXT("INSTALLED")) || Parse(*Params, TEXT("DLCName="), UserModName);
#endif

	if (bCookUserMod && Platform == PLATFORM_PS3 && !Parse(*Params, TEXT("UserModName="), UserModName))
	{
		UserModName = TEXT("UserMod");
	}
}

UBOOL FCookPackagesOptions::GeneratesJobs() const
{
	return bDistributed && !bCookMapsOnly && !HasSwitch(Switches, TEXT("JOBPACKAGES"))
		&& HasSwitch(Switches, TEXT("GENERATEJOBS"));
}

FCookPackagesOptions::EInitialization FCookPackagesOptions::PrepareOutput(const FString& Params)
{
	FString InventoryPath;
	if (Parse(*Params, TEXT("CookProductPaths="), InventoryPath))
	{
		FString Inventory, Line;
		if (!appLoadFileToString(Inventory, *InventoryPath))
		{
			warnf(NAME_Error, TEXT("Cannot read physical cook inventory: %s"), *InventoryPath);
			return EInitialization::Failed;
		}
		const TCHAR* Cursor = *Inventory;
		while (ParseLine(&Cursor, Line, TRUE))
		{
			if (!Line.Len()) continue;
			const FString Relative = Line.Replace(TEXT("/"), PATH_SEPARATOR);
			const FFilename Filename(Relative);
			const FName Owner(*Filename.GetBaseFilename());
			const FString Wrapped = FString(PATH_SEPARATOR) + Relative + PATH_SEPARATOR;
			if (Relative.StartsWith(PATH_SEPARATOR) || Relative.InStr(TEXT(":")) != INDEX_NONE
				|| Wrapped.InStr(TEXT("\\..\\")) != INDEX_NONE || Wrapped.InStr(TEXT("\\.\\")) != INDEX_NONE
				|| Owner == NAME_None || ProductPaths.Find(Owner))
			{
				warnf(NAME_Error, TEXT("Invalid or duplicate physical cook path: %s"), *Line);
				return EInitialization::Failed;
			}
			ProductPaths.Set(Owner, Relative);
		}
	}

	if (!BindConsoleCookers())
	{
		return EInitialization::Failed;
	}

	GIsCooking = TRUE;
	GIsCookingForDemo = HasSwitch(Switches, TEXT("COOKFORDEMO"));
	GCookingTarget = Platform;

	CookedOutputDirectory = (appGameDir() + GetCookedDirectory()) + PATH_SEPARATOR;
	if (!GFileManager->MakeDirectory(*CookedOutputDirectory, TRUE))
	{
		warnf(TEXT("Couldn't create %s"), *CookedOutputDirectory);
		return EInitialization::Failed;
	}

	if (bDistributed && !bMergeJobs)
	{
		const EInitialization JobResult = PrepareDistributedJob(*Params);
		if (JobResult != EInitialization::Ready)
		{
			return JobResult;
		}
		const FString JobDirectory = (appGameDir() + TEXT("Jobs-") + GetPlatformName()) * JobName;
		CookedOutputDirectory = (JobDirectory * GetCookedDirectory()) + PATH_SEPARATOR;
		if (!GFileManager->MakeDirectory(*CookedOutputDirectory, TRUE))
		{
			warnf(NAME_Error, TEXT("Could not create %s"), *CookedOutputDirectory);
			return EInitialization::Failed;
		}
	}

	return EInitialization::Ready;
}

FCookPackagesOptions::EInitialization FCookPackagesOptions::PrepareDistributedJob(const TCHAR* Params)
{
	INT JobBucket = 0;
	if (!bCookMapsOnly)
	{
		if (HasSwitch(Switches, TEXT("JOBPACKAGES")))
		{
			for (INT TokenIndex = 0; TokenIndex < Tokens.Num(); ++TokenIndex)
			{
				const FString& Token = Tokens(TokenIndex);
				FString Filename;
				if (GPackageFileCache->FindPackageFile(*Token, NULL, Filename))
				{
					SelectedPackages.Add(Token);
				}
			}
		}
		else
		{
			INT NumBuckets = 10;
			Parse(Params, TEXT("NumBuckets="), NumBuckets);
			if (NumBuckets <= 0)
			{
				warnf(NAME_Error, TEXT("NumBuckets must be positive."));
				return EInitialization::Failed;
			}
			TArray<FString> Packages;
			const TArray<FString> PackageFiles = GPackageFileCache->GetPackageFileList();
			for (INT FileIndex = 0; FileIndex < PackageFiles.Num(); ++FileIndex)
			{
				const FFilename Filename(PackageFiles(FileIndex));
				const FString Extension = Filename.GetExtension();
				if (Extension == FURL::DefaultMapExt && Extension != TEXT("u"))
				{
					const FString Name = Filename.GetBaseFilename();
					if (Name != TEXT("Entry"))
					{
						Packages.AddItem(Name);
					}
				}
			}

			const FLOAT PackagesPerBucket = static_cast<FLOAT>(Packages.Num()) / NumBuckets;
			if (HasSwitch(Switches, TEXT("GENERATEJOBS")))
			{
				return WriteJobs(Packages, NumBuckets, PackagesPerBucket)
					? EInitialization::GeneratedJobs : EInitialization::Failed;
			}

			Parse(Params, TEXT("JobBucket="), JobBucket);
			SelectJobBucket(Packages, JobBucket, PackagesPerBucket, SelectedPackages);
		}
	}

	if (!Parse(Params, TEXT("JobName="), JobName))
	{
		JobName = FString::Printf(TEXT("Job_%d"), JobBucket);
	}
	return EInitialization::Ready;
}

UBOOL FCookPackagesOptions::WriteJobs(const TArray<FString>& Packages, INT NumBuckets, FLOAT PackagesPerBucket) const
{
	const FString Filename = CookedOutputDirectory * TEXT("Jobs.xml");
	GFileManager->Delete(*Filename);
	TScopedPointer<FArchive> Writer(GFileManager->CreateFileWriter(*Filename));
	if (!Writer)
	{
		warnf(NAME_Error, TEXT("Couldn't write %s"), *Filename);
		return FALSE;
	}

	WriteAnsi(*Writer, TEXT("<JobDescriptions>\r\n\t<Jobs>\r\n"));
	for (INT Bucket = 0; Bucket < NumBuckets; ++Bucket)
	{
		TSet<FString> BucketPackages;
		SelectJobBucket(Packages, Bucket, PackagesPerBucket, BucketPackages);

		FString Job = FString::Printf(TEXT("\t\t<JobInfo Name=\"Job_%d\" Command=\"Jobs/CookJob\" Parameter=\""), Bucket);
		for (TSet<FString>::TConstIterator It(BucketPackages); It; ++It)
		{
			Job += *It + TEXT(" ");
		}
		Job += TEXT("\" />\r\n");
		WriteAnsi(*Writer, Job);
	}
	WriteAnsi(*Writer, TEXT("\t</Jobs>\r\n</JobDescriptions>\r\n"));
	if (!Writer->Close())
	{
		warnf(NAME_Error, TEXT("Couldn't finish writing %s"), *Filename);
		return FALSE;
	}
	return TRUE;
}

UBOOL FCookPackagesOptions::IsSelectedPackage(const FFilename& Filename) const
{
	return !SelectedPackages.Num() || SelectedPackages.Contains(Filename.GetBaseFilename());
}
}
