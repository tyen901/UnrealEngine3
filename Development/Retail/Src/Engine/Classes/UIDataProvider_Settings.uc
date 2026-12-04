class UIDataProvider_Settings extends UIDynamicDataProvider
	native
	transient;

struct native SettingsArrayProvider
{
	var int SettingsId;
	var name SettingsName;
	var UIDataProvider_SettingsArray Provider;
};

var Settings Settings;
var array<SettingsArrayProvider> SettingsArrayProviders;
var bool bIsAListRow;

defaultproperties
{
	WriteAccessType=ACCESS_WriteAll
}
