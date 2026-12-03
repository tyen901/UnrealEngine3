/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "UISkin.h"
#include "UIStyle.h"

namespace
{
UUIStyle* FindOwningStyle(const UObject* Object)
{
	UObject* Outer = Object->GetOuter();
	if (UUIStyle* Style = Cast<UUIStyle>(Outer))
	{
		return Style;
	}
	return Cast<UUIStyle>(Outer->GetOuter());
}

UBOOL HasEnabledCustomData(const FStyleDataReference& Reference)
{
	return Reference.CustomStyleData
		&& FindOwningStyle(Reference.CustomStyleData) == Reference.OwnerStyle
		&& Reference.CustomStyleData->bEnabled;
}

void FixStyleReference(FStyleDataReference& Reference, UUIStyle_Combo& Combo)
{
	if (Reference.SourceStyle && !Reference.SourceStyleID.IsValid())
	{
		Reference.SourceStyleID = Reference.SourceStyle->StyleID;
	}
	if (!Reference.OwnerStyle)
	{
		Reference.OwnerStyle = Cast<UUIStyle>(Combo.GetOuter());
	}
}

void SetDefaultStyle(FStyleDataReference& Reference, UUISkin& Skin, const TCHAR* DefaultTag, UObject* State)
{
	if (!Reference.GetStyleData())
	{
		Reference.SourceStyleID = Skin.FindStyle(FName(DefaultTag, FNAME_Add))->StyleID;
		Reference.SourceState = State;
	}
}
}

UUIStyle_Data* FStyleDataReference::GetStyleData() const
{
	if (HasEnabledCustomData(*this))
	{
		return CustomStyleData;
	}
	if (SourceStyle && SourceState)
	{
		if (UUIStyle_Data* Data = SourceStyle->GetStyleForState(SourceState))
		{
			return Data;
		}
		return SourceStyle->eventGetDefaultStyle();
	}
	return NULL;
}

UBOOL FStyleDataReference::IsDirty() const
{
	if (HasEnabledCustomData(*this))
	{
		return CustomStyleData->IsDirty();
	}
	return SourceStyle && SourceState && SourceStyle->IsDirty(SourceState);
}

UBOOL FStyleDataReference::Matches(const FStyleDataReference& Other) const
{
	if (SourceStyle != Other.SourceStyle || SourceState != Other.SourceState
		|| SourceStyleID != Other.SourceStyleID || CustomStyleData != Other.CustomStyleData
		|| OwnerStyle != Other.OwnerStyle)
	{
		return FALSE;
	}
	UUIStyle_Data* Data = GetStyleData();
	UUIStyle_Data* OtherData = Other.GetStyleData();
	return Data && Data->MatchesStyleData(OtherData);
}

void UUIStyle_Combo::PostLoad()
{
	Super::PostLoad();
	FixStyleReference(TextStyle, *this);
	FixStyleReference(ImageStyle, *this);
}

void UUIStyle_Combo::Created(UUIState* State)
{
	UUISkin* Skin = CastChecked<UUISkin>(FindOwningStyle(this)->GetOuter());
	SetDefaultStyle(TextStyle, *Skin, TEXT("DefaultTextStyle"), reinterpret_cast<UObject*>(State));
	SetDefaultStyle(ImageStyle, *Skin, TEXT("DefaultImageStyle"), reinterpret_cast<UObject*>(State));
	ResolveExternalReferences(Skin);
}

void UUIStyle_Combo::ResolveExternalReferences(UUISkin* Skin)
{
	TextStyle.SourceStyle = Skin->FindStyle(TextStyle.SourceStyleID);
	ImageStyle.SourceStyle = Skin->FindStyle(ImageStyle.SourceStyleID);
}

void UUIStyle_Combo::ValidateStyleData()
{
	if (TextStyle.CustomStyleData)
	{
		TextStyle.CustomStyleData->ValidateStyleData();
	}
	if (ImageStyle.CustomStyleData)
	{
		ImageStyle.CustomStyleData->ValidateStyleData();
	}
}

UBOOL UUIStyle_Combo::IsDirty() const
{
	return Super::IsDirty() || TextStyle.IsDirty() || ImageStyle.IsDirty();
}

void UUIStyle_Combo::SetDirtiness(UBOOL bNewDirty)
{
	Super::SetDirtiness(bNewDirty);
	TextStyle.GetStyleData()->SetDirtiness(bNewDirty);
	ImageStyle.GetStyleData()->SetDirtiness(bNewDirty);
}

UBOOL UUIStyle_Combo::MatchesStyleData(UUIStyle_Data* Other) const
{
	if (!Super::MatchesStyleData(Other))
	{
		return FALSE;
	}
	const UUIStyle_Combo* Combo = Cast<UUIStyle_Combo>(Other);
	return !Combo || Combo == this
		|| (Combo->TextStyle.Matches(TextStyle) && Combo->ImageStyle.Matches(ImageStyle));
}

UBOOL UUIStyle_Combo::ReferencesStyle(const UUIStyle* Style) const
{
	UUIStyle_Data* Image = ImageStyle.GetStyleData();
	UUIStyle_Data* Text = TextStyle.GetStyleData();
	return Image && Text && (FindOwningStyle(Image) == Style || FindOwningStyle(Text) == Style);
}

IMPLEMENT_CLASS(UUIStyle_Combo)

namespace UE3::RetailEngine
{
UClass* StaticClassUIStyle_Combo()
{
	return UUIStyle_Combo::StaticClass();
}
}
