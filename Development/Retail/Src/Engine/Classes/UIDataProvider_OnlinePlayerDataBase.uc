class UIDataProvider_OnlinePlayerDataBase extends UIDataProvider
	native(UIPrivate)
	abstract
	transient;

var LocalPlayer Player;

event OnRegister(LocalPlayer InPlayer)
{
	Player = InPlayer;
}

event OnUnregister()
{
	Player = None;
}
