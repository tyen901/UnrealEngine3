class UIDataProvider_OnlineFriends extends UIDataProvider_OnlinePlayerDataBase
	implements(UIListElementCellProvider)
	native(UIPrivate)
	transient
	dependson(OnlineSubsystem);

var array<OnlineSubsystem.OnlineFriend> FriendsList;
var const localized string NickNameCol;
var const localized string PresenceInfoCol;
var const localized string bIsOnlineCol;
var const localized string bIsPlayingCol;
var const localized string bIsPlayingThisGameCol;
var const localized string bIsJoinableCol;
var const localized string bHasVoiceSupportCol;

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
				PlayerInterface.AddReadFriendsCompleteDelegate(byte(Player.ControllerId), OnFriendsReadComplete);
				PlayerInterface.ReadFriendsList(byte(Player.ControllerId));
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
			PlayerInterface.ClearReadFriendsCompleteDelegate(byte(Player.ControllerId), OnFriendsReadComplete);
			PlayerInterface.ClearLoginChangeDelegate(OnLoginChange, byte(Player.ControllerId));
		}
	}
	Super.OnUnregister();
}

function OnFriendsReadComplete(bool bWasSuccessful)
{
	local OnlineSubsystem OnlineSub;
	local OnlinePlayerInterface PlayerInterface;

	if (bWasSuccessful == true)
	{
		OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
		if (OnlineSub != None)
		{
			PlayerInterface = OnlineSub.PlayerInterface;
			if (PlayerInterface != None)
			{
				PlayerInterface.GetFriendsList(byte(Player.ControllerId), FriendsList);
			}
		}
		NotifyPropertyChanged();
	}
}

function OnLoginChange()
{
	local OnlineSubsystem OnlineSub;
	local OnlinePlayerInterface PlayerInterface;

	FriendsList.Length = 0;
	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if (OnlineSub != None)
	{
		PlayerInterface = OnlineSub.PlayerInterface;
		if (PlayerInterface != None)
		{
			if (PlayerInterface.ReadFriendsList(byte(Player.ControllerId)) == false)
			{
				NotifyPropertyChanged();
			}
		}
	}
}

event RefreshFriendsList()
{
	local OnlineSubsystem OnlineSub;
	local OnlinePlayerInterface PlayerInterface;

	if (Player != None)
	{
		OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
		if (OnlineSub != None)
		{
			PlayerInterface = OnlineSub.PlayerInterface;
			if (PlayerInterface != None)
			{
				PlayerInterface.ReadFriendsList(byte(Player.ControllerId));
			}
		}
	}
}

defaultproperties
{
	NickNameCol="Name"
	PresenceInfoCol="Online Status"
	bIsOnlineCol="Is Online"
	bIsPlayingCol="Is Playing"
	bIsPlayingThisGameCol="Is Playing This Game"
	bIsJoinableCol="Is Joinable"
	bHasVoiceSupportCol="Has Voice Support"
}
