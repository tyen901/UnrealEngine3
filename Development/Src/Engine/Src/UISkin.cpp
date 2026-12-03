/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "UISkin.h"

UUIStyle* UUISkin::FindStyle(const FGuid& StyleID) const
{
	return StyleLookupTable.FindRef(StyleID);
}

UUIStyle* UUISkin::FindStyle(FName StyleTag) const
{
	return StyleNameMap.FindRef(StyleTag);
}

static_assert(sizeof(UUIDataProvider) == 0x58);
static_assert(sizeof(UUIDataStore) == 0x78);
static_assert(sizeof(TMap<FGuid,UUIStyle*>) == 0x3c);
static_assert(sizeof(TMap<FName,UUIStyle*>) == 0x3c);
static_assert(sizeof(TLookupMap<FString>) == 0x48);
static_assert(sizeof(TMap<FName,FUISkinCursor>) == 0x3c);
static_assert(sizeof(TMap<FName,USoundCue*>) == 0x3c);
static_assert(sizeof(UUISkin) == 0x1d4);
