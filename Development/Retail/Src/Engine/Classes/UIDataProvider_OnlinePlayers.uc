class UIDataProvider_OnlinePlayers extends UIDataProvider_OnlinePlayerDataBase
	implements(UIListElementCellProvider)
	native(UIPrivate)
	transient
	dependson(OnlineSubsystem);

var array<OnlineSubsystem.OnlinePlayer> PlayersList;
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
	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if (Player != None)
	{
		if (OnlineSub != None)
		{
			PlayerInterface = OnlineSub.PlayerInterface;
			if (PlayerInterface != None)
			{
			}
		}
	}
}

function OnPlayersReadComplete()
{
	local OnlineSubsystem OnlineSub;
	local OnlinePlayerInterface PlayerInterface;

	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if (OnlineSub != None)
	{
		PlayerInterface = OnlineSub.PlayerInterface;
		if (PlayerInterface != None)
		{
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
