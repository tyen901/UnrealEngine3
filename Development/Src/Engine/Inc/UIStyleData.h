/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#pragma once

#if UE3_RETAIL_TD
#include "EngineUserInterfaceClasses.h"
#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UFont;
class UUIState;
class UUISkin;
class UUIStyle;
class USurface;

enum EUIAlignment : BYTE
{
	UIALIGN_Left,
	UIALIGN_Center,
	UIALIGN_Right,
	UIALIGN_Default,
	UIALIGN_MAX
};

enum ETextClipMode : BYTE
{
	CLIP_None,
	CLIP_Normal,
	CLIP_Ellipsis,
	CLIP_Wrap,
	CLIP_MAX
};

enum ETextAutoScaleMode : BYTE
{
	UIAUTOSCALE_None,
	UIAUTOSCALE_Normal,
	UIAUTOSCALE_Justified,
	UIAUTOSCALE_ResolutionBased,
	UIAUTOSCALE_MAX
};

struct FUITextAttributes
{
	BITFIELD Bold:1;
	BITFIELD Italic:1;
	BITFIELD Underline:1;
	BITFIELD Shadow:1;
	BITFIELD Strikethrough:1;
};

struct FTextAutoScaleValue
{
	FLOAT MinScale;
	BYTE AutoScaleMode;
	SCRIPT_ALIGN;
};

struct FUIScreenValue_Position
{
	FLOAT Value[2];
	BYTE ScaleType[2];
	SCRIPT_ALIGN;
};

struct FScreenPositionRange : FUIScreenValue_Position
{
};

struct FUIImageAdjustmentData
{
	FScreenPositionRange ProtectedRegion;
	BYTE AdjustmentType;
	BYTE Alignment;
	SCRIPT_ALIGN;

	UBOOL operator==(const FUIImageAdjustmentData& Other) const;
};

class UUIStyle_Data : public UUIRoot
{
public:
	FStringNoInit UIEditorControlClass;
	FLinearColor StyleColor;
	FLOAT StylePadding[2];
	BITFIELD bEnabled:1;
	BITFIELD bDirty:1;

	UUIStyle* GetOwnerStyle() const;

	virtual void Created(UUIState* State) {}
	virtual void ResolveExternalReferences(UUISkin* Skin) {}
	virtual void ValidateStyleData() {}
	virtual UBOOL IsDirty() const;
	virtual void SetDirtiness(UBOOL bNewDirty);
	virtual UBOOL MatchesStyleData(UUIStyle_Data* Other) const;
	virtual UBOOL ReferencesStyle(const UUIStyle* Style) const { return FALSE; }

	DECLARE_ABSTRACT_CLASS(UUIStyle_Data,UUIRoot,0,Engine)
	NO_DEFAULT_CONSTRUCTOR(UUIStyle_Data)
	static const TCHAR* StaticConfigName() { return TEXT("Engine"); }
};

class UUIStyle_Image : public UUIStyle_Data
{
public:
	USurface* DefaultImage;
	FTextureCoordinates Coordinates;
	FUIImageAdjustmentData AdjustmentType[2];

	UBOOL MatchesStyleData(UUIStyle_Data* Other) const override;

	DECLARE_CLASS(UUIStyle_Image,UUIStyle_Data,0,Engine)
	NO_DEFAULT_CONSTRUCTOR(UUIStyle_Image)
	static const TCHAR* StaticConfigName() { return TEXT("Engine"); }
};

class UUIStyle_Text : public UUIStyle_Data
{
public:
	UFont* StyleFont;
	FUITextAttributes Attributes;
	BYTE Alignment[2];
	BYTE ClipMode;
	BYTE ClipAlignment;
	FTextAutoScaleValue AutoScaling;
	FVector2D Scale;
	FVector2D SpacingAdjust;

	void ValidateStyleData() override;
	UBOOL MatchesStyleData(UUIStyle_Data* Other) const override;

	DECLARE_CLASS(UUIStyle_Text,UUIStyle_Data,0,Engine)
	NO_DEFAULT_CONSTRUCTOR(UUIStyle_Text)
	static const TCHAR* StaticConfigName() { return TEXT("Engine"); }
};

#endif
