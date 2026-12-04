DECLARE_FUNCTION(UUIComp_DrawString::execSetValue)
{
	P_GET_STR(NewText);
	P_FINISH;
	SetValue(NewText);
}

DECLARE_FUNCTION(UUIComp_DrawString::execGetValue)
{
	P_GET_UBOOL_OPTX(bReturnProcessedText, TRUE);
	P_FINISH;
	*(FString*)Result = GetValue(bReturnProcessedText);
}

DECLARE_FUNCTION(UUIComp_DrawString::execRefreshValue)
{
	P_FINISH;
	SetValue(GetValue(FALSE));
}

DECLARE_FUNCTION(UUIComp_DrawString::execIsSubregionEnabled)
{
	P_GET_BYTE(Orientation);
	P_FINISH;
	*(UBOOL*)Result = ClampRegion[Orientation].bSubregionEnabled;
}

DECLARE_FUNCTION(UUIComp_DrawString::execGetSubregionSize)
{
	P_GET_BYTE(Orientation);
	P_GET_BYTE_OPTX(OutputType, UIEXTENTEVAL_Pixels);
	P_FINISH;
	*(FLOAT*)Result = ClampRegion[Orientation].ClampRegionSize.GetValue(GetOuterUUIObject(),
		static_cast<EUIExtentEvalType>(OutputType));
}

DECLARE_FUNCTION(UUIComp_DrawString::execGetSubregionOffset)
{
	P_GET_BYTE(Orientation);
	P_GET_BYTE_OPTX(OutputType, UIEXTENTEVAL_Pixels);
	P_FINISH;
	*(FLOAT*)Result = ClampRegion[Orientation].ClampRegionOffset.GetValue(GetOuterUUIObject(),
		static_cast<EUIExtentEvalType>(OutputType));
}

DECLARE_FUNCTION(UUIComp_DrawString::execGetSubregionAlignment)
{
	P_GET_BYTE(Orientation);
	P_FINISH;
	*(BYTE*)Result = ClampRegion[Orientation].ClampRegionAlignment;
}

DECLARE_FUNCTION(UUIComp_DrawString::execEnableSubregion)
{
	P_GET_BYTE(Orientation);
	P_GET_UBOOL_OPTX(bShouldEnable, TRUE);
	P_FINISH;
	if (ClampRegion[Orientation].bSubregionEnabled != !!bShouldEnable)
	{
		ClampRegion[Orientation].bSubregionEnabled = bShouldEnable;
		RequestFormatting(FALSE, TRUE, FALSE, FALSE);
	}
}

DECLARE_FUNCTION(UUIComp_DrawString::execSetSubregionSize)
{
	P_GET_BYTE(Orientation);
	P_GET_FLOAT(NewValue);
	P_GET_BYTE(EvalType);
	P_FINISH;
	FUIScreenValue_Extent& Extent = ClampRegion[Orientation].ClampRegionSize;
	UUIObject* Owner = GetOuterUUIObject();
	const EUIExtentEvalType InputType = static_cast<EUIExtentEvalType>(EvalType);
	if (Extent.GetValue(Owner, InputType) != NewValue)
	{
		const FUIScreenValue_Extent Input = { NewValue, InputType, static_cast<EUIOrientation>(Orientation) };
		Extent.Value = Input.GetValue(Owner, Extent.ScaleType);
		if (ClampRegion[Orientation].bSubregionEnabled)
		{
			RequestFormatting(FALSE, TRUE, FALSE, FALSE);
		}
	}
}

DECLARE_FUNCTION(UUIComp_DrawString::execSetSubregionOffset)
{
	P_GET_BYTE(Orientation);
	P_GET_FLOAT(NewValue);
	P_GET_BYTE(EvalType);
	P_FINISH;
	FUIScreenValue_Extent& Extent = ClampRegion[Orientation].ClampRegionOffset;
	UUIObject* Owner = GetOuterUUIObject();
	const EUIExtentEvalType InputType = static_cast<EUIExtentEvalType>(EvalType);
	if (Extent.GetValue(Owner, InputType) != NewValue)
	{
		const FUIScreenValue_Extent Input = { NewValue, InputType, static_cast<EUIOrientation>(Orientation) };
		Extent.Value = Input.GetValue(Owner, Extent.ScaleType);
		if (ClampRegion[Orientation].bSubregionEnabled)
		{
			RequestFormatting(FALSE, TRUE, FALSE, FALSE);
		}
	}
}

