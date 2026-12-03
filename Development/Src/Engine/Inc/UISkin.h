/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#pragma once

#include "EngineUserInterfaceClasses.h"
#include "EngineUIPrivateClasses.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UUIStyle;
class UUITexture;

struct FUISoundCue
{
	FName SoundName;
	USoundCue* SoundToPlay;
};

struct FUISkinCursor
{
	FName CursorStyle;
	UUITexture* Cursor;
};

class UUISkin : public UUIDataStore
{
public:
	UUIStyle* FindStyle(const FGuid& StyleID) const;
	UUIStyle* FindStyle(FName StyleTag) const;
	void Initialize();
	void GetAvailableStyles(TArray<UUIStyle*>& OutStyles, UBOOL bIncludeInheritedStyles) const;
	UUITexture* GetCursorResource(FName CursorName) const;

	DECLARE_CLASS(UUISkin,UUIDataStore,CLASS_HasInstancedProps,Engine)
	NO_DEFAULT_CONSTRUCTOR(UUISkin)
	static const TCHAR* StaticConfigName() { return TEXT("Engine"); }

protected:
	virtual void CollectSkinMaps(TMap<FGuid,UUIStyle*>& OutStylesByID,
		TMap<FName,UUIStyle*>& OutStylesByTag, TMap<FName,USoundCue*>& OutSoundCues,
		TLookupMap<FString>& OutStyleGroups) const;

private:
	TArrayNoInit<UUIStyle*> Styles;
	TArrayNoInit<FString> StyleGroups;
	TArrayNoInit<FUISoundCue> SoundCues;
	TMap<FGuid,UUIStyle*> StyleLookupTable;
	TMap<FName,UUIStyle*> StyleNameMap;
	TLookupMap<FString> StyleGroupMap;
	TMap<FName,FUISkinCursor> CursorMap;
	TMap<FName,USoundCue*> SoundCueMap;
};
