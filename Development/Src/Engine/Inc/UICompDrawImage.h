#pragma once

#if UE3_RETAIL_TD

#include "UIComponent.h"
#include "UIObject.h"
#include "UIStyleData.h"
#include "UIStyleResolver.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class FCanvas;
class UUITexture;
struct FRenderParameters;

enum class EUIFadeType : BYTE
{
	None,
	Fade,
	Pulse
};

class UUIComp_DrawComponents : public UUIComponent
{
public:
	EUIFadeType FadeType;
	FLOAT FadeAlpha;
	FLOAT FadeTarget;
	FLOAT FadeTime;
	FLOAT LastRenderTime;
	FLOAT FadeRate;
	FScriptDelegate __OnFadeComplete__Delegate;

	void Fade(FLOAT FromAlpha, FLOAT ToAlpha, FLOAT TargetFadeTime);
	void Pulse(FLOAT MaxAlpha, FLOAT MinAlpha, FLOAT PulseRate);
	void ResetFade();

	DECLARE_FUNCTION(execFade);
	DECLARE_FUNCTION(execPulse);
	DECLARE_FUNCTION(execResetFade);

	DECLARE_CLASS(UUIComp_DrawComponents, UUIComponent, 0, Engine)

protected:
	UBOOL UpdateFade(FLOAT& Alpha);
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

struct FUICombinedStyleData;

struct FUIImageStyleOverride : FUIStyleOverride
{
	FTextureCoordinates Coordinates;
	FUIImageAdjustmentData Formatting[2];
	BITFIELD bOverrideCoordinates:1;
	BITFIELD bOverrideFormatting:1;

	void Apply(FUICombinedStyleData& StyleData) const;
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

	virtual void RenderComponent(FCanvas* Canvas, FRenderParameters Parameters);
	void RenderWidgetImage(UUIObject& Widget, FCanvas* Canvas);
	USurface* GetImage() const;
	void SetImage(USurface* NewImage);
	void SetCoordinates(const FTextureCoordinates& NewCoordinates);
	void SetColor(const FLinearColor& NewColor);
	void SetOpacity(FLOAT NewOpacity);
	void SetPadding(FLOAT HorizontalPadding, FLOAT VerticalPadding);
	void SetFormatting(EUIOrientation Orientation, const FUIImageAdjustmentData& NewFormattingData);
	void DisableCustomCoordinates();
	void DisableCustomColor();
	void DisableCustomOpacity();
	void DisableCustomPadding();
	void DisableCustomFormatting();

	DECLARE_FUNCTION(execNotifyResolveStyle);
	DECLARE_FUNCTION(execSetStyleResolverTag);
	DECLARE_FUNCTION(execGetStyleResolverTag);
	DECLARE_FUNCTION(execGetImage);
	DECLARE_FUNCTION(execDisableCustomFormatting);
	DECLARE_FUNCTION(execDisableCustomPadding);
	DECLARE_FUNCTION(execDisableCustomOpacity);
	DECLARE_FUNCTION(execDisableCustomColor);
	DECLARE_FUNCTION(execDisableCustomCoordinates);
	DECLARE_FUNCTION(execSetFormatting);
	DECLARE_FUNCTION(execSetPadding);
	DECLARE_FUNCTION(execSetOpacity);
	DECLARE_FUNCTION(execSetColor);
	DECLARE_FUNCTION(execSetCoordinates);
	DECLARE_FUNCTION(execSetImage);
	DECLARE_FUNCTION(execGetAppliedImageStyle);

	DECLARE_CLASS(UUIComp_DrawImage, UUIComp_DrawComponents, 0, Engine)

protected:
	virtual UBOOL HasCustomImageStyle(const UUISkin* ActiveSkin) const;
	virtual UUIStyle_Image* GetAppliedImageStyle(UUIState* CurrentMenuState = NULL,
		UUISkin* ActiveSkin = NULL, UBOOL bClearExistingValue = FALSE);

private:
	friend class UUIPanel;
	void ApplyImageStyle(UUIStyle_Image* Style);
	void RefreshImageStyle();
};

#endif
