/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineTextureClasses.h"
#include "ScopedPointer.h"
#include "../Inc/CookerTextureFileCache.h"
#include "../Inc/PersistentCookerData.h"

UPersistentCookerData* UPersistentCookerData::CreateInstance(const TCHAR* Filename, UBOOL bCreateIfNotFoundOnDisk)
{
	static INT BulkDataIndex = 0;
	UPackage* BulkDataPackage = CreatePackage(NULL, *FString::Printf(TEXT("BulkData_%d"), BulkDataIndex++));
	UPackage* Package = LoadPackage(BulkDataPackage, Filename, LOAD_NoWarn);
	UPersistentCookerData* Instance = Package
		? FindObject<UPersistentCookerData>(Package, TEXT("PersistentCookerData"))
		: NULL;
	if (!Instance && bCreateIfNotFoundOnDisk)
	{
		Instance = ConstructObject<UPersistentCookerData>(StaticClass(), CreatePackage(NULL, NULL), TEXT("PersistentCookerData"));
	}
	if (Instance)
	{
		Instance->Filename = Filename;
		Instance->AddToRoot();
	}
	return Instance;
}

UBOOL UPersistentCookerData::SaveToDisk()
{
	return SavePackage(GetOutermost(), this, 0, *Filename);
}

void UPersistentCookerData::Serialize(FArchive& Ar)
{
	Super::Serialize(Ar);
	Ar << CookedBulkDataInfoMap << FilenameToTimeMap << TextureFileCacheWaste << CookTimestamp << FilenameToCookedVersion;
}

void UPersistentCookerData::SetBulkDataInfo(UObject* Object, const TCHAR* BulkDataName, const FCookedBulkDataInfo& Info)
{
	CookedBulkDataInfoMap.Set(Object->GetPathName() + TEXT(".") + BulkDataName, Info);
}

const FCookedBulkDataInfo* UPersistentCookerData::GetBulkDataInfo(UObject* Object, const TCHAR* BulkDataName) const
{
	return CookedBulkDataInfoMap.Find(Object->GetPathName() + TEXT(".") + BulkDataName);
}

void UPersistentCookerData::GatherCookedBulkDataInfos(UObject* Outer)
{
	for (TObjectIterator<UTexture2D> It; It; ++It)
	{
		UTexture2D* Texture = *It;
		if (Texture->IsIn(Outer))
		{
			for (INT MipIndex = 0; MipIndex < Texture->Mips.Num(); ++MipIndex)
			{
				const FTexture2DMipMap& Mip = Texture->Mips(MipIndex);
				if (!Mip.Data.IsStoredInSeparateFile())
				{
					const FCookedBulkDataInfo Info = {
						Mip.Data.GetSavedBulkDataFlags(),
						Mip.Data.GetSavedElementCount(),
						Mip.Data.GetSavedBulkDataOffsetInFile(),
						Mip.Data.GetSavedBulkDataSizeOnDisk(),
						Texture->TextureFileCacheName
					};
					SetBulkDataInfo(Texture, *FString::Printf(TEXT("MipLevel_%i"), MipIndex), Info);
				}
			}
		}
	}
}

void UPersistentCookerData::ClearCookedBulkDataInfos()
{
	CookedBulkDataInfoMap.Empty();
}

UBOOL UPersistentCookerData::MergeJob(const TCHAR* Filename, const FString& ChildCookedDirectory,
	INT JobIndex, INT FileIndex, FCookerTextureFileCache& TextureCache)
{
	UPackage* JobPackage = CreatePackage(NULL, *FString::Printf(TEXT("PersistentCooker_%d_%d"), JobIndex, FileIndex));
	UPackage* Package = LoadPackage(JobPackage, Filename, LOAD_NoWarn);
	UPersistentCookerData* Other = Package ? FindObject<UPersistentCookerData>(Package, TEXT("PersistentCookerData")) : NULL;
	return Other && Merge(*Other, TextureCache, ChildCookedDirectory);
}

