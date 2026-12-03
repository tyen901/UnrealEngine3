class UIStyle extends Object
	native(UserInterface)
	localized;

var Guid StyleID;
var name StyleTag;
var() const localized string StyleName;
var const string StyleGroupName;
var const class<UIStyle_Data> StyleDataClass;
var const transient native map{UUIState*,UUIStyle_Data*} StateDataMap;

native function UIStyle_Data GetStyleForState(UIState StateObject);
native function UIStyle_Data GetStyleForStateByClass(class<UIState> StateClass);

event UIStyle_Data GetDefaultStyle()
{
	return GetStyleForStateByClass(class'UIState_Enabled');
}
