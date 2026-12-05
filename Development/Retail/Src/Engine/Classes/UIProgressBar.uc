class UIProgressBar extends UIObject
	native(UIPrivate)
	placeable
	implements(UIDataStorePublisher);

var(Image) const editinline export noclear UIComp_DrawImage BackgroundImageComponent;
var(Image) const editinline export noclear UIComp_DrawImage FillImageComponent;
var(Image) const editinline export noclear UIComp_DrawImage OverlayImageComponent;
var(Image) bool bDrawOverlay;
var(Data) UIDataStoreBinding DataSource;
var(ProgressBar) UIRangeData ProgressBarValue;
var(ProgressBar) EUIOrientation ProgressBarOrientation;

native final function SetDataStoreBinding(string MarkupText, optional int BindingIndex=INDEX_NONE);
native final function string GetDataStoreBinding(optional int BindingIndex=INDEX_NONE);
native final function bool RefreshSubscriberValue(optional int BindingIndex=INDEX_NONE);
native final function NotifyDataStoreValueUpdated(UIDataStore SourceDataStore, bool bValuesInvalidated,
	name PropertyTag, UIDataProvider SourceProvider, int ArrayIndex);
native final function GetBoundDataStores(out array<UIDataStore> out_BoundDataStores);
native final function ClearBoundDataStores();
native final function bool SaveSubscriberValue(out array<UIDataStore> out_BoundDataStores, optional int BindingIndex=INDEX_NONE);
native final function bool SetValue(float NewValue, optional bool bPercentageValue);
native final function float GetValue(optional bool bPercentageValue);

final function SetBackgroundImage(Surface NewImage)
{
	if (BackgroundImageComponent != None)
	{
		BackgroundImageComponent.SetImage(NewImage);
	}
}

final function SetFillImage(Surface NewImage)
{
	if (FillImageComponent != None)
	{
		FillImageComponent.SetImage(NewImage);
	}
}

final function SetOverlayImage(Surface NewImage)
{
	if (OverlayImageComponent != None)
	{
		OverlayImageComponent.SetImage(NewImage);
	}
}

event OnSetProgressBarValue(UIAction_SetProgressBarValue Action)
{
	if (Action != None)
	{
		SetValue(Action.NewValue, Action.bPercentageValue);
	}
}

event OnGetProgressBarValue(UIAction_GetProgressBarValue Action)
{
	if (Action != None)
	{
		Action.Value = GetValue(Action.bPercentageValue);
	}
}

defaultproperties
{
	Begin Object Class=UIComp_DrawImage Name=ProgressBarBackgroundImageTemplate
		StyleResolverTag="Background Image Style"
		ImageStyle=(DefaultStyleTag=DefaultSliderStyle)
	End Object
	BackgroundImageComponent=ProgressBarBackgroundImageTemplate

	Begin Object Class=UIComp_DrawImage Name=ProgressBarFillImageTemplate
		StyleResolverTag="Fill Image Style"
		ImageStyle=(DefaultStyleTag=DefaultSliderBarStyle)
	End Object
	FillImageComponent=ProgressBarFillImageTemplate

	Begin Object Class=UIComp_DrawImage Name=ProgressBarOverlayImageTemplate
		StyleResolverTag="Overlay Image Style"
	End Object
	OverlayImageComponent=ProgressBarOverlayImageTemplate

	Begin Object Class=UIComp_Event Name=WidgetEventComponent
	End Object
	EventProvider=WidgetEventComponent

	DataSource=(Subscriber=None,RequiredFieldType=DATATYPE_RangeProperty,MarkupString="",BindingIndex=-1,DataStoreName=None,DataStoreField=None,ResolvedDataStore=None)
	ProgressBarValue=(CurrentValue=33.0,MinValue=0.0,MaxValue=100.0,NudgeValue=1.0,bIntRange=false)
	PrimaryStyle=(DefaultStyleTag=DefaultSliderStyle,RequiredStyleClass=class'UIStyle_Image')
	bSupportsPrimaryStyle=false
	Position=(Value[3]=32.0,ScaleType[3]=EVALPOS_PixelOwner)
	DefaultStates=(class'UIState_Enabled',class'UIState_Disabled',class'UIState_Focused',class'UIState_Active',class'UIState_Pressed')
}