DECLARE_FUNCTION(UUIComp_DrawString::execSetSubregionAlignment)
{
	P_GET_BYTE(Orientation);
	P_GET_BYTE(NewValue);
	P_FINISH;
	if (ClampRegion[Orientation].ClampRegionAlignment != NewValue)
	{
		ClampRegion[Orientation].ClampRegionAlignment = static_cast<EUIAlignment>(NewValue);
		if (ClampRegion[Orientation].bSubregionEnabled)
		{
			RequestFormatting(FALSE, TRUE, FALSE, FALSE);
		}
	}
}

DECLARE_FUNCTION(UUIComp_DrawString::execSetColor)
{
	P_GET_STRUCT(FLinearColor, NewColor);
	P_FINISH;
	if (!TextStyleCustomization.bOverrideDrawColor || TextStyleCustomization.DrawColor != NewColor)
	{
		TextStyleCustomization.DrawColor = NewColor;
		TextStyleCustomization.bOverrideDrawColor = TRUE;
		RefreshStringStyle();
	}
}

DECLARE_FUNCTION(UUIComp_DrawString::execSetOpacity)
{
	P_GET_FLOAT(NewOpacity);
	P_FINISH;
	if (!TextStyleCustomization.bOverrideOpacity || TextStyleCustomization.Opacity != NewOpacity)
	{
		TextStyleCustomization.Opacity = NewOpacity;
		TextStyleCustomization.bOverrideOpacity = TRUE;
		RefreshStringStyle();
	}
}

DECLARE_FUNCTION(UUIComp_DrawString::execSetPadding)
{
	P_GET_FLOAT(HorizontalPadding);
	P_GET_FLOAT(VerticalPadding);
	P_FINISH;
	const FLOAT Values[2] = { HorizontalPadding, VerticalPadding };
	UBOOL bChanged = FALSE;
	for (INT Axis = UIORIENT_Horizontal; Axis < UIORIENT_MAX; ++Axis)
	{
		if (Values[Axis] != 0.f && (!TextStyleCustomization.bOverridePadding ||
			TextStyleCustomization.Padding[Axis] != Values[Axis]))
		{
			TextStyleCustomization.Padding[Axis] = Values[Axis];
			TextStyleCustomization.bOverridePadding = TRUE;
			bChanged = TRUE;
		}
	}
	if (bChanged)
	{
		RefreshStringStyle();
	}
}

DECLARE_FUNCTION(UUIComp_DrawString::execSetFont)
{
	P_GET_OBJECT(UFont, NewFont);
	P_FINISH;
	if (!TextStyleCustomization.bOverrideDrawFont || TextStyleCustomization.DrawFont != NewFont)
	{
		TextStyleCustomization.DrawFont = NewFont;
		TextStyleCustomization.bOverrideDrawFont = TRUE;
		RefreshStringStyle();
	}
}

DECLARE_FUNCTION(UUIComp_DrawString::execSetAttributes)
{
	P_GET_STRUCT(FUITextAttributes, NewAttributes);
	P_FINISH;
	const FUITextAttributes& Old = TextStyleCustomization.TextAttributes;
	if (!TextStyleCustomization.bOverrideAttributes || Old.Bold != NewAttributes.Bold
		|| Old.Italic != NewAttributes.Italic || Old.Underline != NewAttributes.Underline
		|| Old.Shadow != NewAttributes.Shadow || Old.Strikethrough != NewAttributes.Strikethrough)
	{
		TextStyleCustomization.TextAttributes = NewAttributes;
		TextStyleCustomization.bOverrideAttributes = TRUE;
		RefreshStringStyle();
	}
}

DECLARE_FUNCTION(UUIComp_DrawString::execSetAlignment)
{
	P_GET_BYTE(Orientation);
	P_GET_BYTE(NewAlignment);
	P_FINISH;
	SetAlignment(static_cast<EUIOrientation>(Orientation), static_cast<EUIAlignment>(NewAlignment));
}

