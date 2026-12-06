class UIAction_GetNATType extends UIAction
	native
	config(UI)
	dependson(OnlineSubsystem);

var config bool bAlwaysOpen;

event bool GetNATType(out OnlineSubsystem.ENATType OutNATType)
{
	local bool Result;
	local OnlineSubsystem OnlineSub;
	local OnlineSystemInterface SystemInterface;

	Result = false;
	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if (OnlineSub != None)
	{
		SystemInterface = OnlineSub.SystemInterface;
		if (SystemInterface != OnlineSystemInterface(None))
		{
			OutNATType = SystemInterface.GetNATType();
			Result = true;
		}
	}
	return Result;
}

defaultproperties
{
	bAutoActivateOutputLinks=False
	OutputLinks(0)=(LinkDesc="Unknown")
	OutputLinks(1)=(LinkDesc="Open")
	OutputLinks(2)=(LinkDesc="Moderate")
	OutputLinks(3)=(LinkDesc="Strict")
	ObjName="Get NAT Type"
	ObjCategory="Online"
}
