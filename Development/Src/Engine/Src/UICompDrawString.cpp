#include "EnginePrivate.h"
#include "UICompDrawString.h"
#include "UnCoreNative.h"
#include "UIString.h"
#include "UIScene.h"
#include "UIState.h"
#include "UIStyle.h"

#if UE3_RETAIL_TD
IMPLEMENT_CLASS(UUIComp_DrawString)

static_assert(sizeof(UUIComp_DrawString) == 0x16c);
static_assert(offsetof(UUIComp_DrawString, SubscriberOwner) == 0x70);
static_assert(offsetof(UUIComp_DrawString, ValueString) == 0x80);
static_assert(offsetof(UUIComp_DrawString, StringStyle) == 0x13c);
namespace
{
FLOAT GetAutoSizePadding(const FAutoSizeData& AutoSize, UUIScreenObject* Owner,
	EUIOrientation Orientation, INT Side)
{
	if (!AutoSize.bAutoSizeEnabled)
	{
		return 0.f;
	}
	const FUIScreenValue_Extent Extent = { AutoSize.Padding.Value[Side],
		static_cast<EUIExtentEvalType>(AutoSize.Padding.EvalType[Side]), Orientation };
	return Extent.GetValue(Owner);
}

void ApplyTextSubregion(const FUIRenderingSubregion& Subregion, UUIScreenObject* Owner,
	FLOAT& Origin, FLOAT& Span)
{
	if (!Subregion.bSubregionEnabled)
	{
		return;
	}

	const FLOAT FarEdge = Origin + Span;
	FLOAT ClampedSize = Subregion.ClampRegionSize.GetValue(Owner);
	if (!ClampedSize || ClampedSize > Span)
	{
		ClampedSize = Span;
	}
	switch (Subregion.ClampRegionAlignment)
	{
	case UIALIGN_Center:
		Origin += (Span - ClampedSize) * 0.5f;
		break;
	case UIALIGN_Right:
		Origin += Span - ClampedSize;
		break;
	case UIALIGN_Default:
		Origin += Subregion.ClampRegionOffset.GetValue(Owner);
		break;
	default:
		break;
	}
	Span = Min(ClampedSize, FarEdge - Origin);
}

void AlignTextAxis(EUIAlignment Alignment, FLOAT Origin, FLOAT Size, FLOAT PaddingNear,
	FLOAT PaddingFar, FLOAT OriginalFar, FLOAT TextSize, FLOAT& OutOrigin, FLOAT& OutSize)
{
	const FLOAT PaddedOrigin = Origin + PaddingNear;
	const FLOAT PaddedSize = Size - PaddingNear - PaddingFar;
	switch (Alignment)
	{
	case UIALIGN_Left:
		OutOrigin = PaddedOrigin;
		OutSize = PaddedSize;
		break;
	case UIALIGN_Center:
		OutOrigin = PaddedOrigin + (PaddedSize - TextSize) * 0.5f;
		OutSize = TextSize;
		break;
	case UIALIGN_Right:
		OutOrigin = OriginalFar - PaddingFar - TextSize;
		OutSize = TextSize;
		break;
	default:
		break;
	}
}
}

void UUIComp_DrawString::InitializeComponent(const TScriptInterface<IUIDataStoreSubscriber>& InSubscriber)
{
	SubscriberOwner = InSubscriber;
	if (!ValueString)
	{
		if (!StringClass)
		{
			StringClass = UUIString::StaticClass();
		}
		const EObjectFlags InheritedFlags = GetFlags() & (RF_ArchetypeObject | RF_Public | RF_Transient);
		ValueString = ConstructObject<UUIString>(StringClass, GetOuterUUIObject(), NAME_None, InheritedFlags);
	}
}

void UUIComp_DrawString::GetResolvedDataStores(TArray<UUIDataStore*>& OutBoundDataStores) const
{
	if (ValueString)
	{
		ValueString->GetResolvedDataStores(OutBoundDataStores);
	}
}

FString UUIComp_DrawString::GetValue(UBOOL bProcessed) const
{
	return ValueString ? ValueString->GetValue(bProcessed) : FString();
}