DECLARE_FUNCTION(UUIComp_DrawString::execSetWrapMode)
{
	P_GET_BYTE(NewClipMode);
	P_FINISH;
	if (NewClipMode < CLIP_MAX)
	{
		if (!TextStyleCustomization.bOverrideClipMode || TextStyleCustomization.ClipMode != NewClipMode)
		{
			TextStyleCustomization.ClipMode = NewClipMode;
			TextStyleCustomization.bOverrideClipMode = TRUE;
			RefreshStringStyle();
		}
	}
}

DECLARE_FUNCTION(UUIComp_DrawString::execSetClipAlignment)
{
	P_GET_BYTE(NewClipAlignment);
	P_FINISH;
	if (NewClipAlignment < UIALIGN_MAX)
	{
		if (!TextStyleCustomization.bOverrideClipAlignment || TextStyleCustomization.ClipAlignment != static_cast<EUIAlignment>(NewClipAlignment))
		{
			TextStyleCustomization.ClipAlignment = static_cast<EUIAlignment>(NewClipAlignment);
			TextStyleCustomization.bOverrideClipAlignment = TRUE;
			RefreshStringStyle();
		}
	}
}

DECLARE_FUNCTION(UUIComp_DrawString::execSetAutoScaling)
{
	P_GET_BYTE(NewAutoScaleMode);
	P_GET_FLOAT_OPTX(NewMinScaleValue, -1.f);
	P_FINISH;
	if (NewAutoScaleMode < UIAUTOSCALE_MAX)
	{
		const FLOAT Minimum = NewMinScaleValue < 0.f ? TextStyleCustomization.AutoScaling.MinScale : NewMinScaleValue;
		if (!TextStyleCustomization.bOverrideAutoScale || TextStyleCustomization.AutoScaling.AutoScaleMode != NewAutoScaleMode
			|| TextStyleCustomization.AutoScaling.MinScale != Minimum)
		{
			TextStyleCustomization.AutoScaling = { Minimum, NewAutoScaleMode };
			TextStyleCustomization.bOverrideAutoScale = TRUE;
			RefreshStringStyle();
		}
	}
}

DECLARE_FUNCTION(UUIComp_DrawString::execSetScale)
{
	P_GET_BYTE(Orientation);
	P_GET_FLOAT(NewScale);
	P_FINISH;
	if (Orientation < UIORIENT_MAX)
	{
		if (!TextStyleCustomization.bOverrideScale || TextStyleCustomization.DrawScale[Orientation] != NewScale)
		{
			TextStyleCustomization.DrawScale[Orientation] = NewScale;
			TextStyleCustomization.bOverrideScale = TRUE;
			RefreshStringStyle();
		}
	}
}

DECLARE_FUNCTION(UUIComp_DrawString::execSetSpacingAdjust)
{
	P_GET_BYTE(Orientation);
	P_GET_FLOAT(NewSpacingAdjust);
	P_FINISH;
	if (Orientation < UIORIENT_MAX)
	{
		if (!TextStyleCustomization.bOverrideSpacingAdjust || TextStyleCustomization.SpacingAdjust[Orientation] != NewSpacingAdjust)
		{
			TextStyleCustomization.SpacingAdjust[Orientation] = NewSpacingAdjust;
			TextStyleCustomization.bOverrideSpacingAdjust = TRUE;
			RefreshStringStyle();
		}
	}
}

DECLARE_FUNCTION(UUIComp_DrawString::execDisableCustomColor)
{
	P_FINISH;
	if (TextStyleCustomization.bOverrideDrawColor)
	{
		TextStyleCustomization.bOverrideDrawColor = FALSE;
		RefreshStringStyle();
	}
}

DECLARE_FUNCTION(UUIComp_DrawString::execDisableCustomOpacity)
{
	P_FINISH;
	if (TextStyleCustomization.bOverrideOpacity)
	{
		TextStyleCustomization.bOverrideOpacity = FALSE;
		RefreshStringStyle();
	}
}

DECLARE_FUNCTION(UUIComp_DrawString::execDisableCustomPadding)
{
	P_FINISH;
	if (TextStyleCustomization.bOverridePadding)
	{
		TextStyleCustomization.bOverridePadding = FALSE;
		RefreshStringStyle();
	}
}

