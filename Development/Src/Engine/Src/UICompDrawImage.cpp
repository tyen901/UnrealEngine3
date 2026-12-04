#include "EnginePrivate.h"
#include "UICompDrawImage.h"
#include "UISkin.h"
#include "UIState.h"
#include "UIStyle.h"
#include "UITexture.h"

#if UE3_RETAIL_TD

static_assert(sizeof(UUIComp_DrawComponents) == 0x6c);
static_assert(sizeof(FUIImageStyleOverride) == 0x54);
static_assert(sizeof(UUIComp_DrawImage) == 0xf8);
static_assert(offsetof(UUIComp_DrawImage, StyleResolverTag) == 0x74);
static_assert(offsetof(UUIComp_DrawImage, ImageStyle) == 0xd8);
static_assert(offsetof(UUIComp_DrawImage, ImageRef) == 0x7c);
static_assert(offsetof(UUIComp_DrawImage, StyleCustomization) == 0x80);
static_assert(offsetof(FUIStyleOverride, Padding) == 0x14);
static_assert(offsetof(FUIImageStyleOverride, Coordinates) == 0x20);
static_assert(offsetof(FUIImageStyleOverride, Formatting) == 0x30);

IMPLEMENT_CLASS(UUIComp_DrawComponents)
IMPLEMENT_CLASS(UUIComp_DrawImage)

void UUIComp_DrawComponents::Fade(FLOAT FromAlpha, FLOAT ToAlpha, FLOAT TargetFadeTime)
{
	FadeAlpha = FromAlpha;
	FadeTarget = ToAlpha;
	FadeTime = TargetFadeTime;
	FadeType = EUIFadeType::Fade;
	LastRenderTime = GWorld->GetRealTimeSeconds();
}

void UUIComp_DrawComponents::Pulse(FLOAT MaxAlpha, FLOAT MinAlpha, FLOAT PulseRate)
{
	FadeAlpha = MaxAlpha;
	FadeTarget = MinAlpha;
	FadeRate = PulseRate;
	FadeTime = 0.f;
	FadeType = EUIFadeType::Pulse;
	LastRenderTime = GWorld->GetRealTimeSeconds();
}

void UUIComp_DrawComponents::ResetFade()
{
	FadeType = EUIFadeType::None;
}

UBOOL UUIComp_DrawComponents::UpdateFade(FLOAT& Alpha)
{
	if (FadeType == EUIFadeType::None)
	{
		return FALSE;
	}

	const AWorldInfo* WorldInfo = GWorld->GetWorldInfo();
	const FLOAT RenderTime = WorldInfo->RealTimeSeconds;
	const FLOAT DeltaTime = (RenderTime - LastRenderTime) * WorldInfo->TimeDilation;
	LastRenderTime = RenderTime;

	if (FadeType == EUIFadeType::Fade)
	{
		if (FadeTime > 0.f)
		{
			FadeAlpha += (FadeTarget - FadeAlpha) * (DeltaTime / FadeTime);
			FadeTime -= DeltaTime;
		}
		if (FadeTime <= 0.f)
		{
			FadeAlpha = FadeTarget;
			FadeType = EUIFadeType::None;
			FadeTime = 0.f;
			if (__OnFadeComplete__Delegate.IsCallable(this))
			{
				static const FName OnFadeComplete(TEXT("OnFadeComplete"));
				UUIComp_DrawComponents* Sender = this;
				ProcessDelegate(OnFadeComplete, &__OnFadeComplete__Delegate, &Sender);
			}
		}
		Alpha = FadeAlpha;
	}
	else if (FadeType == EUIFadeType::Pulse)
	{
		FadeTime += FadeRate * DeltaTime;
		Alpha = FadeTarget + (FadeAlpha - FadeTarget) * Abs(appSin(FadeTime));
	}

	Alpha = Alpha >= 0.f ? Min(Alpha, 1.f) : 0.f;
	return TRUE;
}

