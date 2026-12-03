/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#pragma once

#include "EngineUserInterfaceClasses.h"
#include "UIStyleData.h"

struct FUICombinedStyleData
{
	FLinearColor TextColor;
	FLinearColor ImageColor;
	FLOAT TextPadding[2];
	FLOAT ImagePadding[2];
	UFont* DrawFont;
	USurface* FallbackImage;
	FTextureCoordinates AtlasCoords;
	FUITextAttributes TextAttributes;
	BYTE TextAlignment[2];
	BYTE TextClipMode;
	BYTE TextClipAlignment;
	FUIImageAdjustmentData AdjustmentType[2];
	FTextAutoScaleValue TextAutoScaling;
	FVector2D TextScale;
	FVector2D TextSpacingAdjust;
	BITFIELD bInitialized:1;

	FUICombinedStyleData();
	void Initialize(UUIStyle_Data* StyleData, UBOOL bClearUnusedData);
};

class UUITexture : public UUIRoot
{
public:
	FUICombinedStyleData ImageStyleData;
	USurface* ImageTexture;

	void SetImageStyle(UUIStyle_Image* NewImageStyle);
	UBOOL HasValidStyleData() const;

	UBOOL IsAPrefabArchetype(UObject** OwnerPrefab=NULL) const override;
	UBOOL IsInPrefabInstance() const override;

	DECLARE_FUNCTION(execSetImageStyle)
	{
		P_GET_OBJECT(UUIStyle_Image,NewImageStyle);
		P_FINISH;
		SetImageStyle(NewImageStyle);
	}
	DECLARE_FUNCTION(execHasValidStyleData)
	{
		P_FINISH;
		*(UBOOL*)Result = HasValidStyleData();
	}

	DECLARE_CLASS(UUITexture,UUIRoot,0,Engine)
	NO_DEFAULT_CONSTRUCTOR(UUITexture)
};