DECLARE_FUNCTION(UUIComp_DrawString::execDisableCustomFont)
{
	P_FINISH;
	if (TextStyleCustomization.bOverrideDrawFont)
	{
		TextStyleCustomization.bOverrideDrawFont = FALSE;
		RefreshStringStyle();
	}
}

DECLARE_FUNCTION(UUIComp_DrawString::execDisableCustomAttributes)
{
	P_FINISH;
	if (TextStyleCustomization.bOverrideAttributes)
	{
		TextStyleCustomization.bOverrideAttributes = FALSE;
		RefreshStringStyle();
	}
}

DECLARE_FUNCTION(UUIComp_DrawString::execDisableCustomAlignment)
{
	P_FINISH;
	if (TextStyleCustomization.bOverrideAlignment)
	{
		TextStyleCustomization.bOverrideAlignment = FALSE;
		RefreshStringStyle();
	}
}

DECLARE_FUNCTION(UUIComp_DrawString::execDisableCustomClipMode)
{
	P_FINISH;
	if (TextStyleCustomization.bOverrideClipMode)
	{
		TextStyleCustomization.bOverrideClipMode = FALSE;
		RefreshStringStyle();
	}
}

DECLARE_FUNCTION(UUIComp_DrawString::execDisableCustomClipAlignment)
{
	P_FINISH;
	if (TextStyleCustomization.bOverrideClipAlignment)
	{
		TextStyleCustomization.bOverrideClipAlignment = FALSE;
		RefreshStringStyle();
	}
}

DECLARE_FUNCTION(UUIComp_DrawString::execDisableCustomAutoScaling)
{
	P_FINISH;
	if (TextStyleCustomization.bOverrideAutoScale)
	{
		TextStyleCustomization.bOverrideAutoScale = FALSE;
		RefreshStringStyle();
	}
}

DECLARE_FUNCTION(UUIComp_DrawString::execDisableCustomScale)
{
	P_FINISH;
	if (TextStyleCustomization.bOverrideScale)
	{
		TextStyleCustomization.bOverrideScale = FALSE;
		RefreshStringStyle();
	}
}

DECLARE_FUNCTION(UUIComp_DrawString::execDisableCustomSpacingAdjust)
{
	P_FINISH;
	if (TextStyleCustomization.bOverrideSpacingAdjust)
	{
		TextStyleCustomization.bOverrideSpacingAdjust = FALSE;
		RefreshStringStyle();
	}
}

DECLARE_FUNCTION(UUIComp_DrawString::execGetWrapMode)
{
	P_FINISH;
	FUICombinedStyleData Style;
	*(BYTE*)Result = GetFinalStringStyle(Style) ? Style.TextClipMode : CLIP_None;
}

DECLARE_FUNCTION(UUIComp_DrawString::execGetAppliedStringStyle)
{
	P_GET_OBJECT_OPTX(UUIState, DesiredMenuState, NULL);
	P_FINISH;
	*(UUIStyle_Combo**)Result = GetAppliedStringStyle(DesiredMenuState, NULL, FALSE);
}

DECLARE_FUNCTION(UUIComp_DrawString::execGetFinalStringStyle)
{
	P_GET_STRUCT_REF(FUICombinedStyleData, FinalStyleData);
	P_FINISH;
	*(UBOOL*)Result = GetFinalStringStyle(FinalStyleData);
}

DECLARE_FUNCTION(UUIComp_DrawString::execGetStyleResolverTag)
{
	P_FINISH;
	*(FName*)Result = GetStyleResolverTag();
}

DECLARE_FUNCTION(UUIComp_DrawString::execSetStyleResolverTag)
{
	P_GET_NAME(NewResolverTag);
	P_FINISH;
	*(UBOOL*)Result = SetStyleResolverTag(NewResolverTag);
}

DECLARE_FUNCTION(UUIComp_DrawString::execNotifyResolveStyle)
{
	P_GET_OBJECT(UUISkin, ActiveSkin);
	P_GET_UBOOL(bClearExistingValue);
	P_GET_OBJECT_OPTX(UUIState, CurrentMenuState, NULL);
	P_GET_NAME_OPTX(StylePropertyName, NAME_None);
	P_FINISH;
	*(UBOOL*)Result = NotifyResolveStyle(ActiveSkin, bClearExistingValue, CurrentMenuState, StylePropertyName);
}