UBOOL UPersistentCookerData::Merge(UPersistentCookerData& Other, FCookerTextureFileCache& TextureCache,
	const FString& OtherCookedDirectory)
{
	for (TMap<FString, FCookedBulkDataInfo>::TIterator It(Other.CookedBulkDataInfoMap); It; ++It)
	{
		if (CookedBulkDataInfoMap.Find(It.Key()))
		{
			continue;
		}

		FCookedBulkDataInfo Info = It.Value();
		if (Info.TextureFileCacheName != NAME_None)
		{
			FArchive* Destination = TextureCache.GetArchive(Info.TextureFileCacheName);
			const FString SourceFilename = FCookerTextureFileCache::GetFilename(OtherCookedDirectory, Info.TextureFileCacheName);
			TScopedPointer<FArchive> Source(GFileManager->CreateFileReader(*SourceFilename));
			const INT Offset = Info.SavedBulkDataOffsetInFile;
			const INT Count = Info.SavedBulkDataSizeOnDisk;
			if (!Source || !Destination || Offset < 0 || Count < 0 || Count > MAXINT - (DVD_ECC_BLOCK_SIZE - 1))
			{
				warnf(NAME_Error, TEXT("Invalid texture cache entry %s in %s"), *It.Key(), *SourceFilename);
				return FALSE;
			}
			INT Remaining = Align(Count, DVD_ECC_BLOCK_SIZE);
			if (Offset > Source->TotalSize() - Remaining)
			{
				warnf(NAME_Error, TEXT("Incomplete texture cache entry %s in %s"), *It.Key(), *SourceFilename);
				return FALSE;
			}
			Source->Seek(Offset);
			Info.SavedBulkDataOffsetInFile = Destination->Tell();
			BYTE Block[DVD_ECC_BLOCK_SIZE];
			while (Remaining > 0)
			{
				Source->Serialize(Block, sizeof(Block));
				if (Source->IsError())
				{
					return FALSE;
				}
				Destination->Serialize(Block, sizeof(Block));
				if (Destination->IsError())
				{
					return FALSE;
				}
				Remaining -= sizeof(Block);
			}
		}
		CookedBulkDataInfoMap.Set(It.Key(), Info);
	}

	for (TMap<FString, DOUBLE>::TIterator It(Other.FilenameToTimeMap); It; ++It)
	{
		if (!FilenameToTimeMap.Find(It.Key()))
		{
			FilenameToTimeMap.Set(It.Key(), It.Value());
		}
	}
	for (TMap<FString, INT>::TIterator It(Other.FilenameToCookedVersion); It; ++It)
	{
		if (!FilenameToCookedVersion.Find(It.Key()))
		{
			FilenameToCookedVersion.Set(It.Key(), It.Value());
		}
	}
	TextureFileCacheWaste += Other.TextureFileCacheWaste;
	CookTimestamp = Max(CookTimestamp, Other.CookTimestamp);
	return TRUE;
}

void UPersistentCookerData::UpdateCookTimestamp()
{
	const TCHAR* Filename = TEXT("TimestampCheckFile.chk");
	delete GFileManager->CreateFileWriter(Filename);
	CookTimestamp = GFileManager->GetFileTimestamp(Filename);
	GFileManager->Delete(Filename, FALSE, FALSE);
}

void UPersistentCookerData::SetFileTime(const TCHAR* Filename, DOUBLE FileTime)
{
	FilenameToTimeMap.Set(Filename, FileTime);
}

DOUBLE UPersistentCookerData::GetFileTime(const TCHAR* Filename) const
{
	const DOUBLE* Time = FilenameToTimeMap.Find(Filename);
	return Time ? *Time : GFileManager->GetFileTimestamp(Filename);
}

void UPersistentCookerData::SetFileCookedVersion(const TCHAR* Filename, INT CookedVersion)
{
	FilenameToCookedVersion.Set(Filename, CookedVersion);
}

INT UPersistentCookerData::GetFileCookedVersion(const TCHAR* Filename) const
{
	const INT* Version = FilenameToCookedVersion.Find(Filename);
	return Version ? *Version : 0;
}

IMPLEMENT_CLASS(UPersistentCookerData)
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
#endif
struct FNativePersistentCookerDataLayout
{
	static_assert(sizeof(UPersistentCookerData) == 0x10c);
	static_assert(offsetof(UPersistentCookerData, CookedBulkDataInfoMap) == 0x3c);
	static_assert(offsetof(UPersistentCookerData, FilenameToTimeMap) == 0x78);
	static_assert(offsetof(UPersistentCookerData, FilenameToCookedVersion) == 0xb4);
	static_assert(offsetof(UPersistentCookerData, TextureFileCacheWaste) == 0xf0);
	static_assert(offsetof(UPersistentCookerData, Filename) == 0xf8);
	static_assert(offsetof(UPersistentCookerData, CookTimestamp) == 0x104);
};
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

namespace UE3::RetailEditor
{
UClass* StaticClassPersistentCookerData()
{
	return UPersistentCookerData::StaticClass();
}
}
