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

struct FUIMouseCursor
{
	FName CursorStyle;
	UUITexture* Cursor;
};

FArchive& operator<<(FArchive& Ar, FUIMouseCursor& Cursor);

class UUISkin : public UUIDataStore
{
public:
	UUIStyle* FindStyle(const FGuid& StyleID) const;
	UUIStyle* FindStyle(FName StyleTag) const;
	void Initialize();
	virtual UBOOL AddStyle(UUIStyle* Style);
	virtual UBOOL RemoveStyle(UUIStyle* Style);
	UBOOL AddCursorResource(FName CursorName, const FUIMouseCursor& Cursor);
#if WITH_EDITOR
	const TMap<FName,FUIMouseCursor>& GetLocalCursorResources() const { return CursorMap; }
	UBOOL RemoveCursorResource(FName CursorName);
	UBOOL RenameCursorResource(FName OldName, FName NewName);
#endif
	void GetAvailableStyles(TArray<UUIStyle*>& OutStyles, UBOOL bIncludeInheritedStyles) const;
	UUITexture* GetCursorResource(FName CursorName) const;
	void GetStyleGroups(TArray<FString>& OutGroups, UBOOL bIncludeInheritedGroups) const;
	INT FindStyleGroupIndex(const FString& GroupName) const;
	FString GetStyleGroupAtIndex(INT Index) const;
	UBOOL IsInheritedGroupName(const FString& GroupName) const;
	UBOOL AddStyleGroupName(const FString& GroupName);
	UBOOL RemoveStyleGroupName(const FString& GroupName);
	UBOOL RenameStyleGroup(const FString& OldName, const FString& NewName);
	void GetSkinSoundCues(TArray<FUISoundCue>& OutSoundCues) const;
	UBOOL GetUISoundCue(FName CueName, USoundCue*& OutSoundCue) const;
	UBOOL RemoveUISoundCue(FName CueName);
	UBOOL AddUISoundCue(FName CueName, USoundCue* SoundToPlay);

	FName GetDataStoreID() const override;
	void Serialize(FArchive& Ar) override;
	void AddReferencedObjects(TArray<UObject*>& Objects) override;
	UBOOL GetNativePropertyValues(TMap<FString,FString>& Values, DWORD ExportFlags=0) const override;

	DECLARE_FUNCTION(execGetStyleGroups);
	DECLARE_FUNCTION(execFindStyleGroupIndex);
	DECLARE_FUNCTION(execGetStyleGroupAtIndex);
	DECLARE_FUNCTION(execRenameStyleGroup);
	DECLARE_FUNCTION(execRemoveStyleGroupName);
	DECLARE_FUNCTION(execAddStyleGroupName);
	DECLARE_FUNCTION(execIsInheritedGroupName);
	DECLARE_FUNCTION(execGetSkinSoundCues);
	DECLARE_FUNCTION(execGetUISoundCue);
	DECLARE_FUNCTION(execRemoveUISoundCue);
	DECLARE_FUNCTION(execAddUISoundCue);
	DECLARE_FUNCTION(execGetCursorResource);
	DECLARE_FUNCTION(execGetAvailableStyles);

	DECLARE_CLASS(UUISkin,UUIDataStore,0,Engine)
	NO_DEFAULT_CONSTRUCTOR(UUISkin)
	static const TCHAR* StaticConfigName() { return TEXT("Engine"); }

protected:
	void RemoveStyleOverride(UUIStyle* Style, UUIStyle* ParentStyle);
	virtual void CollectSkinMaps(TMap<FGuid,UUIStyle*>& OutStylesByID,
		TMap<FName,UUIStyle*>& OutStylesByTag, TMap<FName,USoundCue*>& OutSoundCues,
		TLookupMap<FString>& OutStyleGroups) const;

private:
	void SortStyleMaps();
	void GetSkinHierarchy(TArray<UUISkin*>& OutSkins);
	void UpdateStyleGroupReferences(const FString& OldName, const FString& NewName);

	TArrayNoInit<UUIStyle*> Styles;
	TArrayNoInit<FString> StyleGroups;
	TArrayNoInit<FUISoundCue> SoundCues;
	TMap<FGuid,UUIStyle*> StyleLookupTable;
	TMap<FName,UUIStyle*> StyleNameMap;
	TLookupMap<FString> StyleGroupMap;
	TMap<FName,FUIMouseCursor> CursorMap;
	TMap<FName,USoundCue*> SoundCueMap;
};
