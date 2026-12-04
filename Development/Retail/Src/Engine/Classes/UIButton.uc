class UIButton extends UIObject
	native(UserInterface)
	placeable;

var(Image) const export editinline noclear UIComp_DrawImage BackgroundImageComponent;
var(Sound) name ClickedCue;

final public function SetImage(Surface NewImage)
{
	if (BackgroundImageComponent != None)
	{
		BackgroundImageComponent.SetImage(NewImage);
	}
}

defaultproperties
{
	Begin Object Class=UIComp_DrawImage Name=BackgroundImageTemplate
		StyleResolverTag='Background Image Style'
		ImageStyle=(DefaultStyleTag=ButtonBackground)
	End Object
	BackgroundImageComponent=BackgroundImageTemplate
	ClickedCue=Clicked
	PrimaryStyle=(DefaultStyleTag=ButtonBackground,RequiredStyleClass=class'UIStyle_Image')
	bSupportsPrimaryStyle=false
	DefaultStates(0)=class'UIState_Enabled'
	DefaultStates(1)=class'UIState_Disabled'
	DefaultStates(2)=class'UIState_Focused'
	DefaultStates(3)=class'UIState_Active'
	DefaultStates(4)=class'UIState_Pressed'

	Begin Object Class=UIEvent_OnClick Name=ButtonClickHandler
	End Object
	Begin Object Name=WidgetEventComponent
		DefaultEvents(1)=(EventTemplate=ButtonClickHandler,EventState=class'UIState_Focused')
	End Object
	EventProvider=WidgetEventComponent
}