void UUIComp_DrawString::SetValue(const FString& Value)
{
	if (!ValueString)
	{
		return;
	}
	TArray<UUIDataStore*> PreviousStores;
	GetResolvedDataStores(PreviousStores);
	ValueString->SetValue(Value, bIgnoreMarkup);
	TArray<UUIDataStore*> CurrentStores;
	GetResolvedDataStores(CurrentStores);
	if (SubscriberOwner.GetObject() && SubscriberOwner.GetInterface())
	{
		for (INT Index = 0; Index < PreviousStores.Num(); ++Index)
		{
			if (!CurrentStores.ContainsItem(PreviousStores(Index)))
			{
				PreviousStores(Index)->eventSubscriberDetached(SubscriberOwner);
			}
		}
		for (INT Index = 0; Index < CurrentStores.Num(); ++Index)
		{
			CurrentStores(Index)->eventSubscriberAttached(SubscriberOwner);
		}
	}
	RequestFormatting(FALSE, TRUE, FALSE, FALSE);
}

void UUIComp_DrawString::RequestFormatting(UBOOL bDocking, UBOOL bPositions, UBOOL bNavigation, UBOOL bWidgetStyles)
{
	bReapplyFormatting = TRUE;
	if (UUIScene* Scene = GetOuterUUIObject()->GetScene())
	{
		Scene->RequestSceneUpdate(bDocking, bPositions, bNavigation, bWidgetStyles);
	}
}

FLOAT ClampAutoSizeExtent(const FAutoSizeData& AutoSize, UUIObject* Owner, EUIOrientation Orientation, FLOAT Size)
{
	constexpr DOUBLE ActiveConstraint = 0.0001;
	const FUIScreenValue_Extent Minimum = { AutoSize.Extent.Value[0],
		static_cast<EUIExtentEvalType>(AutoSize.Extent.EvalType[0]), Orientation };
	const FUIScreenValue_Extent Maximum = { AutoSize.Extent.Value[1],
		static_cast<EUIExtentEvalType>(AutoSize.Extent.EvalType[1]), Orientation };
	const FLOAT MinExtent = Minimum.GetValue(Owner);
	const FLOAT MaxExtent = Maximum.GetValue(Owner);
	if (MinExtent > ActiveConstraint)
	{
		Size = Max(Size, MinExtent);
	}
	if (MaxExtent > ActiveConstraint)
	{
		Size = Min(Size, MaxExtent);
	}
	return Size;
}

