class UIDataStore_SessionSettings extends UIDataStore_Settings
	native(UIPrivate)
	config(Game)
	transient
	hidecategories(Object,UIRoot);

var const config array<string> SessionSettingsProviderClassNames;
var const transient array<class<SessionSettingsProvider> > SessionSettingsProviderClasses;
var transient array<SessionSettingsProvider> SessionSettings;

final function ClearDataProviders()
{
	local int I;
	for (I = 0; I < SessionSettings.Length; I++)
	{
		SessionSettings[I].CleanupDataProvider();
	}
	SessionSettings.Length = 0;
}

function bool NotifyGameSessionEnded()
{
	ClearDataProviders();
	return Super.NotifyGameSessionEnded();
}

defaultproperties
{
	Tag=GameSettings
}
