/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "UnCoreNative.h"
#include "UISkin.h"
#include "UIStyle.h"
#include "UITexture.h"

namespace UE3::RetailEngine
{
UClass* StaticClassUIState_Enabled();
const TArray<FName>& GetUISoundCueNames(const UUIInteraction& Controller);
}

namespace
{
struct FCompareStyleDisplayNames
{
	static INT Compare(UUIStyle* A, UUIStyle* B)
	{
		return appStricmp(*A->GetDisplayName(), *B->GetDisplayName());
	}
};
}

UUIStyle* UUISkin::FindStyle(const FGuid& StyleID) const
{
	return StyleLookupTable.FindRef(StyleID);
}

UUIStyle* UUISkin::FindStyle(FName StyleTag) const
{
	return StyleNameMap.FindRef(StyleTag);
}

void UUISkin::CollectSkinMaps(TMap<FGuid,UUIStyle*>& OutStylesByID,
	TMap<FName,UUIStyle*>& OutStylesByTag, TMap<FName,USoundCue*>& OutSoundCues,
	TLookupMap<FString>& OutStyleGroups) const
{
	if (const UUISkin* Parent = Cast<UUISkin>(GetArchetype()))
	{
		Parent->CollectSkinMaps(OutStylesByID, OutStylesByTag, OutSoundCues, OutStyleGroups);
	}

	for (INT Index = 0; Index < Styles.Num(); ++Index)
	{
		UUIStyle* Style = Styles(Index);
		OutStylesByID.Set(Style->StyleID, Style);
		OutStylesByTag.Set(Style->StyleTag, Style);
	}
	for (INT Index = 0; Index < SoundCues.Num(); ++Index)
	{
		const FUISoundCue& Cue = SoundCues(Index);
		if (Cue.SoundName != NAME_None)
		{
			OutSoundCues.Set(Cue.SoundName, Cue.SoundToPlay);
		}
	}
	for (INT Index = 0; Index < StyleGroups.Num(); ++Index)
	{
		OutStyleGroups.AddItem(StyleGroups(Index));
	}
}

void UUISkin::Initialize()
{
	if (UUISkin* Parent = Cast<UUISkin>(GetArchetype()))
	{
		if (!Parent->HasAnyFlags(RF_ClassDefaultObject))
		{
			Parent->Initialize();
			const TArray<FString>& Groups = Parent->StyleGroupMap.GetUniqueElements();
			for (INT Index = 0; Index < Groups.Num(); ++Index)
			{
				StyleGroups.RemoveItem(Groups(Index));
			}
		}
	}

	StyleLookupTable.Empty();
	StyleNameMap.Empty();
	SoundCueMap.Empty();
	StyleGroupMap.Empty();
	CollectSkinMaps(StyleLookupTable, StyleNameMap, SoundCueMap, StyleGroupMap);
	SortStyleMaps();

	for (TMap<FName,FUIMouseCursor>::TConstIterator It(CursorMap); It; ++It)
	{
		const FUIMouseCursor& Cursor = It.Value();
		if (Cursor.Cursor)
		{
			if (UUIStyle* Style = FindStyle(Cursor.CursorStyle))
			{
				UUIStyle_Data* Data = Style->GetStyleForStateByClass(UE3::RetailEngine::StaticClassUIState_Enabled());
				Cursor.Cursor->SetImageStyle(Cast<UUIStyle_Image>(Data));
			}
		}
	}
	for (INT Index = 0; Index < Styles.Num(); ++Index)
	{
		Styles(Index)->ResolveExternalReferences(this);
	}
}

void UUISkin::SortStyleMaps()
{
	StyleLookupTable.ValueSort<FCompareStyleDisplayNames>();
	StyleNameMap.ValueSort<FCompareStyleDisplayNames>();
}

