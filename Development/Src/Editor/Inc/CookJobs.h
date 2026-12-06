/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#pragma once

class FCookerTextureFileCache;
class UGuidCache;
class UPersistentCookerData;

namespace UE3::RetailEditor
{
struct FCookPackagesOptions;

UBOOL MergeCookJobs(const FCookPackagesOptions& Options, UPersistentCookerData& CookerData, UGuidCache& GuidCache,
	FCookerTextureFileCache& TextureCache);
}
