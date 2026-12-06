class UIComp_DrawString extends UIComp_DrawComponents
	native(UIPrivate)
	editinlinenew
	implements(UIStyleResolver)
	dependson(UIRoot);

var transient UIDataStoreSubscriber SubscriberOwner;
var name StyleResolverTag;
var transient UIString ValueString;
var const transient class<UIString> StringClass;
var(Presentation) AutoSizeData AutoSizeParameters[2];
var(Presentation) UIRenderingSubregion ClampRegion[2];
var(Presentation) bool bDisablePixelAligning;
var(Data) bool bIgnoreMarkup;
var(Debug) transient bool bRefreshString;
var transient bool bReapplyFormatting;
var(StyleOverride) UITextStyleOverride TextStyleCustomization;
var UIStyleReference StringStyle;
var(Presentation) float Padding[4];

native final public function SetValue(string NewText);

native final public function string GetValue(optional bool bReturnProcessedText = true);

native final public function RefreshValue();

native final public function bool IsSubregionEnabled(EUIOrientation Orientation);

native final public function float GetSubregionSize(EUIOrientation Orientation, optional EUIExtentEvalType OutputType);

native final public function float GetSubregionOffset(EUIOrientation Orientation, optional EUIExtentEvalType OutputType);

native final public function EUIAlignment GetSubregionAlignment(EUIOrientation Orientation);

native final public function EnableSubregion(EUIOrientation Orientation, optional bool bShouldEnable);

native final public function SetSubregionSize(EUIOrientation Orientation, float NewValue, EUIExtentEvalType EvalType);

native final public function SetSubregionOffset(EUIOrientation Orientation, float NewValue, EUIExtentEvalType EvalType);

native final public function SetSubregionAlignment(EUIOrientation Orientation, EUIAlignment NewValue);

native final public function SetColor(LinearColor NewColor);

native final public function SetOpacity(float NewOpacity);

native final public function SetPadding(float HorizontalPadding, float VerticalPadding);

native final public function SetFont(Font NewFont);

native final public function SetAttributes(UITextAttributes NewAttributes);

native final public function SetAlignment(EUIOrientation Orientation, EUIAlignment NewAlignment);

native final public function SetWrapMode(ETextClipMode NewClipMode);

native final public function SetClipAlignment(EUIAlignment NewClipAlignment);

native final public function SetAutoScaling(ETextAutoScaleMode NewAutoScaleMode, optional float NewMinScaleValue);

native final public function SetScale(EUIOrientation Orientation, float NewScale);

native final public function SetSpacingAdjust(EUIOrientation Orientation, float NewSpacingAdjust);

native final public function DisableCustomColor();

native final public function DisableCustomOpacity();

native final public function DisableCustomPadding();

native final public function DisableCustomFont();

native final public function DisableCustomAttributes();

native final public function DisableCustomAlignment();

native final public function DisableCustomClipMode();

native final public function DisableCustomClipAlignment();

native final public function DisableCustomAutoScaling();

native final public function DisableCustomScale();

native final public function DisableCustomSpacingAdjust();

native final public function ETextClipMode GetWrapMode();

native final public function UIStyle_Combo GetAppliedStringStyle(optional UIState DesiredMenuState);

native final public function bool GetFinalStringStyle(out UICombinedStyleData FinalStyleData);

native final public function name GetStyleResolverTag();

native final public function bool SetStyleResolverTag(name NewResolverTag);

native final public function bool NotifyResolveStyle(
	UISkin ActiveSkin,
	bool bClearExistingValue,
	optional UIState CurrentMenuState,
	const optional name StylePropertyName
);

native final public function SetAutoSizeExtent(
	EUIOrientation Orientation,
	float MinValue,
	float MaxValue,
	EUIExtentEvalType MinScaleType,
	EUIExtentEvalType MaxScaleType
);

final public function bool IsAutoSizeEnabled(EUIOrientation Orientation)
{
	return AutoSizeParameters[Orientation].bAutoSizeEnabled;
}

final public event EnableAutoSizing(EUIOrientation Orientation, optional bool bShouldEnable = true)
{
	local bool bNeedsReformatting;

	bNeedsReformatting = (IsAutoSizeEnabled(Orientation) != bShouldEnable);
	AutoSizeParameters[Orientation].bAutoSizeEnabled = bShouldEnable;
	bReapplyFormatting = (bReapplyFormatting || bNeedsReformatting);
	if (bReapplyFormatting)
	{
		Outer.RequestSceneUpdate(false, true);
	}
}

final public event SetAutoSizePadding(
	EUIOrientation Orientation,
	float NearValue,
	float FarValue,
	EUIExtentEvalType NearScaleType,
	EUIExtentEvalType FarScaleType
)
{
	local bool bNeedsReformatting;

	bNeedsReformatting = AutoSizeParameters[Orientation].Padding.Value[0] != NearValue
		|| AutoSizeParameters[Orientation].Padding.Value[1] != FarValue
		|| AutoSizeParameters[Orientation].Padding.EvalType[0] != NearScaleType
		|| AutoSizeParameters[Orientation].Padding.EvalType[1] != FarScaleType;
	AutoSizeParameters[Orientation].Padding.Value[0] = NearValue;
	AutoSizeParameters[Orientation].Padding.Value[1] = FarValue;
	AutoSizeParameters[Orientation].Padding.EvalType[0] = NearScaleType;
	AutoSizeParameters[Orientation].Padding.EvalType[1] = FarScaleType;
	bReapplyFormatting = (bReapplyFormatting || bNeedsReformatting);
	if (bReapplyFormatting)
	{
		Outer.RequestSceneUpdate(false, true);
	}
}

defaultproperties
{
	StyleResolverTag='String Style'
	StringClass=class'UIString'
	ClampRegion(1)=(ClampRegionSize=(Value=1,ScaleType=UIEXTENTEVAL_PercentSelf,Orientation=UIORIENT_Vertical),ClampRegionOffset=(ScaleType=UIEXTENTEVAL_PercentSelf,Orientation=UIORIENT_Vertical),ClampRegionAlignment=UIALIGN_Default)
	StringStyle=(DefaultStyleTag=DefaultComboStyle,RequiredStyleClass=class'UIStyle_Combo')
}