UBOOL UUISkin::AddStyle(UUIStyle* Style)
{
	if (Styles.FindItemIndex(Style) != INDEX_NONE || !Style->StyleID.IsValid())
	{
		return FALSE;
	}

	Modify(TRUE);
	Styles.AddItem(Style);
	StyleLookupTable.Set(Style->StyleID, Style);
	StyleNameMap.Set(Style->StyleTag, Style);
	SortStyleMaps();
	return TRUE;
}

void UUISkin::RemoveStyleOverride(UUIStyle* Style, UUIStyle* ParentStyle)
{
	Styles.RemoveItem(Style);
	StyleLookupTable.Remove(Style->StyleID);
	StyleNameMap.Remove(Style->StyleTag);
	if (ParentStyle)
	{
		StyleLookupTable.Set(ParentStyle->StyleID, ParentStyle);
		StyleNameMap.Set(ParentStyle->StyleTag, ParentStyle);
	}
}

UBOOL UUISkin::RemoveStyle(UUIStyle* Style)
{
	if (!Style || Style->GetOuter() != this)
	{
		return FALSE;
	}

	static const FName DefaultImageStyle(TEXT("DefaultImageStyle"));
	static const FName DefaultTextStyle(TEXT("DefaultTextStyle"));
	static const FName DefaultComboStyle(TEXT("DefaultComboStyle"));
	const FName Tag = Style->StyleTag;
	const UUISkin* Parent = Cast<UUISkin>(GetArchetype());
	if (!Parent || Tag == DefaultImageStyle || Tag == DefaultTextStyle || Tag == DefaultComboStyle)
	{
		return FALSE;
	}

	Modify(FALSE);
	RemoveStyleOverride(Style, Parent->FindStyle(Tag));
	SortStyleMaps();
	return TRUE;
}

UBOOL UUISkin::AddCursorResource(FName CursorName, const FUIMouseCursor& Cursor)
{
	if (CursorName == NAME_None || !Cursor.Cursor || Cursor.CursorStyle == NAME_None)
	{
		return FALSE;
	}

	UUIStyle* StyleByTag = FindStyle(Cursor.CursorStyle);
	if (!StyleByTag || !StyleByTag->StyleID.IsValid())
	{
		return FALSE;
	}

	if (!Cursor.Cursor->HasValidStyleData())
	{
		UUIStyle* Style = FindStyle(StyleByTag->StyleID);
		UUIStyle_Data* Data = Style->GetStyleForStateByClass(UE3::RetailEngine::StaticClassUIState_Enabled());
		Cursor.Cursor->SetImageStyle(Cast<UUIStyle_Image>(Data));
	}

	Modify(TRUE);
	Cursor.Cursor->SetFlags(RF_Public|RF_Transactional);
	CursorMap.Set(CursorName, Cursor);
	return TRUE;
}

#if WITH_EDITOR
UBOOL UUISkin::RemoveCursorResource(FName CursorName)
{
	if (!CursorMap.Find(CursorName))
		return FALSE;
	Modify(TRUE);
	return CursorMap.Remove(CursorName) != 0;
}

UBOOL UUISkin::RenameCursorResource(FName OldName, FName NewName)
{
	const FUIMouseCursor* Found = CursorMap.Find(OldName);
	if (!Found || NewName == NAME_None || CursorMap.Find(NewName))
		return FALSE;
	const FUIMouseCursor Cursor = *Found;
	Modify(TRUE);
	CursorMap.Remove(OldName);
	CursorMap.Set(NewName, Cursor);
	return TRUE;
}
#endif

void UUISkin::GetAvailableStyles(TArray<UUIStyle*>& OutStyles, UBOOL bIncludeInheritedStyles) const
{
	OutStyles.Empty();
	for (TMap<FGuid,UUIStyle*>::TConstIterator It(StyleLookupTable); It; ++It)
	{
		if (bIncludeInheritedStyles || It.Value()->GetOuter() == this)
		{
			OutStyles.AddItem(It.Value());
		}
	}
}

