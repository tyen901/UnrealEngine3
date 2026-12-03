class UIStyle_Data extends Object
	native(UserInterface)
	abstract;

var editoronly const string UIEditorControlClass;
var LinearColor StyleColor;
var float StylePadding[2];
var bool bEnabled;
var transient bool bDirty;

defaultproperties
{
	StyleColor=(R=1.0,G=1.0,B=1.0,A=1.0)
}
