/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "UISkin.h"
#include "UIStyle.h"
#include "UITexture.h"

namespace UE3::RetailEngine
{
UClass* StaticClassUIState_Enabled();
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
				StyleGroups.AddUniqueItem(Groups(Index));
			}
		}
	}

	StyleLookupTable.Empty();
	StyleNameMap.Empty();
	SoundCueMap.Empty();
	StyleGroupMap.Empty();
	CollectSkinMaps(StyleLookupTable, StyleNameMap, SoundCueMap, StyleGroupMap);
	StyleLookupTable.ValueSort<FCompareStyleDisplayNames>();
	StyleNameMap.ValueSort<FCompareStyleDisplayNames>();

	for (TMap<FName,FUISkinCursor>::TConstIterator It(CursorMap); It; ++It)
	{
		const FUISkinCursor& Cursor = It.Value();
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
		if (const FUISkinCursor* Cursor = CursorMap.Find(CursorName))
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
static_assert(sizeof(TMap<FName,FUISkinCursor>) == 0x3c);
static_assert(sizeof(TMap<FName,USoundCue*>) == 0x3c);
static_assert(sizeof(UUISkin) == 0x1d4);
