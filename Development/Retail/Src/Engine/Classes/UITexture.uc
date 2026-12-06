class UITexture extends UIRoot
	native(UserInterface)
	editinlinenew;

var transient UICombinedStyleData ImageStyleData;
var Surface ImageTexture;

native final function SetImageStyle(UIStyle_Image NewImageStyle);
native final function bool HasValidStyleData();

final function Surface GetSurface()
{
	return ImageTexture;
}
