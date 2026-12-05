class UIAction_SaveProfileSettings extends UIAction
	native;

var bool bIsDone;
var bool bWroteProfile;

event RegisterDelegate()
{
	local OnlineSubsystem OnlineSub;
	local OnlinePlayerInterface PlayerInt;
	local int ControllerId;

	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if (OnlineSub != None)
	{
		PlayerInt = OnlineSub.PlayerInterface;
		if (PlayerInt != OnlinePlayerInterface(None))
		{
			bIsDone = false;
			ControllerId = class'UIInteraction'.static.GetPlayerControllerId(PlayerIndex);
			if (ControllerId != INDEX_NONE)
			{
				PlayerInt.AddWriteProfileSettingsCompleteDelegate(byte(ControllerId), OnProfileWriteComplete);
			}
		}
	}
}

event ClearDelegate()
{
	local OnlineSubsystem OnlineSub;
	local OnlinePlayerInterface PlayerInt;
	local int ControllerId;

	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if (OnlineSub != None)
	{
		PlayerInt = OnlineSub.PlayerInterface;
		if (PlayerInt != OnlinePlayerInterface(None))
		{
			ControllerId = class'UIInteraction'.static.GetPlayerControllerId(PlayerIndex);
			if (ControllerId != INDEX_NONE)
			{
				PlayerInt.ClearWriteProfileSettingsCompleteDelegate(byte(ControllerId), OnProfileWriteComplete);
			}
		}
	}
}

function OnProfileWriteComplete(bool bWasSuccessful)
{
	ClearDelegate();
	bWroteProfile = bWasSuccessful;
	bIsDone = true;
}

defaultproperties
{
	bAutoTargetOwner=True
	bLatentExecution=True
	bAutoActivateOutputLinks=False
	OutputLinks(0)=(LinkDesc="Failure")
	OutputLinks(1)=(LinkDesc="Success")
	ObjName="Save Profile Settings"
	ObjCategory="Online"
}