UBOOL UUIComp_DrawString::GetFormattingRegion(EUIWidgetFace, FRenderParameters& OutParameters)
{
	UUIObject* Owner = GetOuterUUIObject();
	if (!Owner->IsInitialized())
	{
		return FALSE;
	}

	const EUIWidgetFace Near[2] = { UIFACE_Left, UIFACE_Top };
	const EUIWidgetFace Far[2] = { UIFACE_Right, UIFACE_Bottom };
	UUIScene* Scene = Owner->GetScene();
	FVector2D ViewportOrigin(0.f, 0.f);
	FVector2D ViewportSize(Owner->GetViewportWidth(), Owner->GetViewportHeight());
	if (Scene && Scene->SceneClient)
	{
		Scene->SceneClient->GetViewportOffset(Scene, ViewportOrigin);
		Scene->SceneClient->GetViewportSize(Scene, ViewportSize);
	}

	FUICombinedStyleData Style;
	GetFinalStringStyle(Style);
	const FLOAT PaddingScale = Owner->GetResolutionScale(Style.DrawFont);
	constexpr FLOAT ViewportHeightFromWidth = 0.5624999403953552f;
	OutParameters.ViewportHeight = ViewportSize.X * ViewportHeightFromWidth;

	FLOAT Origin[2];
	FLOAT Span[2];
	for (INT Index = 0; Index < 2; ++Index)
	{
		const EUIOrientation Axis = static_cast<EUIOrientation>(Index);
		const FAutoSizeData& AutoSize = AutoSizeParameters[Axis];
		const UBOOL bNearDocked = Owner->DockTargets.TargetFace[Near[Axis]] < UIFACE_MAX;
		const UBOOL bFarDocked = Owner->DockTargets.TargetFace[Far[Axis]] < UIFACE_MAX;
		const EUIWidgetFace Anchor = bFarDocked && !bNearDocked ? Far[Axis] : Near[Axis];
		const EUIWidgetFace Other = Anchor == Near[Axis] ? Far[Axis] : Near[Axis];
		if (!Owner->IsPositionCurrent(Anchor, Owner)
			|| ((!AutoSize.bAutoSizeEnabled || (bNearDocked && bFarDocked)) && !Owner->IsPositionCurrent(Other, Owner)))
		{
			return FALSE;
		}

		Origin[Axis] = Owner->RenderBounds[Near[Axis]];
		Span[Axis] = Owner->RenderBounds[Far[Axis]] - Origin[Axis];
		ApplyTextSubregion(ClampRegion[Axis], Owner, Origin[Axis], Span[Axis]);

		const FLOAT NearPadding = Padding[Near[Axis]] + Style.TextPadding[Axis] * PaddingScale
			+ GetAutoSizePadding(AutoSize, Owner, Axis, 0);
		const FLOAT FarPadding = Padding[Far[Axis]] + Style.TextPadding[Axis] * PaddingScale
			+ GetAutoSizePadding(AutoSize, Owner, Axis, 1);
		Origin[Axis] += NearPadding;
		if (AutoSize.bAutoSizeEnabled)
		{
			if (!bNearDocked || !bFarDocked)
			{
				if (!bFarDocked)
				{
					Span[Axis] = (Axis == UIORIENT_Horizontal ? ViewportSize.X : ViewportSize.Y)
						- Owner->RenderBounds[Near[Axis]];
				}
				else
				{
					Origin[Axis] = Axis == UIORIENT_Horizontal ? ViewportOrigin.X : ViewportOrigin.Y;
					Span[Axis] = Owner->RenderBounds[Far[Axis]] - Origin[Axis];
				}
			}
			Span[Axis] = ClampAutoSizeExtent(AutoSize, Owner, Axis, Span[Axis]);
		}
		Span[Axis] -= NearPadding + FarPadding;
	}
	OutParameters.DrawX = Origin[UIORIENT_Horizontal];
	OutParameters.DrawY = Origin[UIORIENT_Vertical];
	OutParameters.DrawXL = Span[UIORIENT_Horizontal];
	OutParameters.DrawYL = OutParameters.DrawY + Span[UIORIENT_Vertical];
	OutParameters.Scaling = ValueString->StringStyleData.TextScale;
	OutParameters.SpacingAdjust = ValueString->StringStyleData.TextSpacingAdjust;
	return TRUE;
}

void UUIComp_DrawString::UpdateOwnerBounds(const FRenderParameters&)
{
	UUIObject* Owner = GetOuterUUIObject();
	FUICombinedStyleData Style;
	GetFinalStringStyle(Style);
	constexpr FLOAT ViewportPaddingScale = 0.0007324217585846782f;
	const FLOAT PaddingScale = Owner->GetViewportWidth() * ViewportPaddingScale;

	const EUIWidgetFace Near[2] = { UIFACE_Left, UIFACE_Top };
	const EUIWidgetFace Far[2] = { UIFACE_Right, UIFACE_Bottom };
	UBOOL bChanged = FALSE;
	for (INT Index = UIORIENT_Vertical; Index >= UIORIENT_Horizontal; --Index)
	{
		const EUIOrientation Axis = static_cast<EUIOrientation>(Index);
		const FAutoSizeData& AutoSize = AutoSizeParameters[Axis];
		if (AutoSize.bAutoSizeEnabled)
		{
			const FLOAT StringExtent = Axis == UIORIENT_Horizontal ? ValueString->StringExtent.X : ValueString->StringExtent.Y;
			const FLOAT Extent = StringExtent + Padding[Near[Axis]] + Padding[Far[Axis]]
				+ 2.f * Style.TextPadding[Axis] * PaddingScale
				+ GetAutoSizePadding(AutoSize, Owner, Axis, 0)
				+ GetAutoSizePadding(AutoSize, Owner, Axis, 1);
			bChanged |= Owner->SetAutoSizedExtent(Axis, ClampAutoSizeExtent(AutoSize, Owner, Axis, Extent));
		}
	}

	if (bChanged)
	{
		Owner->NotifyPositionChanged();
	}
}

