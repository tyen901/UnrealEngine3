/*=============================================================================
	UnGuidCache.cpp: Cooked package GUID archive.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "UnNet.h"

UGuidCache* UGuidCache::CreateInstance(const TCHAR* Filename)
{
#if defined(UE3_RETAIL_TD)
	const DWORD LoadFlags = LOAD_NoWarn;
#else
	const DWORD LoadFlags = LOAD_NoWarn | LOAD_Quiet;
#endif
	UPackage* Package = LoadPackage(NULL, Filename, LoadFlags);
	UGuidCache* Instance = Package ? FindObject<UGuidCache>(Package, TEXT("GuidCache")) : NULL;
	if (!Instance)
	{
#if !defined(UE3_RETAIL_TD)
		check(GIsCooking);
#endif
		Instance = ConstructObject<UGuidCache>(StaticClass(), CreatePackage(NULL, NULL), TEXT("GuidCache"));
#if !defined(UE3_RETAIL_TD)
		check(Instance);
#endif
	}

	Instance->GetOutermost()->PackageFlags |= PKG_ServerSideOnly;
	Instance->GetOutermost()->PackageFlags &= ~PKG_AllowDownload;
	Instance->Filename = Filename;
	Instance->AddToRoot();
	return Instance;
}

UBOOL UGuidCache::SaveToDisk(UBOOL bShouldByteSwapData)
{
#if !defined(UE3_RETAIL_TD)
	GetOutermost()->PackageFlags |= PKG_Cooked;
#endif
	return SavePackage(GetOutermost(), this, 0, *Filename, GError, NULL, bShouldByteSwapData);
}

void UGuidCache::Serialize(FArchive& Ar)
{
	Super::Serialize(Ar);
	Ar << PackageGuidMap;

#if !defined(UE3_RETAIL_TD)
	if (ParseParam(appCmdLine(), TEXT("dumpguidcache")))
	{
		debugf(TEXT("Guid Cache:"));
		for (TMap<FName, FGuid>::TIterator It(PackageGuidMap); It; ++It)
		{
			debugf(TEXT("%s = %s"), *It.Key().ToString(), *It.Value().String());
		}
	}
#endif
}

void UGuidCache::SetPackageGuid(FName PackageName, const FGuid& Guid)
{
	PackageGuidMap.Set(PackageName, Guid);
}

UBOOL UGuidCache::GetPackageGuid(FName PackageName, FGuid& Guid)
{
	const FGuid* FoundGuid = PackageGuidMap.Find(PackageName);
	if (FoundGuid)
	{
		Guid = *FoundGuid;
	}
	return FoundGuid != NULL;
}

void UGuidCache::Merge(UGuidCache* Other)
{
	for (TMap<FName, FGuid>::TIterator It(Other->PackageGuidMap); It; ++It)
	{
#if !defined(UE3_RETAIL_TD)
		const FGuid* Existing = PackageGuidMap.Find(It.Key());
		if (Existing && *Existing != It.Value() && !It.Key().ToString().StartsWith(TEXT("LocalShaderCache")))
		{
			debugf(TEXT("Mismatched Guid while merging guid caches for package %s, overwriting with Other"), *It.Key().ToString());
		}
#endif
		SetPackageGuid(It.Key(), It.Value());
	}
}

IMPLEMENT_CLASS(UGuidCache);

#if defined(UE3_RETAIL_TD) && defined(UE3_RETAIL_NATIVE_LOOKUP)
static_assert(sizeof(UGuidCache) == 0x84);
static_assert(offsetof(UGuidCache, PackageGuidMap) == 0x3c);
static_assert(offsetof(UGuidCache, Filename) == 0x78);

namespace UE3::RetailEngine
{
UClass* StaticClassGuidCache()
{
	return UGuidCache::StaticClass();
}
}
#endif