void UUIComp_DrawComponents::execFade(FFrame& Stack, RESULT_DECL)
{
	P_GET_FLOAT(FromAlpha);
	P_GET_FLOAT(ToAlpha);
	P_GET_FLOAT(TargetFadeTime);
	P_FINISH;
	Fade(FromAlpha, ToAlpha, TargetFadeTime);
}

void UUIComp_DrawComponents::execPulse(FFrame& Stack, RESULT_DECL)
{
	P_GET_FLOAT_OPTX(MaxAlpha, 1.f);
	P_GET_FLOAT_OPTX(MinAlpha, 0.f);
	P_GET_FLOAT_OPTX(PulseRate, 1.f);
	P_FINISH;
	Pulse(MaxAlpha, MinAlpha, PulseRate);
}

void UUIComp_DrawComponents::execResetFade(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	ResetFade();
}

void FUIImageStyleOverride::Apply(FUICombinedStyleData& StyleData) const
{
	if (bOverrideDrawColor)
	{
		StyleData.ImageColor = DrawColor;
	}
	if (bOverrideOpacity)
	{
		StyleData.ImageColor.A *= Opacity;
	}
	if (bOverrideCoordinates)
	{
		StyleData.AtlasCoords = Coordinates;
	}
	for (INT Axis = 0; Axis < ARRAY_COUNT(Formatting); ++Axis)
	{
		if (bOverridePadding)
		{
			StyleData.ImagePadding[Axis] = Padding[Axis];
		}
		if (bOverrideFormatting)
		{
			StyleData.AdjustmentType[Axis] = Formatting[Axis];
		}
	}
}

UBOOL UUIComp_DrawImage::HasCustomImageStyle(const UUISkin* ActiveSkin) const
{
	return ImageStyle.ResolvedStyle != NULL || (ActiveSkin &&
		(ImageStyle.AssignedStyleID.IsValid() || ImageStyle.GetDefaultStyleTag(ActiveSkin) != NAME_None));
}

UUIStyle_Image* UUIComp_DrawImage::GetAppliedImageStyle(UUIState* CurrentMenuState,
	UUISkin* ActiveSkin, UBOOL bClearExistingValue)
{
	UUIObject& Owner = *static_cast<UUIObject*>(GetOuterUUIScreenObject());
	if (!CurrentMenuState)
	{
		CurrentMenuState = Owner.GetCurrentState(INDEX_NONE);
	}

	FUIStyleReference* Reference = &Owner.PrimaryStyle;
	const UBOOL bManagedStyle = Owner.HasManagedStyle();
	if (HasCustomImageStyle(ActiveSkin))
	{
		Reference = &ImageStyle;
		if (bClearExistingValue && !bManagedStyle)
		{
			Reference->ResolvedStyle = NULL;
		}
	}

	UBOOL bChanged;
	UUIStyle* ResolvedStyle = Reference->GetResolvedStyle(bManagedStyle ? NULL : ActiveSkin, bChanged);
	UUIStyle_Data* StyleData = ResolvedStyle->GetStyleForState(CurrentMenuState);
	if (UUIStyle_Combo* Combo = Cast<UUIStyle_Combo>(StyleData))
	{
		StyleData = Combo->ImageStyle.GetStyleData();
	}
	return Cast<UUIStyle_Image>(StyleData);
}

void UUIComp_DrawImage::ApplyImageStyle(UUIStyle_Image* Style)
{
	FUICombinedStyleData StyleData;
	StyleData.Initialize(Style, TRUE);
	StyleCustomization.Apply(StyleData);
	ImageRef->ImageStyleData = StyleData;
}

void UUIComp_DrawImage::SetImage(USurface* NewImage)
{
	const UBOOL bCreateTexture = ImageRef == NULL;
	if (bCreateTexture)
	{
		Modify(FALSE);
		const EObjectFlags ImageFlags = RF_Transactional
			| (GetFlags() & (RF_Public | RF_Transient | RF_ArchetypeObject));
		ImageRef = ConstructObject<UUITexture>(UUITexture::StaticClass(), this, NAME_None, ImageFlags);
	}
	ImageRef->Modify(FALSE);
	ImageRef->ImageTexture = NewImage;
	if (bCreateTexture && HasCustomImageStyle(NULL))
	{
		if (UUIStyle_Image* Style = GetAppliedImageStyle())
		{
			ApplyImageStyle(Style);
		}
	}
}

