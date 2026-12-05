class UIFrameBox extends UIContainer
	native(UserInterface)
	placeable;

enum EFrameBoxImage
{
	FBI_TopLeft,
	FBI_Top,
	FBI_TopRight,
	FBI_CenterLeft,
	FBI_Center,
	FBI_CenterRight,
	FBI_BottomLeft,
	FBI_Bottom,
	FBI_BottomRight
};

struct CornerSizes
{
	var(CornerSizes) float TopLeft[2];
	var(CornerSizes) float TopRight[2];
	var(CornerSizes) float BottomLeft[2];
	var(CornerSizes) float BottomRight[2];
	var(CornerSizes) float TopHeight;
	var(CornerSizes) float BottomHeight;
	var(CornerSizes) float CenterLeftWidth;
	var(CornerSizes) float CenterRightWidth;
};

var(Image) const editinline export noclear UIComp_DrawImage BackgroundImageComponent[FBI_MAX];
var(Image) editinline CornerSizes BackgroundCornerSizes;

final function SetBackgroundImage(EFrameBoxImage ImageToSet, Surface NewImage)
{
	if (BackgroundImageComponent[ImageToSet] != None)
	{
		BackgroundImageComponent[ImageToSet].SetImage(NewImage);
	}
}

defaultproperties
{
	Begin Object Name=WidgetEventComponent
	End Object
	EventProvider=WidgetEventComponent

	BackgroundCornerSizes=(TopLeft(0)=16.0,TopLeft(1)=16.0,TopRight(0)=16.0,TopRight(1)=16.0,BottomLeft(0)=16.0,BottomLeft(1)=16.0,BottomRight(0)=16.0,BottomRight(1)=16.0,TopHeight=16.0,BottomHeight=16.0,CenterLeftWidth=16.0,CenterRightWidth=16.0)
	PrimaryStyle=(DefaultStyleTag=PanelBackground,RequiredStyleClass=class'UIStyle_Image')
	bSupportsPrimaryStyle=False

	Begin Object Class=UIComp_DrawImage Name=TemplateTopLeft
		StyleResolverTag='Top Left Style'
		ImageStyle=(DefaultStyleTag=PanelBackground)
	End Object
	BackgroundImageComponent(0)=TemplateTopLeft

	Begin Object Class=UIComp_DrawImage Name=TemplateTop
		StyleResolverTag='Top Style'
		ImageStyle=(DefaultStyleTag=PanelBackground)
	End Object
	BackgroundImageComponent(1)=TemplateTop

	Begin Object Class=UIComp_DrawImage Name=TemplateTopRight
		StyleResolverTag='Top Right Style'
		ImageStyle=(DefaultStyleTag=PanelBackground)
	End Object
	BackgroundImageComponent(2)=TemplateTopRight

	Begin Object Class=UIComp_DrawImage Name=TemplateCenterLeft
		StyleResolverTag='Center Left Style'
		ImageStyle=(DefaultStyleTag=PanelBackground)
	End Object
	BackgroundImageComponent(3)=TemplateCenterLeft

	Begin Object Class=UIComp_DrawImage Name=TemplateCenter
		StyleResolverTag='Center Style'
		ImageStyle=(DefaultStyleTag=PanelBackground)
	End Object
	BackgroundImageComponent(4)=TemplateCenter

	Begin Object Class=UIComp_DrawImage Name=TemplateCenterRight
		StyleResolverTag='Center Right Style'
		ImageStyle=(DefaultStyleTag=PanelBackground)
	End Object
	BackgroundImageComponent(5)=TemplateCenterRight

	Begin Object Class=UIComp_DrawImage Name=TemplateBottomLeft
		StyleResolverTag='Bottom Left Style'
		ImageStyle=(DefaultStyleTag=PanelBackground)
	End Object
	BackgroundImageComponent(6)=TemplateBottomLeft

	Begin Object Class=UIComp_DrawImage Name=TemplateBottom
		StyleResolverTag='Bottom Style'
		ImageStyle=(DefaultStyleTag=PanelBackground)
	End Object
	BackgroundImageComponent(7)=TemplateBottom

	Begin Object Class=UIComp_DrawImage Name=TemplateBottomRight
		StyleResolverTag='Bottom Right Style'
		ImageStyle=(DefaultStyleTag=PanelBackground)
	End Object
	BackgroundImageComponent(8)=TemplateBottomRight
}
