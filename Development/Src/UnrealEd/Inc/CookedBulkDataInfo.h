/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#pragma once

/**
 * Helper structure containing information needed for separating bulk data from it's archive
 */
struct FCookedBulkDataInfo
{
	/** From last saving or StoreInSeparateFile call: Serialized flags for bulk data									*/
	DWORD	SavedBulkDataFlags;
	/** From last saving or StoreInSeparateFile call: Number of elements in bulk data array								*/
	INT		SavedElementCount;
	/** From last saving or StoreInSeparateFile call: Offset of bulk data into file or INDEX_NONE if no association		*/
	INT		SavedBulkDataOffsetInFile;
	/** From last saving or StoreInSeparateFile call: Size of bulk data on disk or INDEX_NONE if no association			*/
	INT		SavedBulkDataSizeOnDisk;
	/** Name of texture file cache if saved in one.																		*/
	FName	TextureFileCacheName;

	/**
	 * Serialize operator
	 *
	 * @param	Ar		Archive to serialize with
	 * @param	Info	Structure to serialize
	 * @return	Ar after having been used for serialization
	 */
	friend FArchive& operator<<( FArchive& Ar, FCookedBulkDataInfo& Info )
    {
        Ar << Info.SavedBulkDataFlags;
		Ar << Info.SavedElementCount;
		Ar << Info.SavedBulkDataOffsetInFile;
		Ar << Info.SavedBulkDataSizeOnDisk;
		Ar << Info.TextureFileCacheName;
		return Ar;
    }
};
