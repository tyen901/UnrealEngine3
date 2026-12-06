/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#pragma once

#include "Core.h"

class FCookerTextureFileCache
{
public:
	FCookerTextureFileCache(const FString& InCookedDirectory, UBOOL bInByteSwap);
	~FCookerTextureFileCache();

	FArchive* GetArchive(const FName& CacheName);
	UBOOL Flush();
	UBOOL Close();

	static FString GetFilename(const FString& CookedDirectory, const FName& CacheName);

private:
	FCookerTextureFileCache(const FCookerTextureFileCache&) = delete;
	FCookerTextureFileCache& operator=(const FCookerTextureFileCache&) = delete;

	FString CookedDirectory;
	UBOOL bByteSwap;
	UBOOL bFailed = FALSE;
	TMap<FName, FArchive*> Writers;
};
