/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "ShaderCache.h"
#include "UnNet.h"
#include "../Inc/CookJobs.h"
#include "../Inc/CookerTextureFileCache.h"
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

UBOOL MergeCookJobs(const FCookPackagesOptions& Options, UPersistentCookerData& CookerData, UGuidCache& GuidCache,
	FCookerTextureFileCache& TextureCache)
{
	const FString GameDirectory = appGameDir();
	const FString JobsDirectory = GameDirectory + TEXT("Jobs-") + Options.GetPlatformName();
	const FString CookedDirectory = Options.GetCookedDirectory();
	const FString& Destination = Options.CookedOutputDirectory;
	const FString PersistentCookerFilename = Options.GetPersistentCookerFilename();
	const FString GuidCacheFilename = Options.GetGuidCacheFilename();

	TArray<FString> Jobs;
	GFileManager->FindFiles(Jobs, *(JobsDirectory * TEXT("*.*")), FALSE, TRUE);
	if (!Jobs.Num())
	{
		warnf(NAME_Error, TEXT("No cook jobs in %s"), *JobsDirectory);
		return FALSE;
	}
	for (INT JobIndex = 0; JobIndex < Jobs.Num(); ++JobIndex)
	{
		const FString JobDirectory = JobsDirectory * Jobs(JobIndex);
		const FString ChildCookedDirectory = JobDirectory * CookedDirectory;
		TArray<FString> Files;
		appFindFilesInDirectory(Files, *ChildCookedDirectory, TRUE, TRUE);
		if (!Files.Num())
		{
			warnf(NAME_Error, TEXT("No cooked output in %s"), *ChildCookedDirectory);
			return FALSE;
		}

		for (INT FileIndex = 0; FileIndex < Files.Num(); ++FileIndex)
		{
			const FFilename Filename(Files(FileIndex));
			const FFilename Leaf(Filename.GetCleanFilename());
			EShaderPlatform CachePlatform = Options.ShaderPlatform;
			if (Leaf == PersistentCookerFilename)
			{
				if (!CookerData.MergeJob(*Filename, ChildCookedDirectory, JobIndex, FileIndex, TextureCache))
				{
					warnf(NAME_Error, TEXT("Could not merge %s"), *Filename);
					return FALSE;
				}
			}
			else if (Leaf == GuidCacheFilename)
			{
				UPackage* Package = LoadCookJobPackage(TEXT("GuidCache"), *Filename, JobIndex, FileIndex);
				UGuidCache* Child = Package ? FindObject<UGuidCache>(Package, TEXT("GuidCache")) : NULL;
				if (!Child)
				{
					warnf(NAME_Error, TEXT("Missing GuidCache in %s"), *Filename);
					return FALSE;
				}
				GuidCache.Merge(Child);
			}
			else if (Filename.GetExtension() == GSys->TextureFileCacheExtension)
			{
				continue;
			}
			else if (FindJobShaderPlatform(Leaf, Options.Platform, CachePlatform))
			{
				UPackage* Package = LoadCookJobPackage(TEXT("ShaderCache"), *Filename, JobIndex, FileIndex);
				UShaderCache* Child = Package ? FindObject<UShaderCache>(Package, TEXT("CacheObject")) : NULL;
				if (!GetLocalShaderCache(CachePlatform)->Merge(Child))
				{
					warnf(NAME_Error, TEXT("Invalid shader cache in %s"), *Filename);
					return FALSE;
				}
			}
			else
			{
				const FFilename Target(Destination * Filename.Mid(ChildCookedDirectory.Len() + 1));
				if (!GFileManager->MakeDirectory(*Target.GetPath(), TRUE)
					|| GFileManager->Copy(*Target, *Filename) != COPY_OK)
				{
					warnf(NAME_Error, TEXT("Could not copy %s to %s"), *Filename, *Target);
					return FALSE;
				}
			}
		}
	}

	return TextureCache.Flush() && CookerData.SaveToDisk()
		&& GuidCache.SaveToDisk(Options.Platform == PLATFORM_Xbox360 || Options.Platform == PLATFORM_PS3);
}
}
