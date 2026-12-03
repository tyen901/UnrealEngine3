/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineUserInterfaceClasses.h"
#include "UIStyle.h"

UBOOL FUIImageAdjustmentData::operator==(const FUIImageAdjustmentData& Other) const
{
	for (INT Index = 0; Index < ARRAY_COUNT(ProtectedRegion.Value); ++Index)
	{
		if (ProtectedRegion.Value[Index] != Other.ProtectedRegion.Value[Index]
			|| ProtectedRegion.ScaleType[Index] != Other.ProtectedRegion.ScaleType[Index])
		{
			return FALSE;
		}
	}
	return AdjustmentType == Other.AdjustmentType && Alignment == Other.Alignment;
}

UUIStyle* UUIStyle_Data::GetOwnerStyle() const
{
	UObject* Outer = GetOuter();
	if (UUIStyle* Style = Cast<UUIStyle>(Outer))
	{
		return Style;
	}
	return Cast<UUIStyle>(Outer->GetOuter());
}

UBOOL UUIStyle_Data::IsDirty() const
{
	return bDirty;
}

void UUIStyle_Data::SetDirtiness(UBOOL bNewDirty)
{
	bDirty = bNewDirty;
}

UBOOL UUIStyle_Data::MatchesStyleData(UUIStyle_Data* Other) const
{
	return !Other || Other == this || StyleColor == Other->StyleColor;
}

UBOOL UUIStyle_Image::MatchesStyleData(UUIStyle_Data* Other) const
{
	if (Super::MatchesStyleData(Other))
	{
		return TRUE;
	}
	const UUIStyle_Image* Image = Cast<UUIStyle_Image>(Other);
	return Image && Image->DefaultImage == DefaultImage
		&& Image->AdjustmentType[0] == AdjustmentType[0]
		&& Image->AdjustmentType[1] == AdjustmentType[1];
}

void UUIStyle_Text::ValidateStyleData()
{
	if (!StyleFont)
	{
		StyleFont = GEngine->GetTinyFont();
		if (!StyleFont)
		{
			StyleFont = GEngine->GetSmallFont();
		}
		if (!StyleFont)
		{
			StyleFont = GEngine->GetMediumFont();
		}
		if (!StyleFont)
		{
			StyleFont = GEngine->GetLargeFont();
		}
	}
}

UBOOL UUIStyle_Text::MatchesStyleData(UUIStyle_Data* Other) const
{
	if (Super::MatchesStyleData(Other))
	{
		return TRUE;
	}
	const UUIStyle_Text* Text = Cast<UUIStyle_Text>(Other);
	return Text && Text->StyleFont == StyleFont
		&& appMemcmp(&Text->Attributes, &Attributes, sizeof(Attributes)) == 0
		&& Text->Alignment[0] == Alignment[0] && Text->Alignment[1] == Alignment[1]
		&& Text->Scale.X == Scale.X && Text->Scale.Y == Scale.Y;
}

IMPLEMENT_CLASS(UUIStyle_Data)
IMPLEMENT_CLASS(UUIStyle_Image)
IMPLEMENT_CLASS(UUIStyle_Text)

static_assert(sizeof(FUITextAttributes) == 0x4);
static_assert(sizeof(FTextAutoScaleValue) == 0x8);
static_assert(sizeof(FUIScreenValue_Position) == 0xc);
static_assert(sizeof(FScreenPositionRange) == 0xc);
static_assert(sizeof(FUIImageAdjustmentData) == 0x10);
static_assert(sizeof(UUIStyle_Data) == 0x64);
static_assert(sizeof(UUIStyle_Image) == 0x98);
static_assert(sizeof(UUIStyle_Text) == 0x88);

namespace UE3::RetailEngine
{
UClass* StaticClassUIStyle_Data()
{
	return UUIStyle_Data::StaticClass();
}

UClass* StaticClassUIStyle_Image()
{
	return UUIStyle_Image::StaticClass();
}

UClass* StaticClassUIStyle_Text()
{
	return UUIStyle_Text::StaticClass();
}
}
