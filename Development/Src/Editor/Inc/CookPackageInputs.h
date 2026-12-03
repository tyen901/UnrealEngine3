/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#pragma once

#include "Core.h"

class UPersistentCookerData;

namespace UE3::RetailEditor
{
struct FCookPackagesOptions;

struct FCookScriptPackages
{
	explicit FCookScriptPackages(UBOOL bIncludeEditor);

	TArray<FString> EngineNative;
	TArray<FString> GameNative;
	TArray<FString> Game;
};

struct FCookPackageInputs
{
	FCookPackageInputs(const FCookPackagesOptions& Options, const TCHAR* PlatformEngineConfigFilename);

	FCookScriptPackages TargetScripts;
	FCookScriptPackages AllScripts;
	TArray<FString> StartupPackages;
	TArray<FString> SeekFreeAlwaysCook;
	TArray<FString> NeverCompress;
	TArray<FString> SourceFiles;
};

struct FCookPackageFiles
{
	FCookPackageFiles(const FCookPackagesOptions& Options, const FFilename& InSourceFilename);

	FFilename GetStandaloneSeekFreeFilename() const;

	struct FState
	{
		UBOOL bExists;
		UBOOL bUpToDate;
		DOUBLE SourceTime;
	};
	FState GetCookedState(const UPersistentCookerData& CookerData) const;

	FFilename SourceFilename;
	FFilename DestinationFilename;
};

void GetConfiguredCookPackages(TArray<FString>& Names, const TCHAR* SectionName,
	const TCHAR* Key, const TCHAR* PlatformEngineConfigFilename);
FFilename GetCookedStartupFilename(const FCookPackagesOptions& Options, const TCHAR* Language);
}
