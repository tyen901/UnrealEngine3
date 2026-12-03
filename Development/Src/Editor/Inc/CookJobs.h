/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#pragma once

#include "Engine.h"
#include "ShaderCompiler.h"

class FCookerTextureFileCache;
class UGuidCache;
class UPersistentCookerData;

namespace UE3::RetailEditor
{
void MergeCookJobs(EPlatformType Platform, EShaderPlatform ShaderPlatform, UBOOL bCookUserMod,
	const FString& UserModName, UPersistentCookerData& CookerData, UGuidCache& GuidCache,
	FCookerTextureFileCache& TextureCache);
}
