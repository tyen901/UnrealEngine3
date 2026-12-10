class UIDataProvider_OnlineProfileSettings extends UIDataProvider_OnlinePlayerDataBase
	native(UIPrivate)
	transient;

struct native ProfileSettingsArrayProvider
{
	var int ProfileSettingsId;
	var name ProfileSettingsName;
	var UIDataProvider_OnlineProfileSettingsArray Provider;
};

var OnlineProfileSettings Profile;
var const name ProviderName;
var bool bWasErrorLastRead;
var array<ProfileSettingsArrayProvider> ProfileSettingsArrayProviders;

event OnRegister(LocalPlayer InPlayer)
{
	local OnlineSubsystem OnlineSub;
	local OnlinePlayerInterface PlayerInterface;

	Super.OnRegister(InPlayer);
	if (Player != None)
	{
		OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
		if (OnlineSub != None)
		{
			PlayerInterface = OnlineSub.PlayerInterface;
			if (PlayerInterface != None)
			{
				PlayerInterface.AddLoginChangeDelegate(OnLoginChange, byte(Player.ControllerId));
				PlayerInterface.AddReadProfileSettingsCompleteDelegate(byte(Player.ControllerId), OnReadProfileComplete);
				if (PlayerInterface.ReadProfileSettings(byte(Player.ControllerId), Profile) == false)
				{
					bWasErrorLastRead = true;
				}
			}
		}
	}
}

event OnUnregister()
{
	local OnlineSubsystem OnlineSub;
	local OnlinePlayerInterface PlayerInterface;

	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if (OnlineSub != None)
	{
		PlayerInterface = OnlineSub.PlayerInterface;
		if (PlayerInterface != None)
		{
			PlayerInterface.ClearLoginChangeDelegate(OnLoginChange, byte(Player.ControllerId));
			PlayerInterface.ClearReadProfileSettingsCompleteDelegate(byte(Player.ControllerId), OnReadProfileComplete);
		}
	}
	Super.OnUnregister();
}

function OnReadProfileComplete(bool bWasSuccessful)
{
	local OnlineSubsystem OnlineSub;
	local OnlinePlayerInterface PlayerInterface;

	if (bWasSuccessful == true)
	{
		if (!bWasErrorLastRead)
		{
			NotifyPropertyChanged();
		}
		else
		{
			OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
			if (OnlineSub != None)
			{
				PlayerInterface = OnlineSub.PlayerInterface;
				if (PlayerInterface != None)
				{
					bWasErrorLastRead = false;
					if (PlayerInterface.ReadProfileSettings(byte(Player.ControllerId), Profile) == false)
					{
						bWasErrorLastRead = true;
					}
				}
			}
		}
	}
	else
	{
		bWasErrorLastRead = true;
	}
}

function OnLoginChange()
{
	local OnlineSubsystem OnlineSub;
	local OnlinePlayerInterface PlayerInterface;

	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if (OnlineSub != None)
	{
		PlayerInterface = OnlineSub.PlayerInterface;
		if (PlayerInterface != None)
		{
			if (PlayerInterface.ReadProfileSettings(byte(Player.ControllerId), Profile) == false)
			{
				NotifyPropertyChanged();
			}
		}
	}
}

event bool SaveProfileData()
{
	local OnlineSubsystem OnlineSub;
	local OnlinePlayerInterface PlayerInterface;

	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if (OnlineSub != None)
	{
		PlayerInterface = OnlineSub.PlayerInterface;
		if (PlayerInterface != None)
		{
			return PlayerInterface.WriteProfileSettings(byte(Player.ControllerId), Profile);
		}
	}
	return false;
}

defaultproperties
{
	ProviderName="ProfileData"
	WriteAccessType=ACCESS_WriteAll
}