void UUIComp_DrawString::ApplyFormatting(EUIWidgetFace ResolvedFace)
{
	if (!bReapplyFormatting || !ValueString)
	{
		return;
	}

	FRenderParameters Parameters{};
	Parameters.Scaling = FVector2D(1.f, 1.f);
	Parameters.TextAlignment[UIORIENT_Horizontal] = UIALIGN_Default;
	Parameters.TextAlignment[UIORIENT_Vertical] = UIALIGN_Default;
	if (GetFormattingRegion(ResolvedFace, Parameters))
	{
		bReapplyFormatting = FALSE;
		ValueString->FormatString(Parameters, bIgnoreMarkup);
		UpdateOwnerBounds(Parameters);
	}
}

void UUIComp_DrawString::RenderString(FCanvas* Canvas)
{
	if (!ValueString)
	{
		return;
	}
	if (ValueString->Nodes.Num() && ValueString->StringExtent.X == 0.f
		&& ValueString->StringExtent.Y == 0.f && ValueString->GetValue(TRUE).Len())
	{
		RequestFormatting(FALSE, TRUE, FALSE, FALSE);
		return;
	}

	FLOAT FadeOpacity;
	if (UpdateFade(FadeOpacity))
	{
		const UBOOL bChanged = !TextStyleCustomization.bOverrideOpacity
			|| TextStyleCustomization.Opacity != FadeOpacity;
		TextStyleCustomization.Opacity = FadeOpacity;
		TextStyleCustomization.bOverrideOpacity = TRUE;
		if (bChanged)
		{
			RefreshStringStyle();
		}
	}

	FUICombinedStyleData Style;
	GetFinalStringStyle(Style);
	UUIObject* Owner = GetOuterUUIObject();
	const FLOAT ViewportHeight = Owner->GetViewportWidth() * 0.5624999403953552f;
	const FLOAT PaddingScale = ViewportHeight * (1.f / 768.f);
	const FLOAT StylePaddingX = Style.TextPadding[UIORIENT_Horizontal] * PaddingScale;
	const FLOAT StylePaddingY = Style.TextPadding[UIORIENT_Vertical] * PaddingScale;

	FLOAT Left = Owner->RenderBounds[UIFACE_Left];
	FLOAT Top = Owner->RenderBounds[UIFACE_Top];
	FLOAT Width = Owner->RenderBounds[UIFACE_Right] - Left;
	FLOAT Height = Owner->RenderBounds[UIFACE_Bottom] - Top;
	ApplyTextSubregion(ClampRegion[UIORIENT_Horizontal], Owner, Left, Width);
	ApplyTextSubregion(ClampRegion[UIORIENT_Vertical], Owner, Top, Height);

	const FLOAT LeftPadding = Padding[UIFACE_Left] + StylePaddingX
		+ GetAutoSizePadding(AutoSizeParameters[UIORIENT_Horizontal], Owner, UIORIENT_Horizontal, 0);
	const FLOAT RightPadding = Padding[UIFACE_Right] + StylePaddingX
		+ GetAutoSizePadding(AutoSizeParameters[UIORIENT_Horizontal], Owner, UIORIENT_Horizontal, 1);
	const FLOAT TopPadding = Padding[UIFACE_Top] + StylePaddingY
		+ GetAutoSizePadding(AutoSizeParameters[UIORIENT_Vertical], Owner, UIORIENT_Vertical, 0);
	const FLOAT BottomPadding = Padding[UIFACE_Bottom] + StylePaddingX
		+ GetAutoSizePadding(AutoSizeParameters[UIORIENT_Vertical], Owner, UIORIENT_Vertical, 1);

	FRenderParameters Parameters{};
	Parameters.Scaling = Style.TextScale;
	Parameters.TextAlignment[UIORIENT_Horizontal] = Style.TextAlignment[UIORIENT_Horizontal];
	Parameters.TextAlignment[UIORIENT_Vertical] = Style.TextAlignment[UIORIENT_Vertical];
	Parameters.ImageExtent = FVector2D(0.f, 0.f);
	Parameters.DrawCoords = FTextureCoordinates(0.f, 0.f, 0.f, 0.f);
	Parameters.SpacingAdjust = Style.TextSpacingAdjust;
	Parameters.ViewportHeight = ViewportHeight;
	Parameters.bForcePixelAlignment = !bDisablePixelAligning;
	Parameters.ForcedColor = FLinearColor(0.f, 0.f, 0.f, 0.f);

	AlignTextAxis(static_cast<EUIAlignment>(Parameters.TextAlignment[UIORIENT_Horizontal]),
		Left, Width, LeftPadding, RightPadding, Owner->RenderBounds[UIFACE_Right],
		ValueString->StringExtent.X, Parameters.DrawX, Parameters.DrawXL);
	AlignTextAxis(static_cast<EUIAlignment>(Parameters.TextAlignment[UIORIENT_Vertical]),
		Top, Height, TopPadding, BottomPadding, Owner->RenderBounds[UIFACE_Bottom],
		ValueString->StringExtent.Y, Parameters.DrawY, Parameters.DrawYL);
	RenderFormattedString(Canvas, Parameters);
}

