/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#pragma once

/** Save a content package or a map, optionally retaining a prior linker's table order. */
UBOOL SavePackageHelper(UPackage* Package, FString Filename, EObjectFlags KeepObjectFlags = RF_Standalone, FOutputDevice* ErrorDevice = GWarn, ULinkerLoad* LinkerToConformAgainst = NULL);
