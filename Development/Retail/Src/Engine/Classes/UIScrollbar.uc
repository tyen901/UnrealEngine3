class UIScrollbar extends UIObject
	native
	hidecategories(Object, UIRoot, UIScreenObject, UIObject, Focus, Presentation, Splitscreen, States);

var() const editinline export noclear UIComp_DrawImage BackgroundImageComponent;
var const UIScrollbarButton IncrementButton;
var const UIScrollbarButton DecrementButton;
var const UIScrollbarMarkerButton MarkerButton;
var UIRoot.UIStyleReference IncrementStyle;
var UIRoot.UIStyleReference DecrementStyle;
var UIRoot.UIStyleReference MarkerStyle;
var transient float NudgeValue;
var() float NudgeMultiplier;
var transient float NudgePercent;
var transient float MarkerPosPercent;
var transient float MarkerSizePercent;
var() UIRoot.UIScreenValue_Extent BarWidth;
var() UIRoot.UIScreenValue_Extent MinimumMarkerSize;
var() UIRoot.UIScreenValue_Extent ButtonsExtent;
var() UIRoot.EUIOrientation ScrollbarOrientation;
var() bool bAddCornerPadding;
var transient bool bInitializeMarker;
var transient UIRoot.UIScreenValue_Position MousePosition;
var transient float MousePositionDelta;

delegate bool OnScrollActivity(UIScrollbar Sender, float PositionChange, optional bool bPositionMaxed = false);

delegate OnClickedScrollZone(UIScrollbar Sender, float PositionPerc, int PlayerIndex);

native final function float GetMarkerButtonPosition();
native final function float GetScrollZoneExtent(optional out float ScrollZoneStart);
native final function float GetScrollZoneWidth();
native final function SetMarkerSize(float SizePercentage);
native final function SetMarkerPosition(float PositionPercentage);
native final function SetNudgeSizePercent(float NudgePercentage);
native final function SetNudgeSizePixels(float NudgePixels);
native final function EnableCornerPadding(bool FlagValue);
native final function ScrollIncrement(UIScreenObject Sender, int PlayerIndex);
native final function ScrollDecrement(UIScreenObject Sender, int PlayerIndex);
native final function DragScrollBegin(UIScreenObject Sender, int PlayerIndex);
native final function DragScrollEnd(UIScreenObject Sender, int PlayerIndex);
native final function DragScroll(UIScrollbarMarkerButton Sender, int PlayerIndex);

event Initialized()
{
	Super.Initialized();
	IncrementButton.OnPressed = ScrollIncrement;
	IncrementButton.OnPressRepeat = ScrollIncrement;
	DecrementButton.OnPressed = ScrollDecrement;
	DecrementButton.OnPressRepeat = ScrollDecrement;
	MarkerButton.OnPressed = DragScrollBegin;
	MarkerButton.OnPressRelease = DragScrollEnd;
	MarkerButton.OnButtonDragged = DragScroll;
}

event PostInitialize()
{
	Super.PostInitialize();
	ConditionalPropagateEnabledState(GetBestPlayerIndex());
}

final function float GetNudgeValue()
{
	return NudgeValue;
}

final function float GetNudgePercent()
{
	return NudgePercent;
}

final function float GetMarkerPosPercent()
{
	return MarkerPosPercent;
}

final function float GetMarkerSizePercent()
{
	return MarkerSizePercent;
}

defaultproperties
{
	Begin Object Class=UIComp_DrawImage Name=ScrollBarBackgroundImageTemplate
		StyleResolverTag="Background Image Style"
		ImageStyle=(DefaultStyleTag="DefaultScrollZoneStyle")
	End Object
	Begin Object Name=WidgetEventComponent
	End Object

	BackgroundImageComponent=ScrollBarBackgroundImageTemplate
	IncrementStyle=(DefaultStyleTag="DefaultIncrementButtonStyle",RequiredStyleClass=class'UIStyle_Image')
	DecrementStyle=(DefaultStyleTag="DefaultDecrementButtonStyle",RequiredStyleClass=class'UIStyle_Image')
	MarkerStyle=(DefaultStyleTag="DefaultScrollBarStyle",RequiredStyleClass=class'UIStyle_Image')
	NudgeValue=1.0
	NudgeMultiplier=1.0
	MarkerSizePercent=1.0
	BarWidth=(Value=16.0,ScaleType=UIEXTENTEVAL_Pixels,Orientation=UIORIENT_Horizontal)
	MinimumMarkerSize=(Value=12.0,ScaleType=UIEXTENTEVAL_Pixels,Orientation=UIORIENT_Vertical)
	ButtonsExtent=(Value=16.0,ScaleType=UIEXTENTEVAL_Pixels,Orientation=UIORIENT_Vertical)
	ScrollbarOrientation=UIORIENT_Vertical
	bAddCornerPadding=true
	bInitializeMarker=true
	MousePosition=(ScaleType=EVALPOS_PixelOwner,ScaleType(1)=EVALPOS_PixelOwner)
	PrimaryStyle=(DefaultStyleTag="DefaultScrollZoneStyle",RequiredStyleClass=class'UIStyle_Image')
	DefaultStates(0)=class'UIState_Enabled'
	DefaultStates(1)=class'UIState_Disabled'
	DefaultStates(2)=class'UIState_Focused'
	DefaultStates(3)=class'UIState_Pressed'
	DefaultStates(4)=class'UIState_Active'
	EventProvider=WidgetEventComponent
}
