class UIDataStore_OnlinePlayerData extends UIDataStore_Remote
	implements(UIListElementProvider)
	native(UIPrivate)
	transient
	config(Engine);

var UIDataProvider_OnlineFriends FriendsProvider;
var UIDataProvider_OnlinePlayers PlayersProvider;
var UIDataProvider_OnlineClanMates ClanMatesProvider;
var LocalPlayer Player;
var string PlayerNick;
var int NumNewDownloads;
var int NumTotalDownloads;
var config string ProfileSettingsClassName;
var class<OnlineProfileSettings> ProfileSettingsClass;
var UIDataProvider_OnlineProfileSettings ProfileProvider;
var UIDataProvider_OnlineFriendMessages FriendMessagesProvider;
var config string FriendsProviderClassName;
var class<UIDataProvider_OnlineFriends> FriendsProviderClass;
var config string PlayersProviderClassName;
var class<UIDataProvider_OnlinePlayers> PlayersProviderClass;
var config string ClanMatesProviderClassName;
var class<UIDataProvider_OnlineClanMates> ClanMatesProviderClass;
var config string FriendMessagesProviderClassName;
var class<UIDataProvider_OnlineFriendMessages> FriendMessagesProviderClass;

event OnRegister(LocalPlayer InPlayer)
{
	local OnlineSubsystem OnlineSub;
	local OnlinePlayerInterface PlayerInterface;

	Player = InPlayer;
	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if (OnlineSub != None)
	{
		PlayerInterface = OnlineSub.PlayerInterface;
		if (PlayerInterface != None)
		{
			PlayerInterface.AddLoginChangeDelegate(OnLoginChange, byte(Player.ControllerId));
		}
		if (OnlineSub.PlayerInterfaceEx != None)
		{
			OnlineSub.PlayerInterfaceEx.AddProfileDataChangedDelegate(byte(Player.ControllerId), OnPlayerDataChange);
		}
		if (OnlineSub.ContentInterface != None)
		{
			OnlineSub.ContentInterface.AddQueryAvailableDownloadsComplete(byte(Player.ControllerId), OnDownloadableContentQueryDone);
		}
	}
	OnLoginChange();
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
		}
		if (OnlineSub.PlayerInterfaceEx != None)
		{
			OnlineSub.PlayerInterfaceEx.ClearProfileDataChangedDelegate(byte(Player.ControllerId), OnPlayerDataChange);
		}
		if (OnlineSub.ContentInterface != None)
		{
			OnlineSub.ContentInterface.ClearQueryAvailableDownloadsComplete(byte(Player.ControllerId), OnDownloadableContentQueryDone);
		}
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
			if (OnlineSub.ContentInterface != None)
			{
				OnlineSub.ContentInterface.QueryAvailableDownloads(byte(Player.ControllerId));
			}
			PlayerNick = PlayerInterface.GetPlayerNickname(byte(Player.ControllerId));
			RefreshSubscribers();
		}
	}
}

function OnPlayerDataChange()
{
	local OnlineSubsystem OnlineSub;

	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if (OnlineSub != None)
	{
		if (OnlineSub.PlayerInterface != None)
		{
			PlayerNick = OnlineSub.PlayerInterface.GetPlayerNickname(byte(Player.ControllerId));
			RefreshSubscribers();
		}
	}
}

event RegisterDelegates()
{
	FriendsProvider.AddPropertyNotificationChangeRequest(OnProviderChanged);
	FriendMessagesProvider.AddPropertyNotificationChangeRequest(OnProviderChanged);
	PlayersProvider.AddPropertyNotificationChangeRequest(OnProviderChanged);
	ClanMatesProvider.AddPropertyNotificationChangeRequest(OnProviderChanged);
	ProfileProvider.AddPropertyNotificationChangeRequest(OnProviderChanged);
}

function OnProviderChanged(UIDataProvider SourceProvider, optional name PropTag)
{
	RefreshSubscribers(PropTag, true, SourceProvider);
}

function OnDownloadableContentQueryDone(bool bWasSuccessful)
{
	local OnlineSubsystem OnlineSub;

	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if ((OnlineSub != None) && OnlineSub.ContentInterface != None)
	{
		if (bWasSuccessful == true)
		{
			OnlineSub.ContentInterface.GetAvailableDownloadCounts(byte(Player.ControllerId), NumNewDownloads, NumTotalDownloads);
			RefreshSubscribers();
		}
	}
}

event bool SaveProfileData()
{
	if (ProfileProvider != None)
	{
		return ProfileProvider.SaveProfileData();
	}
	return false;
}

defaultproperties
{
	PlayerNick="PlayerNickNameHere"
	ProfileSettingsClassName="TdGame.TdProfileSettings"
	FriendsProviderClassName="TdGame.UIDataProvider_TdOnlineFriends"
	FriendMessagesProviderClassName="TdGame.UIDataProvider_TdOnlineFriendMessages"
	Tag='OnlinePlayerData'
}
