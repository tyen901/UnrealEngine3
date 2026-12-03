/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "ShaderCache.h"
#include "UnNet.h"
#include "../Inc/CookJobs.h"
#include "../Inc/CookPackagesOptions.h"
#include "../Inc/PersistentCookerData.h"

namespace UE3::RetailEditor
{
namespace
{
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

void MergeCookJobs(const FCookPackagesOptions& Options, UPersistentCookerData& CookerData, UGuidCache& GuidCache,
	FCookerTextureFileCache& TextureCache)
{
	const FString GameDirectory = appGameDir();
	const FString JobsDirectory = GameDirectory + TEXT("Jobs-") + Options.GetPlatformName();
	const FString CookedDirectory = Options.GetCookedDirectory();
	const FString Destination = GameDirectory + CookedDirectory;
	const FString PersistentCookerFilename = Options.GetPersistentCookerFilename();
	const FString GuidCacheFilename = Options.GetGuidCacheFilename();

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
			EShaderPlatform CachePlatform = Options.ShaderPlatform;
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
			else if (FindJobShaderPlatform(Leaf, Options.Platform, CachePlatform))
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
	GuidCache.SaveToDisk(Options.Platform == PLATFORM_Xbox360 || Options.Platform == PLATFORM_PS3);
	SaveLocalShaderCaches();
}
}
