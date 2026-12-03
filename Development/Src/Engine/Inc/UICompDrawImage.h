#pragma once

#if UE3_RETAIL_TD

#include "UIComponent.h"
#include "UIObject.h"
#include "UIStyleData.h"
#include "UIStyleResolver.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UUITexture;

class UUIComp_DrawComponents : public UUIComponent
{
public:
	BYTE FadeType;
	FLOAT FadeAlpha;
	FLOAT FadeTarget;
	FLOAT FadeTime;
	FLOAT LastRenderTime;
	FLOAT FadeRate;
	FScriptDelegate __OnFadeComplete__Delegate;

	DECLARE_CLASS(UUIComp_DrawComponents, UUIComponent, 0, Engine)
};

struct FUIStyleOverride
{
	FLinearColor DrawColor;
	FLOAT Opacity;
	FLOAT Padding[2];
	BITFIELD bOverrideDrawColor:1;
	BITFIELD bOverrideOpacity:1;
	BITFIELD bOverridePadding:1;
};

struct FUIImageStyleOverride : FUIStyleOverride
{
	FTextureCoordinates Coordinates;
	FUIImageAdjustmentData Formatting[2];
	BITFIELD bOverrideCoordinates:1;
	BITFIELD bOverrideFormatting:1;
};

class UUIComp_DrawImage : public UUIComp_DrawComponents, public IUIStyleResolver, public ICustomPropertyItemHandler
{
public:
	FName StyleResolverTag;
	UUITexture* ImageRef;
	FUIImageStyleOverride StyleCustomization;
	BITFIELD bDisablePixelAligning:1;
	FUIStyleReference ImageStyle;

	UObject* GetUObjectInterfaceUIStyleResolver() override { return this; }
	FName GetStyleResolverTag() override { return StyleResolverTag; }
	UBOOL SetStyleResolverTag(FName NewResolverTag) override
	{
		const UBOOL bChanged = StyleResolverTag != NewResolverTag;
		StyleResolverTag = NewResolverTag;
		return bChanged;
	}
	UBOOL NotifyResolveStyle(UUISkin* ActiveSkin, UBOOL bClearExistingValue,
		UUIState* CurrentMenuState, FName StylePropertyName) override;

	UObject* GetUObjectInterfaceCustomPropertyItemHandler() override { return this; }
	UBOOL IsCustomPropertyValueIdentical(UProperty* InProperty,
		const union UPropertyValue& NewPropertyValue, INT ArrayIndex = INDEX_NONE) override;
	UBOOL EditorSetPropertyValue(UProperty* InProperty,
		const union UPropertyValue& PropertyValue, INT ArrayIndex = INDEX_NONE) override;

	DECLARE_CLASS(UUIComp_DrawImage, UUIComp_DrawComponents, 0, Engine)
};

#endif