void UUIComp_DrawImage::RenderWidgetImage(UUIObject& Widget, FCanvas* Canvas)
{
	FRenderParameters Parameters{};
	Parameters.DrawX = Widget.RenderBounds[UIFACE_Left];
	Parameters.DrawY = Widget.RenderBounds[UIFACE_Top];
	Parameters.DrawXL = Widget.RenderBounds[UIFACE_Right] - Parameters.DrawX;
	Parameters.DrawYL = Widget.RenderBounds[UIFACE_Bottom] - Parameters.DrawY;
	Parameters.Scaling = FVector2D(1.f, 1.f);
	Parameters.TextAlignment[UIORIENT_Horizontal] = UIALIGN_Default;
	Parameters.TextAlignment[UIORIENT_Vertical] = UIALIGN_Default;
	Parameters.ImageExtent = FVector2D(0.f, 0.f);
	Parameters.DrawCoords = FTextureCoordinates(0.f, 0.f, 0.f, 0.f);
	Parameters.SpacingAdjust = FVector2D(0.f, 0.f);
	Parameters.ViewportHeight = Widget.GetViewportHeight();
	Parameters.ForcedColor = FLinearColor(0.f, 0.f, 0.f, 0.f);
	RenderComponent(Canvas, Parameters);
}

void UUIComp_DrawImage::RenderComponent(FCanvas* Canvas, FRenderParameters Parameters)
{
	if (ImageRef && Canvas)
	{
		FLOAT FadeOpacity;
		if (UpdateFade(FadeOpacity))
		{
			SetOpacity(FadeOpacity);
		}
		if (StyleCustomization.bOverrideCoordinates)
		{
			Parameters.DrawCoords = StyleCustomization.Coordinates;
		}
		Parameters.bForcePixelAlignment = !bDisablePixelAligning;
		ImageRef->Render_Texture(Canvas, Parameters);
	}
}

USurface* UUIComp_DrawImage::GetImage() const
{
	return ImageRef ? ImageRef->ImageTexture : NULL;
}

void UUIComp_DrawImage::RefreshImageStyle()
{
	if (!ImageRef)
	{
		SetImage(NULL);
	}
	else if (UUIStyle_Image* Style = GetAppliedImageStyle())
	{
		ApplyImageStyle(Style);
	}
}

void UUIComp_DrawImage::SetCoordinates(const FTextureCoordinates& NewCoordinates)
{
	const FTextureCoordinates& Coordinates = StyleCustomization.Coordinates;
	const UBOOL bChanged = !StyleCustomization.bOverrideCoordinates ||
		Coordinates.U != NewCoordinates.U || Coordinates.V != NewCoordinates.V ||
		Coordinates.UL != NewCoordinates.UL || Coordinates.VL != NewCoordinates.VL;
	StyleCustomization.Coordinates = NewCoordinates;
	StyleCustomization.bOverrideCoordinates = TRUE;
	if (bChanged)
	{
		RefreshImageStyle();
	}
}

void UUIComp_DrawImage::SetColor(const FLinearColor& NewColor)
{
	const UBOOL bChanged = !StyleCustomization.bOverrideDrawColor || StyleCustomization.DrawColor != NewColor;
	StyleCustomization.DrawColor = NewColor;
	StyleCustomization.bOverrideDrawColor = TRUE;
	if (bChanged)
	{
		RefreshImageStyle();
	}
}

void UUIComp_DrawImage::SetOpacity(FLOAT NewOpacity)
{
	const UBOOL bChanged = !StyleCustomization.bOverrideOpacity || StyleCustomization.Opacity != NewOpacity;
	StyleCustomization.Opacity = NewOpacity;
	StyleCustomization.bOverrideOpacity = TRUE;
	if (bChanged)
	{
		RefreshImageStyle();
	}
}

