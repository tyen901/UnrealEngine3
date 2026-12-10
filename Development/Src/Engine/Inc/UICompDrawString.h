#pragma once

#if UE3_RETAIL_TD
#include "UICompDrawImage.h"
#include "UIString.h"
#include "EngineUIPrivateClasses.h"
#include "UIScreenValueExtent.h"

#define ENABLE_DECLARECLASS_MACRO 1
#include "UnObjBas.h"
#undef ENABLE_DECLARECLASS_MACRO

class UUIStyle_Combo;
class UUIEditBox;
struct FUICombinedStyleData;

struct FUIScreenValue_AutoSizeRegion
{
	FLOAT Value[2];
	BYTE EvalType[2];
};

struct FAutoSizePadding : FUIScreenValue_AutoSizeRegion
{
};

struct FAutoSizeData
{
	FUIScreenValue_AutoSizeRegion Extent;
	FAutoSizePadding Padding;
	BITFIELD bAutoSizeEnabled:1;
};

struct FUIRenderingSubregion
{
	FUIScreenValue_Extent ClampRegionSize;
	FUIScreenValue_Extent ClampRegionOffset;
	EUIAlignment ClampRegionAlignment;
	BITFIELD bSubregionEnabled:1;
};

struct FUITextStyleOverride : FUIStyleOverride
{
	UFont* DrawFont;
	FUITextAttributes TextAttributes;
	EUIAlignment TextAlignment[2];
	BYTE ClipMode;
	EUIAlignment ClipAlignment;
	FTextAutoScaleValue AutoScaling;
	FLOAT DrawScale[2];
	FLOAT SpacingAdjust[2];
	BITFIELD bOverrideDrawFont:1;
	BITFIELD bOverrideAttributes:1;
	BITFIELD bOverrideAlignment:1;
	BITFIELD bOverrideClipMode:1;
	BITFIELD bOverrideClipAlignment:1;
	BITFIELD bOverrideAutoScale:1;
	BITFIELD bOverrideScale:1;
	BITFIELD bOverrideSpacingAdjust:1;
};

struct FUIStringCaretParameters
{
	BITFIELD bDisplayCaret:1;
	BYTE CaretType;
	FLOAT CaretWidth;
	FName CaretStyle;
	INT CaretPosition;
	UMaterialInterface* CaretMaterial;
};

struct FUIStringSelectionRegion
{
	INT SelectionStartCharIndex;
	INT SelectionEndCharIndex;

	UBOOL IsValid(INT TextLength) const;
};

class UUIComp_DrawString : public UUIComp_DrawComponents, public IUIStyleResolver
{
public:
	TScriptInterface<IUIDataStoreSubscriber> SubscriberOwner;
	FName StyleResolverTag;
	UUIString* ValueString;
	UClass* StringClass;
	FAutoSizeData AutoSizeParameters[2];
	FUIRenderingSubregion ClampRegion[2];
	BITFIELD bDisablePixelAligning:1;
	BITFIELD bIgnoreMarkup:1;
	BITFIELD bRefreshString:1;
	BITFIELD bReapplyFormatting:1;
	FUITextStyleOverride TextStyleCustomization;
	FUIStyleReference StringStyle;
	FLOAT Padding[UIFACE_MAX];

	UObject* GetUObjectInterfaceUIStyleResolver() override { return this; }
	FName GetStyleResolverTag() override { return StyleResolverTag; }
	UBOOL SetStyleResolverTag(FName NewResolverTag) override;
	UBOOL NotifyResolveStyle(UUISkin* ActiveSkin, UBOOL bClearExistingValue,
		UUIState* CurrentMenuState, FName StylePropertyName) override;

	virtual void SetValue(const FString& Value);
	virtual FString GetValue(UBOOL bProcessed = TRUE) const;
	void ApplyFormatting(EUIWidgetFace ResolvedFace);
	virtual void InitializeComponent(const TScriptInterface<IUIDataStoreSubscriber>& InSubscriber);
	virtual void GetResolvedDataStores(TArray<UUIDataStore*>& OutBoundDataStores) const;
	void SetAlignment(EUIOrientation Orientation, EUIAlignment Alignment);
	void SetWrapMode(ETextClipMode NewClipMode);
	void eventEnableAutoSizing(EUIOrientation Orientation, UBOOL bShouldEnable = TRUE);
	void eventSetAutoSizePadding(EUIOrientation Orientation, FLOAT NearValue, FLOAT FarValue,
		EUIExtentEvalType NearScaleType, EUIExtentEvalType FarScaleType);
	void RenderString(FCanvas* Canvas);
	virtual void RequestFormatting(UBOOL bDocking, UBOOL bPositions, UBOOL bNavigation, UBOOL bWidgetStyles);

