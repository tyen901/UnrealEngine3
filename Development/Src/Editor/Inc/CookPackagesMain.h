/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#pragma once

#include "CookPackagePlan.h"

class FCookerTextureFileCache;
class UGuidCache;
class UObjectReferencer;
class UPackage;
class UShaderCache;
class UWorld;

namespace UE3::RetailEditor
{
enum class ECookPackageOpen
{
	Skip,
	LoadOnly,
	Cook,
	Failed,
};

enum class ECookPackageWrite
{
	Skipped,
	PayloadsSaved,
	Saved,
	Failed,
};

class FCookPackageAssets;

struct FOpenCookPackage
{
	UPackage* Package = NULL;
	UObjectReferencer* ExportRoot = NULL;
	UWorld* World = NULL;
	UShaderCache* ShaderCache = NULL;
	DWORD InitialPackageFlags = 0;
	INT SourcePackageIndex = INDEX_NONE;
	FFilename SourceFilename;
	FFilename DestinationFilename;
	UBOOL bSeekFree = FALSE;
	UBOOL bNativeScript = FALSE;
	UBOOL bStartup = FALSE;
	UBOOL bStandaloneSeekFree = FALSE;
	UBOOL bStripEverythingButTextures = FALSE;
	UBOOL bFullyCompressed = FALSE;
	UBOOL bNeverCompress = FALSE;
	UBOOL bSeparateMultiplayerMap = FALSE;
};

struct FCookPackagesMain
{
	FCookPackagesMain(const FCookPackagesOptions& Options, FCookPackageSelection& Selection,
		const TArray<FString>& StandardCookTokens, const TCHAR* PlatformEngineConfigFilename,
		UPersistentCookerData& CookerData);

	UBOOL CookStandardPackages(const FCookPackagesOptions& Options, UGuidCache& GuidCache,
		FCookPackageAssets& Assets, UPersistentCookerData& CookerData, FCookerTextureFileCache& TextureCache);

private:
	ECookPackageOpen OpenNextStandardPackage(const FCookPackagesOptions& Options, UGuidCache& GuidCache,
		FCookPackageAssets& Assets, INT& PackageIndex, FOpenCookPackage& Result);
	UBOOL CookMultiplayerSounds(const FCookPackagesOptions& Options, FCookPackageAssets& Assets,
		UPersistentCookerData& CookerData, FCookerTextureFileCache& TextureCache) const;
	void TagPackageExports(const FOpenCookPackage& Work) const;
	void PreparePackageExports(const FCookPackagesOptions& Options, FOpenCookPackage& Work,
		FCookPackageAssets& Assets) const;
	ECookPackageWrite WritePackageExports(const FCookPackagesOptions& Options, const FOpenCookPackage& Work,
		FCookPackageAssets& Assets, UPersistentCookerData& CookerData,
		FCookerTextureFileCache& TextureCache) const;

	ECookPackageWrite WriteLocalizedExports(const FCookPackagesOptions& Options, const FOpenCookPackage& Work,
		FCookPackageAssets& Assets, UPersistentCookerData& CookerData, FCookerTextureFileCache& TextureCache) const;
	ECookPackageWrite WritePreparedPackage(const FCookPackagesOptions& Options, const FOpenCookPackage& Work,
		FCookPackageAssets& Assets, UPersistentCookerData& CookerData, FCookerTextureFileCache& TextureCache) const;

public:
	FCookPackagePlan Plan;
	TArray<FString> MultiplayerSoundCues;
	TArray<FString> MultiplayerSoundObjects;
	TMap<FName, TArray<FName> > PackagesToForceCookPerMap;
	TMap<FName, TArray<FName> > ExtrasToForceCookPerMap;
	UPackage* StartupPackage;
	UObjectReferencer* StartupReferencer;
	UBOOL bSerializeStartupPackagesFromMemory;
	UBOOL bUseTextureFileCache;
	UBOOL bEnableLightMapStreaming;
	UBOOL bCookingPS3UserMod;
	INT FirstPackageToProcess;
};
}
