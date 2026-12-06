/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#pragma once

#include "../../UnrealEd/Inc/CookedBulkDataInfo.h"

class FCookerTextureFileCache;

#pragma pack(push,4)
class UPersistentCookerData : public UObject
{
	DECLARE_CLASS_INTRINSIC(UPersistentCookerData,UObject,0,Editor);

	static UPersistentCookerData* CreateInstance(const TCHAR* Filename, UBOOL bCreateIfNotFoundOnDisk);
	UBOOL SaveToDisk();
	void Serialize(FArchive& Ar) override;

	void SetBulkDataInfo(UObject* Object, const TCHAR* BulkDataName, const FCookedBulkDataInfo& Info);
	const FCookedBulkDataInfo* GetBulkDataInfo(UObject* Object, const TCHAR* BulkDataName) const;
	void GatherCookedBulkDataInfos(UObject* Outer);
	void ClearCookedBulkDataInfos();
	void AddTextureFileCacheWaste(INT Bytes) { TextureFileCacheWaste += Bytes; }
	UBOOL MergeJob(const TCHAR* Filename, const FString& ChildCookedDirectory,
		INT JobIndex, INT FileIndex, FCookerTextureFileCache& TextureCache);
	UBOOL Merge(UPersistentCookerData& Other, FCookerTextureFileCache& TextureCache,
		const FString& OtherCookedDirectory);

	void UpdateCookTimestamp();
	void SetFileTime(const TCHAR* Filename, DOUBLE FileTime);
	DOUBLE GetFileTime(const TCHAR* Filename) const;
	void SetFileCookedVersion(const TCHAR* Filename, INT CookedVersion);
	INT GetFileCookedVersion(const TCHAR* Filename) const;

private:
	TMap<FString,FCookedBulkDataInfo> CookedBulkDataInfoMap;
	TMap<FString,DOUBLE> FilenameToTimeMap;
	TMap<FString,INT> FilenameToCookedVersion;
	QWORD TextureFileCacheWaste;
	FString Filename;
	DOUBLE CookTimestamp;

	friend class UCookPackagesCommandlet;
	friend struct FNativePersistentCookerDataLayout;
};
#pragma pack(pop)
