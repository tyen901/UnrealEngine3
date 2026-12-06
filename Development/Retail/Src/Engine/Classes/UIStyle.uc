class UIStyle extends UIRoot within UISkin
	native(UserInterface)
	localized
	perobjectconfig;

var STYLE_ID StyleID;
var name StyleTag;
var(UIStyle) const localized string StyleName;
var const string StyleGroupName;
var const class<UIStyle_Data> StyleDataClass;
var const transient native map{UUIState*,UUIStyle_Data*} StateDataMap;

native final function UIStyle_Data GetStyleForState(UIState StateObject);
native final function UIStyle_Data GetStyleForStateByClass(class<UIState> StateClass);

event UIStyle_Data GetDefaultStyle()
{
	return GetStyleForStateByClass(class'UIState_Enabled');
}

defaultproperties
{
	StyleName="Default Style"
}