UUITexture* UUISkin::GetCursorResource(FName CursorName) const
{
	if (CursorName != NAME_None)
	{
		if (const FUIMouseCursor* Cursor = CursorMap.Find(CursorName))
		{
			return Cursor->Cursor;
		}
		if (const UUISkin* Parent = Cast<UUISkin>(GetArchetype()))
		{
			if (!Parent->HasAnyFlags(RF_ClassDefaultObject))
			{
				return Parent->GetCursorResource(CursorName);
			}
		}
	}
	return NULL;
}

static_assert(sizeof(UUIDataProvider) == 0x58);
static_assert(sizeof(UUIDataStore) == 0x78);
static_assert(sizeof(TMap<FGuid,UUIStyle*>) == 0x3c);
static_assert(sizeof(TMap<FName,UUIStyle*>) == 0x3c);
static_assert(sizeof(TLookupMap<FString>) == 0x48);
static_assert(sizeof(TMap<FName,FUIMouseCursor>) == 0x3c);
static_assert(sizeof(TMap<FName,USoundCue*>) == 0x3c);
static_assert(sizeof(UUISkin) == 0x1d4);

void UUISkin::GetSkinHierarchy(TArray<UUISkin*>& OutSkins)
{
	OutSkins.AddItem(this);
	for (TObjectIterator<UUISkin> It; It; ++It)
	{
		UUISkin* Skin = *It;
		if (!Skin->HasAnyFlags(RF_ClassDefaultObject) && !Skin->IsIn(GetTransientPackage())
			&& Skin->IsBasedOnArchetype(this))
		{
			OutSkins.AddItem(Skin);
		}
	}
}

void UUISkin::UpdateStyleGroupReferences(const FString& OldName, const FString& NewName)
{
	for (INT Index = 0; Index < Styles.Num(); ++Index)
	{
		UUIStyle* Style = Styles(Index);
		if (Style && Style->StyleGroupName == OldName)
		{
			Style->Modify(FALSE);
			Style->StyleGroupName = NewName;
		}
	}
}

void UUISkin::GetStyleGroups(TArray<FString>& OutGroups, UBOOL bIncludeInheritedGroups) const
{
	OutGroups = bIncludeInheritedGroups ? StyleGroupMap.GetUniqueElements() : StyleGroups;
}

INT UUISkin::FindStyleGroupIndex(const FString& GroupName) const
{
	if (GroupName.Len() != 0)
	{
		if (const INT* Index = StyleGroupMap.Find(GroupName))
		{
			return *Index;
		}
	}
	return INDEX_NONE;
}

FString UUISkin::GetStyleGroupAtIndex(INT Index) const
{
	const TArray<FString>& Groups = StyleGroupMap.GetUniqueElements();
	return Groups.IsValidIndex(Index) ? Groups(Index) : FString();
}

UBOOL UUISkin::IsInheritedGroupName(const FString& GroupName) const
{
	return FindStyleGroupIndex(GroupName) != INDEX_NONE && StyleGroups.FindItemIndex(GroupName) == INDEX_NONE;
}

UBOOL UUISkin::AddStyleGroupName(const FString& GroupName)
{
	if (GroupName.Len() == 0 || FindStyleGroupIndex(GroupName) != INDEX_NONE)
	{
		return FALSE;
	}

	Modify(FALSE);
	StyleGroups.AddItem(GroupName);
	TArray<UUISkin*> Skins;
	GetSkinHierarchy(Skins);
	for (INT Index = 0; Index < Skins.Num(); ++Index)
	{
		UUISkin* Skin = Skins(Index);
		if (Skin != this)
		{
			Skin->StyleGroups.RemoveItem(GroupName);
		}
		Skin->StyleGroupMap.AddItem(GroupName);
	}
	return TRUE;
}

