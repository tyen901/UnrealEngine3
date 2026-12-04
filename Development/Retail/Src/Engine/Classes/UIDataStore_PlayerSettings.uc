class UIDataStore_PlayerSettings extends UIDataStore_Settings
	native(UIPrivate)
	config(Game)
	transient
	hidecategories(Object,UIRoot);

var const config array<string> PlayerSettingsProviderClassNames;
var const transient array<class<PlayerSettingsProvider> > PlayerSettingsProviderClasses;
var transient array<PlayerSettingsProvider> PlayerSettings;
var const transient int PlayerIndex;

native final function LocalPlayer GetPlayerOwner();

final function ClearDataProviders()
{
	local int I;
	for (I = 0; I < PlayerSettings.Length; I++)
	{
		PlayerSettings[I].CleanupDataProvider();
	}
	PlayerSettings.Length = 0;
}

function bool NotifyGameSessionEnded()
{
	ClearDataProviders();
	return true;
}

defaultproperties
{
	PlayerIndex=INDEX_NONE
	Tag=PlayerSettings
}