void UUIComp_DrawImage::SetPadding(FLOAT HorizontalPadding, FLOAT VerticalPadding)
{
	const FLOAT UnchangedPadding = -1.f;
	const FLOAT PaddingByAxis[] = { HorizontalPadding, VerticalPadding };
	UBOOL bChanged = FALSE;
	for (INT Axis = 0; Axis < ARRAY_COUNT(PaddingByAxis); ++Axis)
	{
		if (PaddingByAxis[Axis] != UnchangedPadding)
		{
			bChanged |= !StyleCustomization.bOverridePadding || StyleCustomization.Padding[Axis] != PaddingByAxis[Axis];
			StyleCustomization.Padding[Axis] = PaddingByAxis[Axis];
			StyleCustomization.bOverridePadding = TRUE;
		}
	}
	if (bChanged)
	{
		RefreshImageStyle();
	}
}

void UUIComp_DrawImage::SetFormatting(EUIOrientation Orientation, const FUIImageAdjustmentData& NewFormattingData)
{
	const UBOOL bChanged = !StyleCustomization.bOverrideFormatting ||
		!(StyleCustomization.Formatting[Orientation] == NewFormattingData);
	StyleCustomization.Formatting[Orientation] = NewFormattingData;
	StyleCustomization.bOverrideFormatting = TRUE;
	if (bChanged)
	{
		RefreshImageStyle();
	}
}

void UUIComp_DrawImage::DisableCustomCoordinates()
{
	if (StyleCustomization.bOverrideCoordinates)
	{
		StyleCustomization.bOverrideCoordinates = FALSE;
		RefreshImageStyle();
	}
}

void UUIComp_DrawImage::DisableCustomColor()
{
	if (StyleCustomization.bOverrideDrawColor)
	{
		StyleCustomization.bOverrideDrawColor = FALSE;
		RefreshImageStyle();
	}
}

void UUIComp_DrawImage::DisableCustomOpacity()
{
	if (StyleCustomization.bOverrideOpacity)
	{
		StyleCustomization.bOverrideOpacity = FALSE;
		RefreshImageStyle();
	}
}

void UUIComp_DrawImage::DisableCustomPadding()
{
	if (StyleCustomization.bOverridePadding)
	{
		StyleCustomization.bOverridePadding = FALSE;
		RefreshImageStyle();
	}
}

void UUIComp_DrawImage::DisableCustomFormatting()
{
	if (StyleCustomization.bOverrideFormatting)
	{
		StyleCustomization.bOverrideFormatting = FALSE;
		RefreshImageStyle();
	}
}

UBOOL UUIComp_DrawImage::NotifyResolveStyle(UUISkin* ActiveSkin, UBOOL bClearExistingValue,
	UUIState* CurrentMenuState, FName StylePropertyName)
{
	static const FName ImageStyleName(TEXT("ImageStyle"));
	if (StylePropertyName != NAME_None && StylePropertyName != ImageStyleName)
	{
		return FALSE;
	}
	if (!ImageRef)
	{
		SetImage(NULL);
	}
	if (!ImageRef)
	{
		return FALSE;
	}

	ApplyImageStyle(GetAppliedImageStyle(CurrentMenuState, ActiveSkin, bClearExistingValue));
	return TRUE;
}

namespace
{
UBOOL IsImageReferenceProperty(const UProperty* Property)
{
	static const FName ImageRefName(TEXT("ImageRef"));
	return Property->GetOuter() == UUIComp_DrawImage::StaticClass() && Property->GetFName() == ImageRefName;
}
}

UBOOL UUIComp_DrawImage::IsCustomPropertyValueIdentical(UProperty* InProperty,
	const union UPropertyValue& NewPropertyValue, INT)
{
	return IsImageReferenceProperty(InProperty) && NewPropertyValue.ObjectValue == (ImageRef ? ImageRef->ImageTexture : NULL);
}

