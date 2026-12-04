class UIScrollbarMarkerButton extends UIScrollbarButton
	within UIScrollbar
	native
	hidecategories(Object, UIRoot);

delegate OnButtonDragged(UIScrollbarMarkerButton Sender, int PlayerIndex);

defaultproperties
{
	Begin Object Name=BackgroundImageTemplate
		StyleResolverTag=MarkerStyle
	End Object
	Begin Object Name=WidgetEventComponent
	End Object
	BackgroundImageComponent=BackgroundImageTemplate
	EventProvider=WidgetEventComponent
}
