/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "UnCoreNative.h"
#include "UITexture.h"
#include "UIStyle.h"

namespace UE3::RetailEngine
{
UClass* StaticClassUIComponent();
UClass* StaticClassUIScreenObject();
}

namespace
{
constexpr BYTE UIALIGN_MAX = 4;
constexpr BYTE CLIP_MAX = 4;
constexpr BYTE UIAUTOSCALE_None = 0;

const UObject* GetTexturePrefabOwner(const UObject* Outer)
{
	for (; Outer; Outer = Outer->GetOuter())
	{
		if (Outer->IsA(UE3::RetailEngine::StaticClassUIComponent())
			|| Outer->IsA(UE3::RetailEngine::StaticClassUIScreenObject()))
		{
			return Outer;
		}
	}
	return NULL;
}

const Native* FindUITextureNative(const TCHAR* Name)
{
	static const struct
	{
		const TCHAR* Name;
		Native Function;
	} Entries[] =
	{
		{ TEXT("intUUITextureexecHasValidStyleData"), static_cast<Native>(&UUITexture::execHasValidStyleData) },
		{ TEXT("intUUITextureexecSetImageStyle"), static_cast<Native>(&UUITexture::execSetImageStyle) },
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

FUICombinedStyleData::FUICombinedStyleData()
{
	appMemzero(this, sizeof(*this));
	TextClipMode = CLIP_MAX;
}

void FUICombinedStyleData::Initialize(UUIStyle_Data* StyleData, UBOOL bClearUnusedData)
{
	bClearUnusedData |= !bInitialized;
	bInitialized = TRUE;

	UUIStyle_Text* Text;
	UUIStyle_Image* Image;
	if (UUIStyle_Combo* Combo = Cast<UUIStyle_Combo>(StyleData))
	{
		Text = Cast<UUIStyle_Text>(Combo->TextStyle.GetStyleData());
		Image = Cast<UUIStyle_Image>(Combo->ImageStyle.GetStyleData());
	}
	else
	{
		Text = Cast<UUIStyle_Text>(StyleData);
		Image = Cast<UUIStyle_Image>(StyleData);
	}

	if (Text)
	{
		DrawFont = Text->StyleFont;
		TextColor = Text->StyleColor;
		TextAttributes = Text->Attributes;
		for (INT Axis = 0; Axis < ARRAY_COUNT(TextPadding); ++Axis)
		{
			TextPadding[Axis] = Text->StylePadding[Axis];
			TextAlignment[Axis] = Text->Alignment[Axis];
		}
		TextClipMode = Text->ClipMode;
		TextClipAlignment = Text->ClipAlignment;
		TextAutoScaling = Text->AutoScaling;
		TextScale = Text->Scale;
		TextSpacingAdjust = Text->SpacingAdjust;
	}
	else if (bClearUnusedData)
	{
		DrawFont = NULL;
		TextColor = FLinearColor::Black;
		TextAttributes.Bold = FALSE;
		TextAttributes.Italic = FALSE;
		TextAttributes.Underline = FALSE;
		TextAttributes.Shadow = FALSE;
		TextAttributes.Strikethrough = FALSE;
		for (INT Axis = 0; Axis < ARRAY_COUNT(TextPadding); ++Axis)
		{
			TextPadding[Axis] = 0.f;
			TextAlignment[Axis] = UIALIGN_MAX;
		}
		TextClipMode = CLIP_MAX;
		TextClipAlignment = UIALIGN_MAX;
		TextAutoScaling = {0.f, UIAUTOSCALE_None};
		TextScale = FVector2D(1.f, 1.f);
		TextSpacingAdjust = FVector2D(0.f, 0.f);
	}

	if (Image)
	{
		ImageColor = Image->StyleColor;
		FallbackImage = Image->DefaultImage;
		AtlasCoords = Image->Coordinates;
		for (INT Axis = 0; Axis < ARRAY_COUNT(ImagePadding); ++Axis)
		{
			AdjustmentType[Axis] = Image->AdjustmentType[Axis];
			ImagePadding[Axis] = Image->StylePadding[Axis];
		}
	}
	else if (bClearUnusedData)
	{
		ImageColor = FLinearColor::Black;
		FallbackImage = NULL;
		AtlasCoords = FTextureCoordinates(0.f, 0.f, 0.f, 0.f);
		for (INT Axis = 0; Axis < ARRAY_COUNT(ImagePadding); ++Axis)
		{
			AdjustmentType[Axis] = {};
			ImagePadding[Axis] = 0.f;
		}
	}
}

void UUITexture::SetImageStyle(UUIStyle_Image* NewImageStyle)
{
	if (NewImageStyle)
	{
		ImageStyleData.Initialize(NewImageStyle, TRUE);
	}
}

UBOOL UUITexture::HasValidStyleData() const
{
	return ImageStyleData.bInitialized;
}

UBOOL UUITexture::IsAPrefabArchetype(UObject** OwnerPrefab) const
{
	if (const UObject* Owner = GetTexturePrefabOwner(GetOuter()))
	{
		return Owner->IsAPrefabArchetype(OwnerPrefab);
	}
	return Super::IsAPrefabArchetype(OwnerPrefab);
}

UBOOL UUITexture::IsInPrefabInstance() const
{
	if (const UObject* Owner = GetTexturePrefabOwner(GetOuter()))
	{
		return Owner->IsInPrefabInstance();
	}
	return Super::IsInPrefabInstance();
}

IMPLEMENT_CLASS(UUITexture)

void InitializeRetailUITextureRegistrant(INT& Lookup)
{
	UUITexture::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindUITextureNative);
}

static_assert(sizeof(FUICombinedStyleData) == 0x8c);
static_assert(sizeof(UUITexture) == 0xcc);
