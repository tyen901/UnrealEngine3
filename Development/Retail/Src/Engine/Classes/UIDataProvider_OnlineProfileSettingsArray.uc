class UIDataProvider_OnlineProfileSettingsArray extends UIDataProvider
	implements(UIListElementProvider, UIListElementCellProvider)
	native(UIPrivate)
	transient;

var OnlineProfileSettings ProfileSettings;
var int ProfileSettingId;
var name ProfileSettingsName;
var const string ColumnHeaderText;
var array<name> Values;

defaultproperties
{
	WriteAccessType=ACCESS_WriteAll
}
