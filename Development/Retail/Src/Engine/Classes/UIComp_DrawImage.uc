class UIComp_DrawImage extends UIComp_DrawComponents within UIObject
	native(UIPrivate)
	editinlinenew
	implements(UIStyleResolver, CustomPropertyItemHandler)
	dependson(UIRoot);

var name StyleResolverTag;
var(StyleOverride) export editinlineuse UITexture ImageRef;
var(StyleOverride) UIImageStyleOverride StyleCustomization;
var(Presentation) bool bDisablePixelAligning;
var UIStyleReference ImageStyle;

native final function UIStyle_Image GetAppliedImageStyle(optional UIState DesiredMenuState);
native final function SetImage(Surface NewImage);
native final function SetCoordinates(TextureCoordinates NewCoordinates);
native final function SetColor(LinearColor NewColor);
native final function SetOpacity(float NewOpacity);
native final function SetPadding(float HorizontalPadding, float VerticalPadding);
native final function SetFormatting(EUIOrientation Orientation, UIImageAdjustmentData NewFormattingData);
native final function DisableCustomCoordinates();
native final function DisableCustomColor();
native final function DisableCustomOpacity();
native final function DisableCustomPadding();
native final function DisableCustomFormatting();
native final function Surface GetImage();
native final function name GetStyleResolverTag();
native final function bool SetStyleResolverTag(name NewResolverTag);
native final function bool NotifyResolveStyle(
	UISkin ActiveSkin,
	bool bClearExistingValue,
	optional UIState CurrentMenuState,
	const optional name StylePropertyName);

defaultproperties
{
	StyleResolverTag='Image Style'
	ImageStyle=(DefaultStyleTag=DefaultImageStyle,RequiredStyleClass=class'UIStyle_Image')
}