void UUIComp_DrawString::RenderFormattedString(FCanvas* Canvas, FRenderParameters& Parameters)
{
	ValueString->Render(Canvas, Parameters);
}

UBOOL UUIComp_DrawString::SetStyleResolverTag(FName NewResolverTag)
{
	const UBOOL bChanged = StyleResolverTag != NewResolverTag;
	StyleResolverTag = NewResolverTag;
	return bChanged;
}

UUIStyle_Combo* UUIComp_DrawString::GetAppliedStringStyle(UUIState* CurrentState,
	UUISkin* Skin, UBOOL bClearExistingValue)
{
	UUIObject& Owner = *GetOuterUUIObject();
	if (!CurrentState)
	{
		CurrentState = Owner.GetCurrentState(INDEX_NONE);
	}
	const UBOOL bManaged = Owner.HasManagedStyle();
	FUIStyleReference* Reference = &Owner.PrimaryStyle;
	if (StringStyle.ResolvedStyle || (Skin &&
		(StringStyle.AssignedStyleID.IsValid() || StringStyle.GetDefaultStyleTag(Skin) != NAME_None)))
	{
		Reference = &StringStyle;
		if (bClearExistingValue && !bManaged)
		{
			Reference->ResolvedStyle = NULL;
		}
	}

	UBOOL bChanged;
	UUIStyle* Style = Reference->GetResolvedStyle(bManaged ? NULL : Skin, bChanged);
	return Style ? Cast<UUIStyle_Combo>(Style->GetStyleForState(CurrentState)) : NULL;
}

void UUIComp_DrawString::ApplyStyleOverrides(FUICombinedStyleData& Style) const
{
	const FUITextStyleOverride& Overrides = TextStyleCustomization;
	if (Overrides.bOverrideDrawColor)
	{
		Style.TextColor = Overrides.DrawColor;
	}
	if (Overrides.bOverrideOpacity)
	{
		Style.TextColor.A *= Overrides.Opacity;
	}
	if (Overrides.bOverrideDrawFont)
	{
		Style.DrawFont = Overrides.DrawFont;
	}
	if (Overrides.bOverrideAttributes)
	{
		Style.TextAttributes = Overrides.TextAttributes;
	}
	if (Overrides.bOverrideClipMode)
	{
		Style.TextClipMode = Overrides.ClipMode;
	}
	if (Overrides.bOverrideClipAlignment)
	{
		Style.TextClipAlignment = Overrides.ClipAlignment;
	}
	if (Overrides.bOverrideAutoScale)
	{
		Style.TextAutoScaling = Overrides.AutoScaling;
	}
	if (Overrides.bOverrideScale)
	{
		Style.TextScale = FVector2D(Overrides.DrawScale[0], Overrides.DrawScale[1]);
	}
	if (Overrides.bOverrideSpacingAdjust)
	{
		Style.TextSpacingAdjust = FVector2D(Overrides.SpacingAdjust[0], Overrides.SpacingAdjust[1]);
	}

	for (INT Axis = 0; Axis < ARRAY_COUNT(Style.TextAlignment); ++Axis)
	{
		if (Overrides.bOverrideAlignment)
		{
			Style.TextAlignment[Axis] = Overrides.TextAlignment[Axis];
		}
		if (Overrides.bOverridePadding)
		{
			Style.TextPadding[Axis] = Overrides.Padding[Axis];
		}
	}
}

