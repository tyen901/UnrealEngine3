class UIDataProvider_SettingsArray extends UIDataProvider
	native
	implements(UIListElementProvider, UIListElementCellProvider)
	transient;

var Settings Settings;
var int SettingsId;
var name SettingsName;
var const string ColumnHeaderText;
var array<Settings.IdToStringMapping> Values;

defaultproperties
{
	WriteAccessType=ACCESS_WriteAll
}
