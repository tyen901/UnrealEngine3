class UIPanel extends UIContainer
	native;

var(Image) const export editinline UIComp_DrawImage BackgroundImageComponent;
var() bool bEnforceClipping;

final function SetBackgroundImage(Surface NewImage)
{
	if (BackgroundImageComponent != None)
	{
		BackgroundImageComponent.SetImage(NewImage);
	}
}

defaultproperties
{
	Begin Object Name=WidgetEventComponent
	End Object

	Begin Object Class=UIComp_DrawImage Name=PanelBackgroundTemplate
		StyleResolverTag="Panel Background Style"
		ImageStyle=(DefaultStyleTag=PanelBackground)
	End Object

	BackgroundImageComponent=PanelBackgroundTemplate
	PrimaryStyle=(DefaultStyleTag=PanelBackground,RequiredStyleClass=class'UIStyle_Image')
	bSupportsPrimaryStyle=False
	EventProvider=WidgetEventComponent
}