	DECLARE_FUNCTION(execSetAutoSizeExtent);
	DECLARE_FUNCTION(execNotifyResolveStyle);
	DECLARE_FUNCTION(execSetStyleResolverTag);
	DECLARE_FUNCTION(execGetStyleResolverTag);
	DECLARE_FUNCTION(execGetFinalStringStyle);
	DECLARE_FUNCTION(execGetAppliedStringStyle);
	DECLARE_FUNCTION(execGetWrapMode);
	DECLARE_FUNCTION(execDisableCustomSpacingAdjust);
	DECLARE_FUNCTION(execDisableCustomScale);
	DECLARE_FUNCTION(execDisableCustomAutoScaling);
	DECLARE_FUNCTION(execDisableCustomClipAlignment);
	DECLARE_FUNCTION(execDisableCustomClipMode);
	DECLARE_FUNCTION(execDisableCustomAlignment);
	DECLARE_FUNCTION(execDisableCustomAttributes);
	DECLARE_FUNCTION(execDisableCustomFont);
	DECLARE_FUNCTION(execDisableCustomPadding);
	DECLARE_FUNCTION(execDisableCustomOpacity);
	DECLARE_FUNCTION(execDisableCustomColor);
	DECLARE_FUNCTION(execSetSpacingAdjust);
	DECLARE_FUNCTION(execSetScale);
	DECLARE_FUNCTION(execSetAutoScaling);
	DECLARE_FUNCTION(execSetClipAlignment);
	DECLARE_FUNCTION(execSetWrapMode);
	DECLARE_FUNCTION(execSetAlignment);
	DECLARE_FUNCTION(execSetAttributes);
	DECLARE_FUNCTION(execSetFont);
	DECLARE_FUNCTION(execSetPadding);
	DECLARE_FUNCTION(execSetOpacity);
	DECLARE_FUNCTION(execSetColor);
	DECLARE_FUNCTION(execSetSubregionAlignment);
	DECLARE_FUNCTION(execSetSubregionOffset);
	DECLARE_FUNCTION(execSetSubregionSize);
	void EnableSubregion(EUIOrientation Orientation, UBOOL bShouldEnable);
	DECLARE_FUNCTION(execEnableSubregion);
	DECLARE_FUNCTION(execGetSubregionAlignment);
	DECLARE_FUNCTION(execGetSubregionOffset);
	DECLARE_FUNCTION(execGetSubregionSize);
	DECLARE_FUNCTION(execIsSubregionEnabled);
	DECLARE_FUNCTION(execRefreshValue);
	DECLARE_FUNCTION(execGetValue);
	DECLARE_FUNCTION(execSetValue);

	DECLARE_CLASS(UUIComp_DrawString, UUIComp_DrawComponents, 0, Engine)
	DECLARE_WITHIN(UUIObject)

protected:
	virtual void RenderFormattedString(FCanvas* Canvas, FRenderParameters& Parameters);
	UBOOL GetFinalStringStyle(FUICombinedStyleData& OutStyle);
	void RefreshStringStyle();

	virtual UBOOL GetFormattingRegion(EUIWidgetFace ResolvedFace, FRenderParameters& OutParameters);

private:
	virtual void UpdateOwnerBounds(const FRenderParameters& Parameters);

protected:
	virtual UUIStyle_Combo* GetAppliedStringStyle(UUIState* CurrentState, UUISkin* Skin, UBOOL bClearExistingValue);
	void ApplyStyleOverrides(FUICombinedStyleData& Style) const;
};
class UUIComp_DrawStringEditbox : public UUIComp_DrawString
{
public:
	FStringNoInit UserText;
	FUIStringCaretParameters StringCaret;
	FUIStringSelectionRegion SelectionRegion;
	FLinearColor SelectionTextColor;
	FLinearColor SelectionBackgroundColor;
	FUIStringNode_Image* CaretNode;
	INT FirstCharacterPosition;
	BITFIELD bRecalculateFirstCharacter:1;
	FLOAT CaretOffset;

	FString GetValue(UBOOL bReturnUserText) const override;
	void SetValue(const FString& Value) override;
	void Serialize(FArchive& Ar) override;
	void FinishDestroy() override;
	void RenderFormattedString(FCanvas* Canvas, FRenderParameters& Parameters) override;
	INT GetCaretPositionFromLocalX(FLOAT LocalX);
	FVector2D GetDisplayedTextSize(const FString& Text, const FRenderParameters& Parameters,
		UBOOL bStripTrailingSpace) const;
	FString GetDisplayText() const;
	void UpdateVisibleCharacters(FRenderParameters& Parameters);
	void InitializeComponent(const TScriptInterface<IUIDataStoreSubscriber>& InSubscriber) override;
	void RequestFormatting(UBOOL bDocking, UBOOL bPositions, UBOOL bNavigation, UBOOL bWidgetStyles) override;

	UBOOL SetUserText(const FString& NewValue);
	INT GetUserTextLength() const;
	UBOOL SetCaretPosition(INT NewPosition, UBOOL bSelectText);
	UBOOL SetSelectionRange(INT StartIndex, INT EndIndex);
	UBOOL SetSelectionStart(INT StartIndex);
	UBOOL SetSelectionEnd(INT EndIndex);
	UBOOL ClearSelection();
	UBOOL GetSelectionRange(INT& OutStartIndex, INT& OutEndIndex) const;
	FString GetSelectedText() const;

	DECLARE_FUNCTION(execSetUserText);
	DECLARE_FUNCTION(execGetUserTextLength);
	DECLARE_FUNCTION(execSetSelectionRange);
	DECLARE_FUNCTION(execSetSelectionStart);
	DECLARE_FUNCTION(execSetSelectionEnd);
	DECLARE_FUNCTION(execClearSelection);
	DECLARE_FUNCTION(execGetSelectionRange);
	DECLARE_FUNCTION(execGetSelectedText);

	DECLARE_CLASS(UUIComp_DrawStringEditbox, UUIComp_DrawString, CLASS_Config, Engine)
	static const TCHAR* StaticConfigName() { return TEXT("UI"); }
	NO_DEFAULT_CONSTRUCTOR(UUIComp_DrawStringEditbox)
	DECLARE_WITHIN(UUIEditBox)

private:
	void ReleaseCaretNode();
	UBOOL BuildCaretDescription(FString& Description);
	void RefreshUserText(const FString& Text);
};
#endif