UBOOL UUIComp_DrawImage::EditorSetPropertyValue(UProperty* InProperty,
	const union UPropertyValue& PropertyValue, INT)
{
	if (!IsImageReferenceProperty(InProperty))
	{
		return FALSE;
	}

	SetImage(Cast<USurface>(PropertyValue.ObjectValue));
	return TRUE;
}

void UUIComp_DrawImage::execNotifyResolveStyle(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(UUISkin, ActiveSkin);
	P_GET_UBOOL(bClearExistingValue);
	P_GET_OBJECT_OPTX(UUIState, CurrentMenuState, NULL);
	P_GET_NAME_OPTX(StylePropertyName, NAME_None);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = NotifyResolveStyle(ActiveSkin, bClearExistingValue, CurrentMenuState, StylePropertyName);
}

void UUIComp_DrawImage::execSetStyleResolverTag(FFrame& Stack, RESULT_DECL)
{
	P_GET_NAME(NewResolverTag);
	P_FINISH;
	*static_cast<UBOOL*>(Result) = SetStyleResolverTag(NewResolverTag);
}

void UUIComp_DrawImage::execGetStyleResolverTag(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<FName*>(Result) = GetStyleResolverTag();
}

void UUIComp_DrawImage::execGetImage(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	*static_cast<USurface**>(Result) = GetImage();
}

void UUIComp_DrawImage::execDisableCustomFormatting(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	DisableCustomFormatting();
}

void UUIComp_DrawImage::execDisableCustomPadding(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	DisableCustomPadding();
}

void UUIComp_DrawImage::execDisableCustomOpacity(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	DisableCustomOpacity();
}

void UUIComp_DrawImage::execDisableCustomColor(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	DisableCustomColor();
}

void UUIComp_DrawImage::execDisableCustomCoordinates(FFrame& Stack, RESULT_DECL)
{
	P_FINISH;
	DisableCustomCoordinates();
}

void UUIComp_DrawImage::execSetFormatting(FFrame& Stack, RESULT_DECL)
{
	P_GET_BYTE(Orientation);
	P_GET_STRUCT(FUIImageAdjustmentData, NewFormattingData);
	P_FINISH;
	SetFormatting(static_cast<EUIOrientation>(Orientation), NewFormattingData);
}

void UUIComp_DrawImage::execSetPadding(FFrame& Stack, RESULT_DECL)
{
	P_GET_FLOAT(HorizontalPadding);
	P_GET_FLOAT(VerticalPadding);
	P_FINISH;
	SetPadding(HorizontalPadding, VerticalPadding);
}

void UUIComp_DrawImage::execSetOpacity(FFrame& Stack, RESULT_DECL)
{
	P_GET_FLOAT(NewOpacity);
	P_FINISH;
	SetOpacity(NewOpacity);
}

void UUIComp_DrawImage::execSetColor(FFrame& Stack, RESULT_DECL)
{
	P_GET_STRUCT(FLinearColor, NewColor);
	P_FINISH;
	SetColor(NewColor);
}

void UUIComp_DrawImage::execSetCoordinates(FFrame& Stack, RESULT_DECL)
{
	P_GET_STRUCT(FTextureCoordinates, NewCoordinates);
	P_FINISH;
	SetCoordinates(NewCoordinates);
}

void UUIComp_DrawImage::execSetImage(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT(USurface, NewImage);
	P_FINISH;
	SetImage(NewImage);
}

void UUIComp_DrawImage::execGetAppliedImageStyle(FFrame& Stack, RESULT_DECL)
{
	P_GET_OBJECT_OPTX(UUIState, DesiredMenuState, NULL);
	P_FINISH;
	*static_cast<UUIStyle_Image**>(Result) = GetAppliedImageStyle(DesiredMenuState);
}

