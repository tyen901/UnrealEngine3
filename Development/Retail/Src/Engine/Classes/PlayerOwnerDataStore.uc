class PlayerOwnerDataStore extends UIDataStore_GameState
	native(UIPrivate)
	transient
	hidecategories(Object,UIRoot);

struct native PlayerDataProviderTypes
{
	var const class<PlayerOwnerDataProvider> PlayerOwnerDataProviderClass;
	var const class<CurrentWeaponDataProvider> CurrentWeaponDataProviderClass;
	var const class<WeaponDataProvider> WeaponDataProviderClass;
	var const class<PowerupDataProvider> PowerupDataProviderClass;
};

var const PlayerDataProviderTypes ProviderTypes;
var PlayerOwnerDataProvider PlayerData;
var CurrentWeaponDataProvider CurrentWeapon;
var array<WeaponDataProvider> WeaponList;
var array<PowerupDataProvider> PowerupList;

function SetPlayerDataProvider(PlayerDataProvider NewPlayerData)
{
	if (NewPlayerData != None)
	{
		if (PlayerData != None)
		{
			PlayerData.CleanupDataProvider();
		}
		PlayerData = new ProviderTypes.PlayerOwnerDataProviderClass;
	}
	if (PlayerData != None)
	{
		PlayerData.SetPlayerDataProvider(NewPlayerData);
	}
}

final function ClearDataProviders()
{
	local int I;
	if (PlayerData != None)
	{
		PlayerData.CleanupDataProvider();
	}
	if (CurrentWeapon != None)
	{
		CurrentWeapon.CleanupDataProvider();
	}
	for (I = 0; I < WeaponList.Length; I++)
	{
		WeaponList[I].CleanupDataProvider();
	}
	for (I = 0; I < PowerupList.Length; I++)
	{
		PowerupList[I].CleanupDataProvider();
	}
	PlayerData = None;
	CurrentWeapon = None;
	WeaponList.Length = 0;
	PowerupList.Length = 0;
}

function bool NotifyGameSessionEnded()
{
	ClearDataProviders();
	return Super.NotifyGameSessionEnded();
}

defaultproperties
{
	ProviderTypes=(PlayerOwnerDataProviderClass=class'PlayerOwnerDataProvider',CurrentWeaponDataProviderClass=class'CurrentWeaponDataProvider',WeaponDataProviderClass=class'WeaponDataProvider',PowerupDataProviderClass=class'PowerupDataProvider')
	Tag=PlayerOwner
}
