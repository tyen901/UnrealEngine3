/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "../Inc/CookerTextureFileCache.h"

FCookerTextureFileCache::FCookerTextureFileCache(const FString& InCookedDirectory, UBOOL bInByteSwap)
	: CookedDirectory(InCookedDirectory)
	, bByteSwap(bInByteSwap)
{
}

FCookerTextureFileCache::~FCookerTextureFileCache()
{
	Close();
}

FString FCookerTextureFileCache::GetFilename(const FString& CookedDirectory, const FName& CacheName)
{
	return CookedDirectory * CacheName.ToString() + TEXT(".") + GSys->TextureFileCacheExtension;
}

FArchive* FCookerTextureFileCache::GetArchive(const FName& CacheName)
{
	FArchive* Writer = Writers.FindRef(CacheName);
	if (!Writer)
	{
		const FString Filename = GetFilename(CookedDirectory, CacheName);
		Writer = GFileManager->CreateFileWriter(*Filename, FILEWRITE_Append);
		if (!Writer)
		{
			appMsgf(AMT_OK, TEXT("Failed to open %s - make sure it's not in use by another program or console"), *Filename);
			return NULL;
		}

		Writer->SetByteSwapping(bByteSwap);
		Writer->Seek(Writer->TotalSize());
		Writers.Set(CacheName, Writer);
	}
	return Writer;
}

void FCookerTextureFileCache::Flush()
{
	for (TMap<FName, FArchive*>::TIterator It(Writers); It; ++It)
	{
		It.Value()->Flush();
	}
}

void FCookerTextureFileCache::Close()
{
	for (TMap<FName, FArchive*>::TIterator It(Writers); It; ++It)
	{
		delete It.Value();
	}
	Writers.Empty();
}
