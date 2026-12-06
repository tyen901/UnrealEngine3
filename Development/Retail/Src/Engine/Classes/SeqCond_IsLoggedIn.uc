class SeqCond_IsLoggedIn extends SequenceCondition
	native
	hidecategories(Object);

var() int NumNeededLoggedIn;

event bool CheckLogins()
{
	local int LoggedInCount, Count;
	local OnlineSubsystem OnlineSub;
	local OnlinePlayerInterface PlayerInt;

	OnlineSub = Class'Engine.GameEngine'.static.GetOnlineSubsystem();
	if(OnlineSub != none)
	{
		PlayerInt = OnlineSub.PlayerInterface;
		if(NotEqual_InterfaceInterface(PlayerInt, OnlinePlayerInterface(none)))
		{
			Count = 0;
			J0x51:
			if(Count < NumNeededLoggedIn)
			{
				if(int(PlayerInt.GetLoginStatus(byte(Count))) >= int(1))
				{
					LoggedInCount++;
				}
				Count++;
				goto J0x51;
			}
		}
	}
	return LoggedInCount >= NumNeededLoggedIn;
}

defaultproperties
{
	OutputLinks(0)=(Links=none,LinkDesc="True",bHasImpulse=false,bDisabled=false,bDisabledPIE=false,LinkedOp=none,ActivateDelay=0.0000000,DrawY=0,bHidden=false)
	OutputLinks(1)=(Links=none,LinkDesc="False",bHasImpulse=false,bDisabled=false,bDisabledPIE=false,LinkedOp=none,ActivateDelay=0.0000000,DrawY=0,bHidden=false)
	VariableLinks(0)=(ExpectedType=Class'Engine.SeqVar_Int',LinkedVariables=none,LinkDesc="NeededLoggedIn",LinkVar="None",PropertyName="NumNeededLoggedIn",bWriteable=false,bHidden=false,MinVars=1,MaxVars=255,DrawX=0,CachedProperty=none)
	ObjName="Is Logged In"
}