UBOOL UUISkin::RemoveStyleGroupName(const FString& GroupName)
{
	const INT LocalIndex = GroupName.Len() != 0 ? StyleGroups.FindItemIndex(GroupName) : INDEX_NONE;
	if (LocalIndex == INDEX_NONE)
	{
		return FALSE;
	}

	Modify(FALSE);
	StyleGroups.Remove(LocalIndex);
	TArray<UUISkin*> Skins;
	GetSkinHierarchy(Skins);
	for (INT Index = 0; Index < Skins.Num(); ++Index)
	{
		UUISkin* Skin = Skins(Index);
		Skin->StyleGroups.RemoveItem(GroupName);
		Skin->StyleGroupMap.RemoveItem(GroupName);
		Skin->UpdateStyleGroupReferences(GroupName, FString());
	}
	return TRUE;
}

UBOOL UUISkin::RenameStyleGroup(const FString& OldName, const FString& NewName)
{
	const INT LocalIndex = OldName.Len() != 0 && NewName.Len() != 0
		? StyleGroups.FindItemIndex(OldName) : INDEX_NONE;
	if (LocalIndex == INDEX_NONE)
	{
		return FALSE;
	}

	Modify(FALSE);
	StyleGroups(LocalIndex) = NewName;
	const INT GroupIndex = StyleGroupMap.FindRef(OldName);
	// Keep the lookup key until the next skin initialization.
	*StyleGroupMap.GetItem(GroupIndex) = NewName;
	TArray<UUISkin*> Skins;
	GetSkinHierarchy(Skins);
	for (INT Index = 0; Index < Skins.Num(); ++Index)
	{
		UUISkin* Skin = Skins(Index);
		if (const INT* InheritedIndex = Skin->StyleGroupMap.Find(OldName))
		{
			*Skin->StyleGroupMap.GetItem(*InheritedIndex) = NewName;
		}
		Skin->UpdateStyleGroupReferences(OldName, NewName);
	}
	return TRUE;
}

void UUISkin::GetSkinSoundCues(TArray<FUISoundCue>& OutSoundCues) const
{
	OutSoundCues = SoundCues;
}

UBOOL UUISkin::GetUISoundCue(FName CueName, USoundCue*& OutSoundCue) const
{
	if (CueName != NAME_None)
	{
		if (USoundCue* const* Found = SoundCueMap.Find(CueName))
		{
			OutSoundCue = *Found;
			return TRUE;
		}
	}
	return FALSE;
}

UBOOL UUISkin::RemoveUISoundCue(FName CueName)
{
	if (CueName == NAME_None)
	{
		return FALSE;
	}

	UBOOL bRemoved = FALSE;
	for (INT Index = 0; Index < SoundCues.Num(); ++Index)
	{
		if (SoundCues(Index).SoundName == CueName)
		{
			SoundCues.Remove(Index);
			bRemoved = TRUE;
			break;
		}
	}
	SoundCueMap.Remove(CueName);
	return bRemoved;
}

FArchive& operator<<(FArchive& Ar, FUIMouseCursor& Cursor)
{
	return Ar << Cursor.CursorStyle << Cursor.Cursor;
}

void UUISkin::Serialize(FArchive& Ar)
{
	Super::Serialize(Ar);
	if (Ar.IsTransacting())
	{
		Ar << StyleLookupTable << StyleNameMap << StyleGroupMap;
	}
	Ar << CursorMap;
	if (Ar.IsTransacting())
	{
		Ar << SoundCueMap;
	}
}

void UUISkin::AddReferencedObjects(TArray<UObject*>& Objects)
{
	Super::AddReferencedObjects(Objects);
	for (TMap<FName,FUIMouseCursor>::TConstIterator It(CursorMap); It; ++It)
	{
		AddReferencedObject(Objects, It.Value().Cursor);
	}
}

