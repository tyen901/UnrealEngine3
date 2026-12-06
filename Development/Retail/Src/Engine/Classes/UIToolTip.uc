class UIToolTip extends UILabel
	native
	hidecategories(Object, UIRoot);

var const transient bool bPendingPositionUpdate;
var const transient bool bResolveToolTipPosition;
var() bool bFollowCursor;
var() bool bAutoHideOnInput;
var const transient float SecondsActive;

delegate UIToolTip ActivateToolTip(UIToolTip Sender)
{
	return BeginTracking();
}

delegate bool DeactivateToolTip()
{
	return EndTracking();
}

delegate bool CanShowToolTip(UIToolTip Sender);

native final function UIToolTip BeginTracking();

native final function bool EndTracking();

native final function UpdateToolTipPosition();

defaultproperties
{
	Begin Object Class=Engine.UIComp_DrawImage Name=TooltipBackgroundRenderer
		StyleResolverTag="ToolTip Background Style"
		ImageStyle=(DefaultStyleTag="DefaultToolTipBackgroundStyle")
	End Object
	Begin Object Name=LabelStringRenderer
		StyleResolverTag="ToolTip String Style"
		AutoSizeParameters(0)=(Extent=(Value(1)=0.3,EvalType(1)=UIEXTENTEVAL_PercentScene),bAutoSizeEnabled=true)
		AutoSizeParameters(1)=(bAutoSizeEnabled=true)
		TextStyleCustomization=(ClipMode=CLIP_Normal,bOverrideClipMode=true)
		StringStyle=(DefaultStyleTag="DefaultToolTipStringStyle")
	End Object
	Begin Object Name=WidgetEventComponent
	End Object
	bPendingPositionUpdate=true
	bAutoHideOnInput=true
	StringRenderComponent=LabelStringRenderer
	LabelBackground=TooltipBackgroundRenderer
	PrivateFlags=986
	EventProvider=None
}
