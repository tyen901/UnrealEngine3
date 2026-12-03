class UIStyle_Combo extends UIStyle_Data
	native(UserInterface);

struct StyleDataReference
{
	var UIStyle OwnerStyle;
	var Guid SourceStyleID;
	var transient UIStyle SourceStyle;
	var UIState SourceState;
	var UIStyle_Data CustomStyleData;
};

var StyleDataReference ImageStyle;
var StyleDataReference TextStyle;

defaultproperties
{
	UIEditorControlClass="WxStyleComboPropertiesGroup"
}