UBOOL UUISkin::GetNativePropertyValues(TMap<FString,FString>& Values, DWORD ExportFlags) const
{
	TMap<FString,FString> CursorValues;
	INT LongestName = 0;
	for (TMap<FName,FUIMouseCursor>::TConstIterator It(CursorMap); It; ++It)
	{
		const FUIMouseCursor& Cursor = It.Value();
		const FString CursorName = It.Key().ToString();
		const FString CursorPath = Cursor.Cursor
			? FString::Printf(TEXT("%s'%s'"), *Cursor.Cursor->GetClass()->GetName(), *Cursor.Cursor->GetPathName())
			: FString(TEXT("NULL"));
		LongestName = Max(LongestName, CursorName.Len());
		CursorValues.Set(CursorName, FString::Printf(TEXT("(CursorStyle=%s,Cursor=%s)"),
			*Cursor.CursorStyle.ToString(), *CursorPath));
	}
	INT Index = 0;
	for (TMap<FString,FString>::TConstIterator It(CursorValues); It; ++It)
	{
		Values.Set(FString::Printf(TEXT("CursorMap[%i]"), Index++),
			FString::Printf(TEXT("%s => %s"), *It.Key().RightPad(LongestName), *It.Value()));
	}
	return Index != 0;
}

UBOOL UUISkin::AddUISoundCue(FName CueName, USoundCue* SoundToPlay)
{
	if (CueName == NAME_None)
	{
		return FALSE;
	}

	const UUIInteraction* Controller = GetCurrentUIController();
	if (!Controller)
	{
		Controller = GetDefaultUIController();
	}
	if (!Controller || !UE3::RetailEngine::GetUISoundCueNames(*Controller).ContainsItem(CueName))
	{
		return FALSE;
	}

	Modify(FALSE);
	for (INT Index = 0; Index < SoundCues.Num(); ++Index)
	{
		if (SoundCues(Index).SoundName == CueName)
		{
			SoundCues(Index).SoundToPlay = SoundToPlay;
			SoundCueMap.Set(CueName, SoundToPlay);
			return TRUE;
		}
	}
	SoundCues.AddItem(FUISoundCue{CueName, SoundToPlay});
	SoundCueMap.Set(CueName, SoundToPlay);
	return TRUE;
}

FName UUISkin::GetDataStoreID() const
{
	return FName(TEXT("Styles"), FNAME_Add);
}

DECLARE_FUNCTION(UUISkin::execGetStyleGroups)
{
	P_GET_TARRAY_REF(FString,OutGroups);
	P_GET_UBOOL_OPTX(bIncludeInheritedGroups,TRUE);
	P_FINISH;
	GetStyleGroups(OutGroups, bIncludeInheritedGroups);
}

DECLARE_FUNCTION(UUISkin::execFindStyleGroupIndex)
{
	P_GET_STR(GroupName);
	P_FINISH;
	*(INT*)Result = FindStyleGroupIndex(GroupName);
}

DECLARE_FUNCTION(UUISkin::execGetStyleGroupAtIndex)
{
	P_GET_INT(Index);
	P_FINISH;
	*(FString*)Result = GetStyleGroupAtIndex(Index);
}

DECLARE_FUNCTION(UUISkin::execRenameStyleGroup)
{
	P_GET_STR(OldName);
	P_GET_STR(NewName);
	P_FINISH;
	*(UBOOL*)Result = RenameStyleGroup(OldName, NewName);
}

DECLARE_FUNCTION(UUISkin::execRemoveStyleGroupName)
{
	P_GET_STR(GroupName);
	P_FINISH;
	*(UBOOL*)Result = RemoveStyleGroupName(GroupName);
}

DECLARE_FUNCTION(UUISkin::execAddStyleGroupName)
{
	P_GET_STR(GroupName);
	P_FINISH;
	*(UBOOL*)Result = AddStyleGroupName(GroupName);
}

DECLARE_FUNCTION(UUISkin::execIsInheritedGroupName)
{
	P_GET_STR(GroupName);
	P_FINISH;
	*(UBOOL*)Result = IsInheritedGroupName(GroupName);
}

DECLARE_FUNCTION(UUISkin::execGetSkinSoundCues)
{
	P_GET_TARRAY_REF(FUISoundCue,OutSoundCues);
	P_FINISH;
	GetSkinSoundCues(OutSoundCues);
}

