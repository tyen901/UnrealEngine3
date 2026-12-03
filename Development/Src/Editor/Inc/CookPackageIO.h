/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#pragma once

#include "Core.h"

class UGuidCache;
class ULinkerLoad;
class UPackage;

namespace UE3::RetailEditor
{
struct FCookPackagesOptions;

struct FCookerConformSource
{
	ULinkerLoad* Linker = NULL;
	UBOOL bAbort = FALSE;
};

void CollectCookerGarbage();
FCookerConformSource LoadCookerConformSource(const FFilename& DestinationFilename, UObject* SaveRoot);
UPackage* LoadPackageForCooking(const TCHAR* Filename, const FCookPackagesOptions& Options, UGuidCache& GuidCache);
}
