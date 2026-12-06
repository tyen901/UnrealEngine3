class UIComp_AutoAlignment extends UIComponent within UIObject
	native(UIPrivate)
	editinlinenew
	dependson(UIRoot);

var() EUIAlignment HorzAlignment, VertAlignment;

defaultproperties
{
	HorzAlignment=UIALIGN_Default
	VertAlignment=UIALIGN_Default
}