DECLARE_FUNCTION(UUISkin::execGetUISoundCue)
{
	P_GET_NAME(CueName);
	P_GET_OBJECT_REF(USoundCue,OutSoundCue);
	P_FINISH;
	*(UBOOL*)Result = GetUISoundCue(CueName, OutSoundCue);
}

DECLARE_FUNCTION(UUISkin::execRemoveUISoundCue)
{
	P_GET_NAME(CueName);
	P_FINISH;
	*(UBOOL*)Result = RemoveUISoundCue(CueName);
}

DECLARE_FUNCTION(UUISkin::execAddUISoundCue)
{
	P_GET_NAME(CueName);
	P_GET_OBJECT(USoundCue,SoundToPlay);
	P_FINISH;
	*(UBOOL*)Result = AddUISoundCue(CueName, SoundToPlay);
}

DECLARE_FUNCTION(UUISkin::execGetCursorResource)
{
	P_GET_NAME(CursorName);
	P_FINISH;
	*(UUITexture**)Result = GetCursorResource(CursorName);
}

DECLARE_FUNCTION(UUISkin::execGetAvailableStyles)
{
	P_GET_TARRAY_REF(UUIStyle*,OutStyles);
	P_GET_UBOOL_OPTX(bIncludeInheritedStyles,TRUE);
	P_FINISH;
	GetAvailableStyles(OutStyles, bIncludeInheritedStyles);
}


namespace
{
const Native* FindUISkinNative(const TCHAR* Name)
{
	static const struct
	{
		const TCHAR* Name;
		Native Function;
	} Entries[] =
	{
		{ TEXT("intUUISkinexecGetStyleGroups"), static_cast<Native>(&UUISkin::execGetStyleGroups) },
		{ TEXT("intUUISkinexecFindStyleGroupIndex"), static_cast<Native>(&UUISkin::execFindStyleGroupIndex) },
		{ TEXT("intUUISkinexecGetStyleGroupAtIndex"), static_cast<Native>(&UUISkin::execGetStyleGroupAtIndex) },
		{ TEXT("intUUISkinexecRenameStyleGroup"), static_cast<Native>(&UUISkin::execRenameStyleGroup) },
		{ TEXT("intUUISkinexecRemoveStyleGroupName"), static_cast<Native>(&UUISkin::execRemoveStyleGroupName) },
		{ TEXT("intUUISkinexecAddStyleGroupName"), static_cast<Native>(&UUISkin::execAddStyleGroupName) },
		{ TEXT("intUUISkinexecIsInheritedGroupName"), static_cast<Native>(&UUISkin::execIsInheritedGroupName) },
		{ TEXT("intUUISkinexecGetSkinSoundCues"), static_cast<Native>(&UUISkin::execGetSkinSoundCues) },
		{ TEXT("intUUISkinexecGetUISoundCue"), static_cast<Native>(&UUISkin::execGetUISoundCue) },
		{ TEXT("intUUISkinexecRemoveUISoundCue"), static_cast<Native>(&UUISkin::execRemoveUISoundCue) },
		{ TEXT("intUUISkinexecAddUISoundCue"), static_cast<Native>(&UUISkin::execAddUISoundCue) },
		{ TEXT("intUUISkinexecGetCursorResource"), static_cast<Native>(&UUISkin::execGetCursorResource) },
		{ TEXT("intUUISkinexecGetAvailableStyles"), static_cast<Native>(&UUISkin::execGetAvailableStyles) },
	};
	for (const auto& Entry : Entries)
	{
		if (appStrcmp(Name, Entry.Name) == 0)
		{
			return &Entry.Function;
		}
	}
	return NULL;
}
}

IMPLEMENT_CLASS(UUISkin)

void InitializeRetailUISkinRegistrant(INT& Lookup)
{
	UUISkin::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindUISkinNative);
}
