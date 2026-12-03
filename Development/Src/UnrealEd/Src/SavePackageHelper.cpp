/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "../Inc/SavePackageHelper.h"

UBOOL SavePackageHelper(UPackage* Package, FString Filename, EObjectFlags KeepObjectFlags, FOutputDevice* ErrorDevice, ULinkerLoad* LinkerToConformAgainst)
{
	UWorld* World = FindObject<UWorld>(Package, TEXT("TheWorld"));
	return UObject::SavePackage(Package, World, World ? 0 : KeepObjectFlags, *Filename, ErrorDevice, LinkerToConformAgainst);
}
