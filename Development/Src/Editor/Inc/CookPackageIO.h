/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#pragma once

#include "Core.h"

class UGuidCache;
class UPackage;

namespace UE3::RetailEditor
{
struct FCookPackagesOptions;

void CollectCookerGarbage();
UPackage* LoadPackageForCooking(const TCHAR* Filename, const FCookPackagesOptions& Options, UGuidCache& GuidCache);
}
