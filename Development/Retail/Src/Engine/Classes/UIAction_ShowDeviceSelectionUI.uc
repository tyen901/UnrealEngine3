class UIAction_ShowDeviceSelectionUI extends UIAction
	native;

var() int SizeNeeded;
var() bool bForceShowUI;
var bool bIsDone;
var bool bResult;
var() int DeviceID;
var() string DeviceName;

event SelectDevice()
{
	local OnlineSubsystem OnlineSub;
	local OnlinePlayerInterfaceEx PlayerIntEx;

	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if (OnlineSub != None)
	{
		PlayerIntEx = OnlineSub.PlayerInterfaceEx;
		if (PlayerIntEx != OnlinePlayerInterfaceEx(None))
		{
			PlayerIntEx.AddDeviceSelectionDoneDelegate(byte(class'UIInteraction'.static.GetPlayerControllerId(PlayerIndex)), OnDeviceSelectionComplete);
			if (PlayerIntEx.ShowDeviceSelectionUI(byte(class'UIInteraction'.static.GetPlayerControllerId(PlayerIndex)), SizeNeeded, bForceShowUI) == false)
			{
				PlayerIntEx.ClearDeviceSelectionDoneDelegate(byte(class'UIInteraction'.static.GetPlayerControllerId(PlayerIndex)), OnDeviceSelectionComplete);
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

function OnDeviceSelectionComplete(bool bWasSuccessful)
{
	local OnlineSubsystem OnlineSub;
	local OnlinePlayerInterfaceEx PlayerIntEx;

	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if (OnlineSub != None)
	{
		PlayerIntEx = OnlineSub.PlayerInterfaceEx;
		if (PlayerIntEx != OnlinePlayerInterfaceEx(None))
		{
			PlayerIntEx.ClearDeviceSelectionDoneDelegate(byte(class'UIInteraction'.static.GetPlayerControllerId(PlayerIndex)), OnDeviceSelectionComplete);
			if (bWasSuccessful == true)
			{
				DeviceID = PlayerIntEx.GetDeviceSelectionResults(byte(class'UIInteraction'.static.GetPlayerControllerId(PlayerIndex)), DeviceName);
				WriteToVariables();
				bResult = true;
			}
		}
	}
	bIsDone = true;
}

native function WriteToVariables();

defaultproperties
{
	bLatentExecution=True
	bAutoActivateOutputLinks=False
	OutputLinks(0)=(LinkDesc="Failure")
	OutputLinks(1)=(LinkDesc="Success")
	VariableLinks.Empty
	VariableLinks(0)=(ExpectedType=class'SeqVar_String',LinkDesc="Device Name",PropertyName=DeviceName,bWriteable=True,MinVars=1,MaxVars=255)
	VariableLinks(1)=(ExpectedType=class'SeqVar_Int',LinkDesc="DeviceID",PropertyName=DeviceID,bWriteable=True,bHidden=True,MinVars=1,MaxVars=255)
	VariableLinks(2)=(ExpectedType=class'SeqVar_Int',LinkDesc="Gamepad Id",PropertyName=GamepadID,bWriteable=True,bHidden=True,MinVars=1,MaxVars=255)
	ObjName="Select Media Device"
	ObjCategory="Online"
}
