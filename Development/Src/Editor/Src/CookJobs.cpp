/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "ShaderCache.h"
#include "UnNet.h"
#include "../Inc/CookJobs.h"
#include "../Inc/PersistentCookerData.h"

namespace UE3::RetailEditor
{
namespace
{
const TCHAR* GetCookPlatformName(EPlatformType Platform)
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

FString GetCookedDirectory(EPlatformType Platform, UBOOL bCookUserMod, const FString& UserModName)
{
	if (!bCookUserMod)
	{
		return FString(TEXT("Cooked")) + GetCookPlatformName(Platform);
	}
	switch (Platform)
	{
	case PLATFORM_Windows: return TEXT("Published\\CookedPC");
	case PLATFORM_PS3: return FString(TEXT("Mods\\PS3\\")) + UserModName;
	default: return TEXT("");
	}
}

FString GetGuidCacheFilename(EPlatformType Platform, UBOOL bCookUserMod, const FString& UserModName)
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

UPackage* LoadCookJobPackage(const TCHAR* PackageName, const TCHAR* Filename, INT JobIndex, INT FileIndex)
{
	UPackage* Outer = UObject::CreatePackage(NULL, *FString::Printf(TEXT("%s_%d_%d"), PackageName, JobIndex, FileIndex));
	return UObject::LoadPackage(Outer, Filename, LOAD_NoWarn);
}

UBOOL FindJobShaderPlatform(const FFilename& Filename, EPlatformType Platform, EShaderPlatform& ShaderPlatform)
{
	if (Platform == PLATFORM_Windows)
	{
		const EShaderPlatform Platforms[] = { SP_PCD3D_SM2, SP_PCD3D_SM3, SP_PCD3D_SM4 };
		for (EShaderPlatform Candidate : Platforms)
		{
			if (Filename == FFilename(GetReferenceShaderCacheFilename(Candidate)).GetCleanFilename())
			{
				ShaderPlatform = Candidate;
				return TRUE;
			}
		}
		return FALSE;
	}
	return Filename == FFilename(GetLocalShaderCacheFilename(ShaderPlatform)).GetCleanFilename();
}
}

void MergeCookJobs(EPlatformType Platform, EShaderPlatform ShaderPlatform, UBOOL bCookUserMod,
	const FString& UserModName, UPersistentCookerData& CookerData, UGuidCache& GuidCache,
	FCookerTextureFileCache& TextureCache)
{
	const FString GameDirectory = appGameDir();
	const FString JobsDirectory = GameDirectory + TEXT("Jobs-") + GetCookPlatformName(Platform);
	const FString CookedDirectory = GetCookedDirectory(Platform, bCookUserMod, UserModName);
	const FString Destination = GameDirectory + CookedDirectory;
	const FString PersistentCookerFilename = bCookUserMod && Platform == PLATFORM_PS3
		? TEXT("GlobalPersistentCookerDataPS3.upk") : TEXT("GlobalPersistentCookerData.upk");
	const FString GuidCacheFilename = GetGuidCacheFilename(Platform, bCookUserMod, UserModName);

	TArray<FString> Jobs;
	GFileManager->FindFiles(Jobs, *(JobsDirectory * TEXT("*.*")), FALSE, TRUE);
	for (INT JobIndex = 0; JobIndex < Jobs.Num(); ++JobIndex)
	{
		const FString JobDirectory = JobsDirectory * Jobs(JobIndex);
		const FString ChildCookedDirectory = JobDirectory * CookedDirectory;
		TArray<FString> Files;
		appFindFilesInDirectory(Files, *JobDirectory, TRUE, TRUE);

		for (INT FileIndex = 0; FileIndex < Files.Num(); ++FileIndex)
		{
			const FFilename Filename(Files(FileIndex));
			const FFilename Leaf(Filename.GetCleanFilename());
			EShaderPlatform CachePlatform = ShaderPlatform;
			if (Leaf == PersistentCookerFilename)
			{
				CookerData.MergeJob(*Filename, ChildCookedDirectory, JobIndex, FileIndex, TextureCache);
			}
			else if (Leaf == GuidCacheFilename)
			{
				if (UPackage* Package = LoadCookJobPackage(TEXT("GuidCache"), *Filename, JobIndex, FileIndex))
				{
					GuidCache.Merge(FindObject<UGuidCache>(Package, TEXT("GuidCache")));
				}
			}
			else if (Filename.GetExtension() == GSys->TextureFileCacheExtension)
			{
				continue;
			}
			else if (FindJobShaderPlatform(Leaf, Platform, CachePlatform))
			{
				UPackage* UniquePackage = UObject::CreatePackage(NULL,
					*FString::Printf(TEXT("ShaderCache_%d_%d"), JobIndex, FileIndex));
				UShaderCache* ParentCache = GetLocalShaderCache(CachePlatform);
				if (UPackage* Package = UObject::LoadPackage(UniquePackage, *Filename, LOAD_NoWarn))
				{
					ParentCache->Merge(FindObject<UShaderCache>(Package, TEXT("CacheObject")));
				}
			}
			else
			{
				const FString Target = Filename.Replace(*ChildCookedDirectory, *Destination, FALSE);
				GFileManager->Copy(*Target, *Filename, FALSE, FALSE, FALSE, NULL);
			}
		}
	}

	CookerData.SaveToDisk();
	GuidCache.SaveToDisk(Platform == PLATFORM_Xbox360 || Platform == PLATFORM_PS3);
	SaveLocalShaderCaches();
}
}
