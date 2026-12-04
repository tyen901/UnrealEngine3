class PlayerSettingsProvider extends UISettingsProvider
	within UIDataStore_PlayerSettings
	native(UIPrivate)
	transient
	abstract
	deprecated
	hidecategories(Object,UIRoot);

event OnRegister(LocalPlayer InPlayer);
event OnUnregister();

defaultproperties
{
	ProviderTag=PlayerSettingsProvider
}