UBOOL UUIComp_DrawString::GetFinalStringStyle(FUICombinedStyleData& OutStyle)
{
	UUIStyle_Combo* BaseStyle = GetAppliedStringStyle(NULL, NULL, FALSE);
	if (!BaseStyle)
	{
		return FALSE;
	}
	OutStyle.Initialize(BaseStyle, TRUE);
	ApplyStyleOverrides(OutStyle);
	return TRUE;
}

void UUIComp_DrawString::RefreshStringStyle()
{
	if (ValueString)
	{
		FUICombinedStyleData Style;
		Style.Initialize(GetAppliedStringStyle(NULL, NULL, FALSE), TRUE);
		ApplyStyleOverrides(Style);
		if (ValueString->SetStringStyle(Style))
		{
			RequestFormatting(FALSE, TRUE, FALSE, FALSE);
		}
	}
}

UBOOL UUIComp_DrawString::NotifyResolveStyle(UUISkin* ActiveSkin, UBOOL bClearExistingValue,
	UUIState* CurrentMenuState, FName StylePropertyName)
{
	static const FName StringStyleName(TEXT("StringStyle"));
	if (StylePropertyName == NAME_None || StylePropertyName == StringStyleName)
	{
		UUIStyle_Combo* BaseStyle = GetAppliedStringStyle(CurrentMenuState, ActiveSkin, bClearExistingValue);
		if (ValueString)
		{
			FUICombinedStyleData Style;
			Style.Initialize(BaseStyle, TRUE);
			ApplyStyleOverrides(Style);
			if (ValueString->SetStringStyle(Style))
			{
				RequestFormatting(FALSE, TRUE, FALSE, FALSE);
			}
		}
	}
	return FALSE;
}

void UUIComp_DrawString::SetAlignment(EUIOrientation Orientation, EUIAlignment Alignment)
{
	if (Orientation < UIORIENT_MAX && Alignment < UIALIGN_MAX)
	{
		const UBOOL bChanged = !TextStyleCustomization.bOverrideAlignment
			|| TextStyleCustomization.TextAlignment[Orientation] != Alignment;
		TextStyleCustomization.TextAlignment[Orientation] = Alignment;
		TextStyleCustomization.bOverrideAlignment = TRUE;
		if (bChanged)
		{
			RefreshStringStyle();
		}
	}
}
void UUIComp_DrawString::SetWrapMode(ETextClipMode NewClipMode)
{
	if (NewClipMode < CLIP_MAX &&
		(!TextStyleCustomization.bOverrideClipMode || TextStyleCustomization.ClipMode != NewClipMode))
	{
		TextStyleCustomization.ClipMode = NewClipMode;
		TextStyleCustomization.bOverrideClipMode = TRUE;
		RefreshStringStyle();
	}
}

void UUIComp_DrawString::eventEnableAutoSizing(EUIOrientation Orientation, UBOOL bShouldEnable)
{
	struct
	{
		BYTE Orientation;
		UBOOL bShouldEnable;
	} Parms = { Orientation, bShouldEnable };
	ProcessEvent(FindFunctionChecked(ENGINE_EnableAutoSizing), &Parms);
}

void UUIComp_DrawString::eventSetAutoSizePadding(EUIOrientation Orientation, FLOAT NearValue, FLOAT FarValue,
	EUIExtentEvalType NearScaleType, EUIExtentEvalType FarScaleType)
{
	struct
	{
		BYTE Orientation;
		FLOAT NearValue;
		FLOAT FarValue;
		BYTE NearScaleType;
		BYTE FarScaleType;
	} Parms = { Orientation, NearValue, FarValue, NearScaleType, FarScaleType };
	ProcessEvent(FindFunctionChecked(ENGINE_SetAutoSizePadding), &Parms);
}
#include "UICompDrawStringNative.inl"
#endif
