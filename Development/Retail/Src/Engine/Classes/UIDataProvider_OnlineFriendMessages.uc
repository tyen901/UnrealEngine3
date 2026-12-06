class UIDataProvider_OnlineFriendMessages extends UIDataProvider_OnlinePlayerDataBase
	implements(UIListElementCellProvider)
	native(UIPrivate)
	transient
	dependson(OnlineSubsystem);

var array<OnlineSubsystem.OnlineFriendMessage> Messages;
var const localized string SendingPlayerNameCol;
var const localized string bIsFriendInviteCol;
var const localized string bWasAcceptedCol;
var const localized string bWasDeniedCol;
var const localized string MessageCol;
var string LastInviteFrom;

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
				PlayerInterface.AddFriendMessageReceivedDelegate(byte(Player.ControllerId), OnFriendMessageReceived);
				PlayerInterface.AddFriendInviteReceivedDelegate(byte(Player.ControllerId), OnFriendInviteReceived);
				PlayerInterface.AddReceivedGameInviteDelegate(byte(Player.ControllerId), OnGameInviteReceived);
				ReadMessages();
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
			PlayerInterface.ClearFriendMessageReceivedDelegate(byte(Player.ControllerId), OnFriendMessageReceived);
			PlayerInterface.ClearFriendInviteReceivedDelegate(byte(Player.ControllerId), OnFriendInviteReceived);
			PlayerInterface.ClearReceivedGameInviteDelegate(byte(Player.ControllerId), OnGameInviteReceived);
		}
	}
	Super.OnUnregister();
}

function ReadMessages()
{
	local OnlineSubsystem OnlineSub;
	local OnlinePlayerInterface PlayerInterface;

	Messages.Length = 0;
	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if (OnlineSub != None)
	{
		PlayerInterface = OnlineSub.PlayerInterface;
		if (PlayerInterface != None)
		{
			PlayerInterface.GetFriendMessages(byte(Player.ControllerId), Messages);
		}
	}
	NotifyPropertyChanged();
}

function OnFriendInviteReceived(byte LocalUserNum, OnlineSubsystem.UniqueNetId RequestingPlayer, string RequestingNick, string Message)
{
	ReadMessages();
}

function OnFriendMessageReceived(byte LocalUserNum, OnlineSubsystem.UniqueNetId SendingPlayer, string SendingNick, string Message)
{
	ReadMessages();
}

function OnLoginChange()
{
	ReadMessages();
}

function OnGameInviteReceived(byte LocalUserNum, string InviterName)
{
	LastInviteFrom = InviterName;
	ReadMessages();
}

defaultproperties
{
	SendingPlayerNameCol="Sender's Name"
	bIsFriendInviteCol="Friend Invitation"
	bWasAcceptedCol="Friend Was Accepted"
	bWasDeniedCol="Friend Was Denied"
	MessageCol="Message"
}
