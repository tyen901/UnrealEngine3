class UITexture extends UIRoot
	native(UserInterface)
	editinlinenew;

var Surface ImageTexture;
var transient UICombinedStyleData ImageStyleData;

native final function SetImageStyle(UIStyle_Image NewImageStyle);
native final function bool HasValidStyleData();

final function Surface GetSurface()
{
	return ImageTexture;
}