DECLARE_FUNCTION(UUIComp_DrawString::execSetAutoSizeExtent)
{
	P_GET_BYTE(Orientation);
	P_GET_FLOAT(MinValue);
	P_GET_FLOAT(MaxValue);
	P_GET_BYTE(MinScaleType);
	P_GET_BYTE(MaxScaleType);
	P_FINISH;
	FAutoSizeData& AutoSize = AutoSizeParameters[Orientation];
	const FLOAT Values[2] = { MinValue, MaxValue };
	const BYTE Types[2] = { MinScaleType, MaxScaleType };
	for (INT Limit = 0; Limit < ARRAY_COUNT(Values); ++Limit)
	{
		if (Types[Limit] < UIEXTENTEVAL_MAX)
		{
			const FUIScreenValue_Extent Input = { Values[Limit], static_cast<EUIExtentEvalType>(Types[Limit]),
				static_cast<EUIOrientation>(Orientation) };
			AutoSize.Extent.Value[Limit] = Input.GetValue(GetOuterUUIObject(),
				static_cast<EUIExtentEvalType>(AutoSize.Extent.EvalType[Limit]));
		}
	}
}

namespace
{
const Native* FindDrawStringNative(const TCHAR* Name)
{
	static const struct { const TCHAR* Name; Native Function; } Entries[] = {
		{ TEXT("intUUIComp_DrawStringexecSetAutoSizeExtent"), static_cast<Native>(&UUIComp_DrawString::execSetAutoSizeExtent) },
		{ TEXT("intUUIComp_DrawStringexecNotifyResolveStyle"), static_cast<Native>(&UUIComp_DrawString::execNotifyResolveStyle) },
		{ TEXT("intUUIComp_DrawStringexecSetStyleResolverTag"), static_cast<Native>(&UUIComp_DrawString::execSetStyleResolverTag) },
		{ TEXT("intUUIComp_DrawStringexecGetStyleResolverTag"), static_cast<Native>(&UUIComp_DrawString::execGetStyleResolverTag) },
		{ TEXT("intUUIComp_DrawStringexecGetFinalStringStyle"), static_cast<Native>(&UUIComp_DrawString::execGetFinalStringStyle) },
		{ TEXT("intUUIComp_DrawStringexecGetAppliedStringStyle"), static_cast<Native>(&UUIComp_DrawString::execGetAppliedStringStyle) },
		{ TEXT("intUUIComp_DrawStringexecGetWrapMode"), static_cast<Native>(&UUIComp_DrawString::execGetWrapMode) },
		{ TEXT("intUUIComp_DrawStringexecDisableCustomSpacingAdjust"), static_cast<Native>(&UUIComp_DrawString::execDisableCustomSpacingAdjust) },
		{ TEXT("intUUIComp_DrawStringexecDisableCustomScale"), static_cast<Native>(&UUIComp_DrawString::execDisableCustomScale) },
		{ TEXT("intUUIComp_DrawStringexecDisableCustomAutoScaling"), static_cast<Native>(&UUIComp_DrawString::execDisableCustomAutoScaling) },
		{ TEXT("intUUIComp_DrawStringexecDisableCustomClipAlignment"), static_cast<Native>(&UUIComp_DrawString::execDisableCustomClipAlignment) },
		{ TEXT("intUUIComp_DrawStringexecDisableCustomClipMode"), static_cast<Native>(&UUIComp_DrawString::execDisableCustomClipMode) },
		{ TEXT("intUUIComp_DrawStringexecDisableCustomAlignment"), static_cast<Native>(&UUIComp_DrawString::execDisableCustomAlignment) },
		{ TEXT("intUUIComp_DrawStringexecDisableCustomAttributes"), static_cast<Native>(&UUIComp_DrawString::execDisableCustomAttributes) },
		{ TEXT("intUUIComp_DrawStringexecDisableCustomFont"), static_cast<Native>(&UUIComp_DrawString::execDisableCustomFont) },
		{ TEXT("intUUIComp_DrawStringexecDisableCustomPadding"), static_cast<Native>(&UUIComp_DrawString::execDisableCustomPadding) },
		{ TEXT("intUUIComp_DrawStringexecDisableCustomOpacity"), static_cast<Native>(&UUIComp_DrawString::execDisableCustomOpacity) },
		{ TEXT("intUUIComp_DrawStringexecDisableCustomColor"), static_cast<Native>(&UUIComp_DrawString::execDisableCustomColor) },
		{ TEXT("intUUIComp_DrawStringexecSetSpacingAdjust"), static_cast<Native>(&UUIComp_DrawString::execSetSpacingAdjust) },
		{ TEXT("intUUIComp_DrawStringexecSetScale"), static_cast<Native>(&UUIComp_DrawString::execSetScale) },
		{ TEXT("intUUIComp_DrawStringexecSetAutoScaling"), static_cast<Native>(&UUIComp_DrawString::execSetAutoScaling) },
		{ TEXT("intUUIComp_DrawStringexecSetClipAlignment"), static_cast<Native>(&UUIComp_DrawString::execSetClipAlignment) },
		{ TEXT("intUUIComp_DrawStringexecSetWrapMode"), static_cast<Native>(&UUIComp_DrawString::execSetWrapMode) },
		{ TEXT("intUUIComp_DrawStringexecSetAlignment"), static_cast<Native>(&UUIComp_DrawString::execSetAlignment) },
		{ TEXT("intUUIComp_DrawStringexecSetAttributes"), static_cast<Native>(&UUIComp_DrawString::execSetAttributes) },
		{ TEXT("intUUIComp_DrawStringexecSetFont"), static_cast<Native>(&UUIComp_DrawString::execSetFont) },
		{ TEXT("intUUIComp_DrawStringexecSetPadding"), static_cast<Native>(&UUIComp_DrawString::execSetPadding) },
		{ TEXT("intUUIComp_DrawStringexecSetOpacity"), static_cast<Native>(&UUIComp_DrawString::execSetOpacity) },
		{ TEXT("intUUIComp_DrawStringexecSetColor"), static_cast<Native>(&UUIComp_DrawString::execSetColor) },
		{ TEXT("intUUIComp_DrawStringexecSetSubregionAlignment"), static_cast<Native>(&UUIComp_DrawString::execSetSubregionAlignment) },
		{ TEXT("intUUIComp_DrawStringexecSetSubregionOffset"), static_cast<Native>(&UUIComp_DrawString::execSetSubregionOffset) },
		{ TEXT("intUUIComp_DrawStringexecSetSubregionSize"), static_cast<Native>(&UUIComp_DrawString::execSetSubregionSize) },
		{ TEXT("intUUIComp_DrawStringexecEnableSubregion"), static_cast<Native>(&UUIComp_DrawString::execEnableSubregion) },
		{ TEXT("intUUIComp_DrawStringexecGetSubregionAlignment"), static_cast<Native>(&UUIComp_DrawString::execGetSubregionAlignment) },
		{ TEXT("intUUIComp_DrawStringexecGetSubregionOffset"), static_cast<Native>(&UUIComp_DrawString::execGetSubregionOffset) },
		{ TEXT("intUUIComp_DrawStringexecGetSubregionSize"), static_cast<Native>(&UUIComp_DrawString::execGetSubregionSize) },
		{ TEXT("intUUIComp_DrawStringexecIsSubregionEnabled"), static_cast<Native>(&UUIComp_DrawString::execIsSubregionEnabled) },
		{ TEXT("intUUIComp_DrawStringexecRefreshValue"), static_cast<Native>(&UUIComp_DrawString::execRefreshValue) },
		{ TEXT("intUUIComp_DrawStringexecGetValue"), static_cast<Native>(&UUIComp_DrawString::execGetValue) },
		{ TEXT("intUUIComp_DrawStringexecSetValue"), static_cast<Native>(&UUIComp_DrawString::execSetValue) },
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

void InitializeRetailUIComp_DrawStringRegistrant(INT& Lookup)
{
	UUIComp_DrawString::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindDrawStringNative);
}
