class UIAction_ShowLoginUI extends UIAction
	native;

var bool bIsDone;
var() bool bShowOnlineOnly;

event ShowUI()
{
	local OnlineSubsystem OnlineSub;
	local OnlinePlayerInterface PlayerInt;

	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if (OnlineSub != None)
	{
		PlayerInt = OnlineSub.PlayerInterface;
		if (PlayerInt != OnlinePlayerInterface(None))
		{
			PlayerInt.AddLoginChangeDelegate(OnLoginChanged);
			PlayerInt.AddLoginCancelledDelegate(OnLoginCancelled);
			if (!PlayerInt.ShowLoginUI(bShowOnlineOnly))
			{
				PlayerInt.ClearLoginChangeDelegate(OnLoginChanged);
				PlayerInt.ClearLoginCancelledDelegate(OnLoginCancelled);
				bIsDone = true;
			}
		}
		else
		{
			bIsDone = true;
		}
	}
	else
	{
		bIsDone = true;
	}
}

function OnLoginChanged()
{
	local OnlineSubsystem OnlineSub;
	local OnlinePlayerInterface PlayerInt;

	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if (OnlineSub != None)
	{
		PlayerInt = OnlineSub.PlayerInterface;
		if (PlayerInt != OnlinePlayerInterface(None))
		{
			PlayerInt.ClearLoginChangeDelegate(OnLoginChanged);
			PlayerInt.ClearLoginCancelledDelegate(OnLoginCancelled);
		}
	}
	bIsDone = true;
}

function OnLoginCancelled()
{
	local OnlineSubsystem OnlineSub;
	local OnlinePlayerInterface PlayerInt;

	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if (OnlineSub != None)
	{
		PlayerInt = OnlineSub.PlayerInterface;
		if (PlayerInt != OnlinePlayerInterface(None))
		{
			PlayerInt.ClearLoginChangeDelegate(OnLoginChanged);
			PlayerInt.ClearLoginCancelledDelegate(OnLoginCancelled);
		}
	}
	bIsDone = true;
}

defaultproperties
{
	bAutoTargetOwner=True
	bLatentExecution=True
	ObjName="Show Login UI"
	ObjCategory="Online"
}
