/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#pragma once

#include "Engine.h"
#include "ShaderCompiler.h"

class FConsoleSupport;
class FConsoleSoundCooker;
struct FConsoleTextureCooker;
struct FConsoleSkeletalMeshCooker;
struct FConsoleStaticMeshCooker;

namespace UE3::RetailEditor
{
struct FCookPackagesOptions
{
	enum class EInitialization
	{
		Failed,
		GeneratedJobs,
		Ready,
	};

	UBOOL SelectPlatform(const TCHAR* Params);
	void ParseCommandLine(const FString& Params);
	UBOOL GeneratesJobs() const;
	const TArray<FString>& GetTokens() const { return Tokens; }
	EInitialization PrepareOutput(const FString& Params);
	UBOOL IsSelectedPackage(const FFilename& Filename) const;

	const TCHAR* GetPlatformName() const;
	FString GetCookedDirectory() const;
	FString GetGuidCacheFilename() const;
	const TCHAR* GetPersistentCookerFilename() const;

	EPlatformType Platform = PLATFORM_Unknown;
	EShaderPlatform ShaderPlatform = SP_NumPlatforms;
	FConsoleSupport* ConsoleSupport = NULL;
	FConsoleTextureCooker* TextureCooker = NULL;
	FConsoleSoundCooker* SoundCooker = NULL;
	FConsoleSkeletalMeshCooker* SkeletalMeshCooker = NULL;
	FConsoleStaticMeshCooker* StaticMeshCooker = NULL;
	UBOOL bNoPackedMipTail = FALSE;
	UBOOL bSkipCookingMaps = FALSE;
	UBOOL bIniFilesOnly = FALSE;
	UBOOL bSkipSavingMaps = FALSE;
	UBOOL bLocalizedOnly = FALSE;
	UBOOL bSkipNotRequiredPackages = FALSE;
	UBOOL bCookAllMaps = FALSE;
	UBOOL bForceRecookSeekFree = FALSE;
	UBOOL bDistributed = FALSE;
	UBOOL bMergeJobs = FALSE;
	UBOOL bCookMapsOnly = FALSE;
	UBOOL bDumpBulkData = FALSE;
	UBOOL bCookUserMod = FALSE;
	FString UserModName;
	FString CookedOutputDirectory;
	// Shipped PC package identity to physical path, independent of its editor extension.
	TMap<FName, FString> ProductPaths;
	FString JobName;

private:
	UBOOL BindConsoleCookers();
	EInitialization PrepareDistributedJob(const TCHAR* Params);
	UBOOL WriteJobs(const TArray<FString>& Packages, INT NumBuckets, FLOAT PackagesPerBucket) const;

	TArray<FString> Tokens;
	TArray<FString> Switches;
	TSet<FString> SelectedPackages;
};
}
