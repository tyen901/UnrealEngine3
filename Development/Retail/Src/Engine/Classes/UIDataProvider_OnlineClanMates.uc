class UIDataProvider_OnlineClanMates extends UIDataProvider_OnlinePlayerDataBase
	implements(UIListElementCellProvider)
	native(UIPrivate)
	transient;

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
			}
		}
	}
}

function OnClanMatesReadComplete()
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
