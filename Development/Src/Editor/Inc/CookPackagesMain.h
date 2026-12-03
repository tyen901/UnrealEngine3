/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#pragma once

#include "CookPackagePlan.h"

class UObjectReferencer;
class UPackage;

namespace UE3::RetailEditor
{
struct FCookPackagesMain
{
	FCookPackagesMain(const FCookPackagesOptions& Options, const FCookPackageSelection& Selection,
		const TCHAR* PlatformEngineConfigFilename, UPersistentCookerData& CookerData);

	FCookPackagePlan Plan;
	TArray<FString> MultiplayerSoundCues;
	TArray<FString> MultiplayerSoundObjects;
	TMap<FName, TArray<FName> > PackagesToForceCookPerMap;
	UPackage* StartupPackage;
	UObjectReferencer* StartupReferencer;
	UBOOL bSerializeStartupPackagesFromMemory;
	UBOOL bCookingPS3UserMod;
	INT FirstPackageToProcess;
};
}
