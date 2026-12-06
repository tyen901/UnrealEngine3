class UIAction_GetLoggedInPlayerCount extends UIAction
	native
	dependson(OnlineSubsystem);

var int TotalLoggedIn;
var int NumOnlineEnabled;
var int NumLocalOnly;
var() int MaxPlayers;

event GetLoginStatus()
{
	local int PlayerIdx;
	local OnlineSubsystem OnlineSub;
	local OnlinePlayerInterface PlayerInterface;
	local OnlineSubsystem.ELoginStatus Status;

	TotalLoggedIn = 0;
	NumOnlineEnabled = 0;
	NumLocalOnly = 0;
	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if (OnlineSub != None)
	{
		PlayerInterface = OnlineSub.PlayerInterface;
		if (PlayerInterface != OnlinePlayerInterface(None))
		{
			for (PlayerIdx = 0; PlayerIdx < MaxPlayers; ++PlayerIdx)
			{
				Status = PlayerInterface.GetLoginStatus(byte(PlayerIdx));
				if (Status == LS_LoggedIn)
				{
					++TotalLoggedIn;
					++NumOnlineEnabled;
				}
				else if (Status == LS_UsingLocalProfile)
				{
					++TotalLoggedIn;
					++NumLocalOnly;
				}
			}
		}
	}
}

defaultproperties
{
	MaxPlayers=4
	VariableLinks(3)=(ExpectedType=class'SeqVar_Int',LinkDesc="Num with Online",PropertyName=NumOnlineEnabled,bWriteable=True,MinVars=1,MaxVars=255)
	VariableLinks(4)=(ExpectedType=class'SeqVar_Int',LinkDesc="Num Local Only",PropertyName=NumLocalOnly,bWriteable=True,MinVars=1,MaxVars=255)
	VariableLinks(5)=(ExpectedType=class'SeqVar_Int',LinkDesc="Num Total Signed-in",PropertyName=TotalLoggedIn,bWriteable=True,MinVars=1,MaxVars=255)
	ObjName="Get Logged-in Player Count"
	ObjCategory="Online"
}
