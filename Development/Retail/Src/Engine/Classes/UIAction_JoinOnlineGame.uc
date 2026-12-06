class UIAction_JoinOnlineGame extends UIAction
	native
	dependson(OnlineGameSearch);

var OnlineGameSearch.OnlineGameSearchResult PendingGameJoin;
var WorldInfo CachedWorldInfo;
var bool bIsDone;
var bool bResult;

event JoinOnlineGame(byte ControllerId, OnlineGameSearch.OnlineGameSearchResult GameToJoin, WorldInfo InWorldInfo)
{
	local OnlineSubsystem OnlineSub;
	local OnlineGameInterface GameInterface;

	if (GameToJoin.GameSettings != None)
	{
		OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
		if (OnlineSub != None)
		{
			GameInterface = OnlineSub.GameInterface;
			if (GameInterface != OnlineGameInterface(None))
			{
				CachedWorldInfo = InWorldInfo;
				PendingGameJoin = GameToJoin;
				GameInterface.AddJoinOnlineGameCompleteDelegate(OnJoinGameComplete);
				if (!GameInterface.JoinOnlineGame(ControllerId, GameToJoin))
				{
					OnJoinGameComplete(false);
				}
			}
		}
	}
	else
	{
		OnJoinGameComplete(false);
	}
}

function OnJoinGameComplete(bool bWasSuccessful)
{
	local OnlineSubsystem OnlineSub;
	local string URL;

	bIsDone = true;
	bResult = bWasSuccessful;
	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if ((OnlineSub != None) && (OnlineSub.GameInterface != OnlineGameInterface(None)))
	{
		if (bWasSuccessful)
		{
			if (OnlineSub.GameInterface.GetResolvedConnectString(URL))
			{
				URL = BuildJoinURL(URL);
				CachedWorldInfo.ConsoleCommand(URL);
			}
			else
			{
				bResult = false;
			}
		}
		OnlineSub.GameInterface.ClearJoinOnlineGameCompleteDelegate(OnJoinGameComplete);
	}
	CachedWorldInfo = None;
}

function string BuildJoinURL(string ResolvedConnectionURL)
{
	return "open " $ ResolvedConnectionURL;
}

defaultproperties
{
	bAutoTargetOwner=True
	bLatentExecution=True
	bAutoActivateOutputLinks=False
	OutputLinks(0)=(Links=(),LinkDesc="Failure",bHasImpulse=False,bDisabled=False,bDisabledPIE=False,LinkedOp=None,ActivateDelay=0,DrawY=0,bHidden=False)
	OutputLinks(1)=(Links=(),LinkDesc="Success",bHasImpulse=False,bDisabled=False,bDisabledPIE=False,LinkedOp=None,ActivateDelay=0,DrawY=0,bHidden=False)
	ObjName="Join Online Game"
	ObjCategory="Online"
}
