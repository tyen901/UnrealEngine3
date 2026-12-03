/*=============================================================================
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#pragma once

#include "EngineUserInterfaceClasses.h"
#include "UIStyleData.h"

#if UE3_RETAIL_TD
struct FRenderParameters
{
	FLOAT DrawX;
	FLOAT DrawY;
	FLOAT DrawXL;
	FLOAT DrawYL;
	FVector2D Scaling;
	UFont* DrawFont;
	BYTE TextAlignment[2];
	FVector2D ImageExtent;
	FTextureCoordinates DrawCoords;
	FVector2D SpacingAdjust;
	FLOAT ViewportHeight;
	BITFIELD bForcePixelAlignment:1;
	BITFIELD bForceRenderColor:1;
	FLinearColor ForcedColor;
};
#endif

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
#if UE3_RETAIL_TD
	static UBOOL HasZeroImageCoordinates(const FTextureCoordinates& Coordinates);
	virtual void GetSurfaceSize(FLOAT& OutWidth, FLOAT& OutHeight) const;
	virtual void Render_Texture(FCanvas* Canvas, const FRenderParameters& Parameters);
#endif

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
