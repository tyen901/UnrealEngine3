class UISlider extends UIObject
	native(UIPrivate)
	placeable
	implements(UIDataStorePublisher);

var(Image) const editinline export noclear UIComp_DrawImage BackgroundImageComponent;
var(Image) const editinline export noclear UIComp_DrawImage SliderBarImageComponent;
var(Image) const editinline export noclear UIComp_DrawImage MarkerImageComponent;
var(Data) UIDataStoreBinding DataSource;
var(Data) const editinline export UIComp_DrawStringSlider CaptionRenderComponent;
var(Slider) UIRangeData SliderValue;
var(Slider) bool bRenderCaption;
var(Slider) EUIOrientation SliderOrientation;
var(Slider) UIScreenValue_Extent BarSize;
var(Slider) UIScreenValue_Extent MarkerHeight;
var(Slider) UIScreenValue_Extent MarkerWidth;
var(Sound) name IncrementCue;
var(Sound) name DecrementCue;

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

final function SetBarImage(Surface NewImage)
{
	if (SliderBarImageComponent != None)
	{
		SliderBarImageComponent.SetImage(NewImage);
	}
}

final function SetMarkerImage(Surface NewImage)
{
	if (MarkerImageComponent != None)
	{
		BackgroundImageComponent.SetImage(NewImage);
	}
}

final function OnStateChanged(UIScreenObject Sender, int PlayerIndex, UIState NewlyActiveState,
	optional UIState PreviouslyActiveState)
{
	if (UIState_Pressed(NewlyActiveState) != None)
	{
		SetMouseCaptureOverride(true);
	}
	else if (UIState_Pressed(PreviouslyActiveState) != None)
	{
		SetMouseCaptureOverride(false);
	}
}

defaultproperties
{
	Begin Object Class=UIComp_DrawImage Name=SliderBackgroundImageTemplate
		StyleResolverTag="Slider Background Style"
		ImageStyle=(DefaultStyleTag=DefaultSliderStyle)
	End Object
	BackgroundImageComponent=SliderBackgroundImageTemplate

	Begin Object Class=UIComp_DrawImage Name=SliderBarImageTemplate
		StyleResolverTag="Slider Bar Style"
		ImageStyle=(DefaultStyleTag=DefaultSliderBarStyle)
	End Object
	SliderBarImageComponent=SliderBarImageTemplate

	Begin Object Class=UIComp_DrawImage Name=SliderMarkerImageTemplate
		StyleResolverTag="Slider Marker Style"
		ImageStyle=(DefaultStyleTag=DefaultSliderMarkerStyle)
	End Object
	MarkerImageComponent=SliderMarkerImageTemplate

	Begin Object Class=UIComp_Event Name=WidgetEventComponent
	End Object
	EventProvider=WidgetEventComponent

	DataSource=(Subscriber=None,RequiredFieldType=DATATYPE_RangeProperty,MarkupString="",BindingIndex=-1,DataStoreName=None,DataStoreField=None,ResolvedDataStore=None)
	SliderValue=(CurrentValue=0.0,MinValue=0.0,MaxValue=100.0,NudgeValue=1.0,bIntRange=false)
	bRenderCaption=true
	BarSize=(Value=32.0,ScaleType=UIEXTENTEVAL_Pixels,Orientation=UIORIENT_Horizontal)
	MarkerHeight=(Value=16.0,ScaleType=UIEXTENTEVAL_Pixels,Orientation=UIORIENT_Vertical)
	MarkerWidth=(Value=16.0,ScaleType=UIEXTENTEVAL_Pixels,Orientation=UIORIENT_Horizontal)
	IncrementCue=SliderIncrement
	DecrementCue=SliderDecrement
	PrimaryStyle=(DefaultStyleTag=DefaultSliderStyle,RequiredStyleClass=class'UIStyle_Image')
	bSupportsPrimaryStyle=false
	Position=(Value[3]=32.0,ScaleType[3]=EVALPOS_PixelOwner)
	DefaultStates=(class'UIState_Enabled',class'UIState_Disabled',class'UIState_Focused',class'UIState_Active',class'UIState_Pressed')
	NotifyActiveStateChanged=OnStateChanged
}