namespace
{
struct FDrawNativeEntry
{
	const TCHAR* Name;
	Native Function;
};

template<SIZE_T Count>
const Native* FindDrawNative(const TCHAR* Name, const FDrawNativeEntry (&Entries)[Count])
{
	for (const FDrawNativeEntry& Entry : Entries)
	{
		if (appStrcmp(Name, Entry.Name) == 0)
		{
			return &Entry.Function;
		}
	}
	return NULL;
}

const Native* FindDrawComponentsNative(const TCHAR* Name)
{
	static const FDrawNativeEntry Entries[] =
	{
		{ TEXT("intUUIComp_DrawComponentsexecResetFade"), static_cast<Native>(&UUIComp_DrawComponents::execResetFade) },
		{ TEXT("intUUIComp_DrawComponentsexecPulse"), static_cast<Native>(&UUIComp_DrawComponents::execPulse) },
		{ TEXT("intUUIComp_DrawComponentsexecFade"), static_cast<Native>(&UUIComp_DrawComponents::execFade) },
	};
	return FindDrawNative(Name, Entries);
}

const Native* FindDrawImageNative(const TCHAR* Name)
{
	static const FDrawNativeEntry Entries[] =
	{
		{ TEXT("intUUIComp_DrawImageexecNotifyResolveStyle"), static_cast<Native>(&UUIComp_DrawImage::execNotifyResolveStyle) },
		{ TEXT("intUUIComp_DrawImageexecSetStyleResolverTag"), static_cast<Native>(&UUIComp_DrawImage::execSetStyleResolverTag) },
		{ TEXT("intUUIComp_DrawImageexecGetStyleResolverTag"), static_cast<Native>(&UUIComp_DrawImage::execGetStyleResolverTag) },
		{ TEXT("intUUIComp_DrawImageexecGetImage"), static_cast<Native>(&UUIComp_DrawImage::execGetImage) },
		{ TEXT("intUUIComp_DrawImageexecDisableCustomFormatting"), static_cast<Native>(&UUIComp_DrawImage::execDisableCustomFormatting) },
		{ TEXT("intUUIComp_DrawImageexecDisableCustomPadding"), static_cast<Native>(&UUIComp_DrawImage::execDisableCustomPadding) },
		{ TEXT("intUUIComp_DrawImageexecDisableCustomOpacity"), static_cast<Native>(&UUIComp_DrawImage::execDisableCustomOpacity) },
		{ TEXT("intUUIComp_DrawImageexecDisableCustomColor"), static_cast<Native>(&UUIComp_DrawImage::execDisableCustomColor) },
		{ TEXT("intUUIComp_DrawImageexecDisableCustomCoordinates"), static_cast<Native>(&UUIComp_DrawImage::execDisableCustomCoordinates) },
		{ TEXT("intUUIComp_DrawImageexecSetFormatting"), static_cast<Native>(&UUIComp_DrawImage::execSetFormatting) },
		{ TEXT("intUUIComp_DrawImageexecSetPadding"), static_cast<Native>(&UUIComp_DrawImage::execSetPadding) },
		{ TEXT("intUUIComp_DrawImageexecSetOpacity"), static_cast<Native>(&UUIComp_DrawImage::execSetOpacity) },
		{ TEXT("intUUIComp_DrawImageexecSetColor"), static_cast<Native>(&UUIComp_DrawImage::execSetColor) },
		{ TEXT("intUUIComp_DrawImageexecSetCoordinates"), static_cast<Native>(&UUIComp_DrawImage::execSetCoordinates) },
		{ TEXT("intUUIComp_DrawImageexecSetImage"), static_cast<Native>(&UUIComp_DrawImage::execSetImage) },
		{ TEXT("intUUIComp_DrawImageexecGetAppliedImageStyle"), static_cast<Native>(&UUIComp_DrawImage::execGetAppliedImageStyle) },
	};
	return FindDrawNative(Name, Entries);
}
}

void InitializeRetailUIComp_DrawComponentsRegistrant(INT& Lookup)
{
	UUIComp_DrawComponents::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindDrawComponentsNative);
}

void InitializeRetailUIComp_DrawImageRegistrant(INT& Lookup)
{
	UUIComp_DrawImage::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindDrawImageNative);
}

#endif
