/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#pragma once

#include "Core.h"

class UPersistentCookerData;
class UGuidCache;

namespace UE3::RetailEditor
{
struct FCookPackagesOptions;

struct FCookPackageInputs;

struct FCookPackageSelection
{
	UBOOL InitializeUserCook(const FCookPackagesOptions& Options, const TCHAR* EngineConfigFilename,
		UGuidCache& GuidCache);
	void InitializeStandardCook(const FCookPackagesOptions& Options,
		const TArray<FString>& Tokens, const TCHAR* PlatformEngineConfigFilename);

	TMap<FString,INT> Dependencies;
	TArray<FString> TokenMaps;
	TArray<FString> TokenScripts;
	TArray<FString> TokenContent;
	TArray<FString> RequiredPackages;
	UBOOL bOnlyCookDependencies = FALSE;
	UBOOL bCookSeparateSharedMPResources = FALSE;
};

struct FPackageToCook
{
	FFilename SourceFilename;
	FFilename DestinationFilename;
	UBOOL bSeekFree;
	UBOOL bNativeScript;
	UBOOL bStartup;
	UBOOL bStandaloneSeekFree;
	UBOOL bShouldOnlyLoad;
	UBOOL bNeverCompress;
};

struct FCookPackagePlan
{
	TArray<FPackageToCook> Packages;
	INT FirstRequiredPackage = INDEX_NONE;
	INT FirstStartupPackage = INDEX_NONE;
	INT FirstScriptPackage = INDEX_NONE;
	INT FirstGameScriptPackage = INDEX_NONE;
	INT FirstMapPackage = INDEX_NONE;
	INT FirstMultiplayerMapPackage = INDEX_NONE;
};

FCookPackagePlan GeneratePackageList(const FCookPackagesOptions& Options, const FCookPackageInputs& Inputs,
	const FCookPackageSelection& Selection, UPersistentCookerData& CookerData);
}
