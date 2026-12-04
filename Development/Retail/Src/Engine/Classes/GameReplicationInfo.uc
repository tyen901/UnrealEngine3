class GameReplicationInfo extends ReplicationInfo
	native(ReplicationInfo)
	config(Game)
	nativereplication;

var class<GameInfo> GameClass;
var CurrentGameDataStore CurrentGameData;
var bool bStopCountDown;
var repnotify bool bMatchHasBegun;
var repnotify bool bMatchIsOver;
var bool bNeedsOnlineCleanup;
var bool bIsArbitrated;
var bool bTrackStats;
var databinding int RemainingTime;
var databinding int ElapsedTime;
var databinding int RemainingMinute;
var databinding float SecondCount;
var databinding int GoalScore;
var databinding int TimeLimit;
var databinding int MaxLives;
var databinding array<TeamInfo> Teams;
var() globalconfig databinding string ServerName;
var() globalconfig databinding string ShortName;
var() globalconfig databinding string AdminName;
var() globalconfig databinding string AdminEmail;
var() globalconfig databinding int ServerRegion;
var() globalconfig databinding string MessageOfTheDay;
var databinding Actor Winner;
var array<PlayerReplicationInfo> PRIArray;
var array<PlayerReplicationInfo> InactivePRIArray;
var int MatchID;

cpptext
{
	INT* GetOptimizedRepList(BYTE* Recent, FPropertyRetirement* Retire, INT* Ptr, UPackageMap* Map, UActorChannel* Channel);
}

replication
{
	if (bNetDirty && Role == ROLE_Authority)
		bStopCountDown, bMatchHasBegun, bMatchIsOver, Winner, MatchID;

	if (!bNetInitial && bNetDirty && Role == ROLE_Authority)
		RemainingMinute;

	if (bNetInitial && Role == ROLE_Authority)
		GameClass, bIsArbitrated, bTrackStats, RemainingTime, ElapsedTime, GoalScore, TimeLimit, MaxLives,
		ServerName, ShortName, AdminName, AdminEmail, ServerRegion, MessageOfTheDay;
}

simulated event PostBeginPlay()
{
	local PlayerReplicationInfo PRI;
	local TeamInfo TI;

	if (WorldInfo.NetMode == NM_Client)
	{
		ServerName = "";
		AdminName = "";
		AdminEmail = "";
		MessageOfTheDay = "";
	}

	SecondCount = WorldInfo.TimeSeconds;
	SetTimer(WorldInfo.TimeDilation, true);
	WorldInfo.GRI = self;
	InitializeGameDataStore();

	foreach DynamicActors(class'PlayerReplicationInfo', PRI)
	{
		AddPRI(PRI);
	}

	foreach DynamicActors(class'TeamInfo', TI)
	{
		if (TI.TeamIndex >= 0)
		{
			SetTeam(TI.TeamIndex, TI);
		}
	}

	bNeedsOnlineCleanup = true;
}

function Reset()
{
	Super.Reset();
	Winner = None;
}

simulated event Destroyed()
{
	Super.Destroyed();
	CleanupGameDataStore();
}

simulated event Timer()
{
	if (WorldInfo.Game == None || WorldInfo.Game.MatchIsInProgress())
	{
		ElapsedTime++;
	}

	if (WorldInfo.NetMode == NM_Client)
	{
		if (RemainingMinute != 0)
		{
			RemainingTime = RemainingMinute;
			RemainingMinute = 0;
		}
	}

	if (RemainingTime > 0 && !bStopCountDown)
	{
		RemainingTime--;
		if (WorldInfo.NetMode != NM_Client)
		{
			if (RemainingTime % 60 == 0)
			{
				RemainingMinute = RemainingTime;
			}
		}
	}

	SetTimer(WorldInfo.TimeDilation, true);
}

simulated native virtual function bool OnSameTeam(Actor A, Actor B);

simulated function PlayerReplicationInfo FindPlayerByID(int PlayerId)
{
	local int I;

	for (I = 0; I < PRIArray.Length; I++)
	{
		if (PRIArray[I].PlayerID == PlayerId)
		{
			return PRIArray[I];
		}
	}

	return None;
}

simulated function AddPRI(PlayerReplicationInfo PRI)
{
	local int I;

	if (!PRI.bIsInactive)
	{
		for (I = 0; I < PRIArray.Length; I++)
		{
			if (PRIArray[I] == PRI)
			{
				return;
			}
		}
		PRIArray[PRIArray.Length] = PRI;
	}
	else if (InactivePRIArray.Find(PRI) == INDEX_NONE)
	{
		InactivePRIArray[InactivePRIArray.Length] = PRI;
	}

	if (CurrentGameData == None)
	{
		InitializeGameDataStore();
	}
	if (CurrentGameData != None)
	{
		CurrentGameData.AddPlayerDataProvider(PRI);
	}
}

simulated function RemovePRI(PlayerReplicationInfo PRI)
{
	local int I;

	for (I = 0; I < PRIArray.Length; I++)
	{
		if (PRIArray[I] == PRI)
		{
			if (CurrentGameData != None)
			{
				CurrentGameData.RemovePlayerDataProvider(PRI);
			}
			PRIArray.Remove(I, 1);
			return;
		}
	}
}

simulated function SetTeam(int Index, TeamInfo TI)
{
	if (Index >= 0)
	{
		if (CurrentGameData == None)
		{
			InitializeGameDataStore();
		}
		if (CurrentGameData != None)
		{
			if (Index < Teams.Length && Teams[Index] != None)
			{
				CurrentGameData.RemoveTeamDataProvider(Teams[Index]);
			}
			if (TI != None)
			{
				CurrentGameData.AddTeamDataProvider(TI);
			}
		}

		Teams[Index] = TI;
	}
}

simulated function GetPRIArray(out array<PlayerReplicationInfo> pris)
{
	local int I, Num;

	pris.Remove(0, pris.Length);
	for (I = 0; I < PRIArray.Length; I++)
	{
		if (PRIArray[I] != None)
		{
			pris[Num++] = PRIArray[I];
		}
	}
}

simulated function bool InOrder(PlayerReplicationInfo P1, PlayerReplicationInfo P2)
{
	if (P1.bOnlySpectator)
	{
		return P2.bOnlySpectator;
	}
	else if (P2.bOnlySpectator)
	{
		return true;
	}

	if (P1.Score < P2.Score)
	{
		return false;
	}
	if (P1.Score == P2.Score)
	{
		if (P1.Deaths > P2.Deaths)
		{
			return false;
		}
		if (P1.Deaths == P2.Deaths && PlayerController(P2.Owner) != None
			&& LocalPlayer(PlayerController(P2.Owner).Player) != None)
		{
			return false;
		}
	}

	return true;
}

simulated function SortPRIArray()
{
	local int I, J;
	local PlayerReplicationInfo tmp;

	for (I = 0; I < PRIArray.Length - 1; I++)
	{
		for (J = I + 1; J < PRIArray.Length; J++)
		{
			if (!InOrder(PRIArray[I], PRIArray[J]))
			{
				tmp = PRIArray[I];
				PRIArray[I] = PRIArray[J];
				PRIArray[J] = tmp;
			}
		}
	}
}

simulated event ReplicatedEvent(name VarName)
{
	if (VarName == 'bMatchHasBegun')
	{
		if (bMatchHasBegun)
		{
			WorldInfo.NotifyMatchStarted();
			OnlineSession_StartMatch();
		}
	}
	else if (VarName == 'bMatchIsOver')
	{
		if (bMatchIsOver)
		{
			EndGame();
		}
	}
	else
	{
		Super.ReplicatedEvent(VarName);
	}
}

simulated function InitializeGameDataStore()
{
	local DataStoreClient DataStoreManager;

	DataStoreManager = class'UIInteraction'.static.GetDataStoreClient();
	if (DataStoreManager != None)
	{
		CurrentGameData = CurrentGameDataStore(DataStoreManager.FindDataStore('CurrentGame'));
		if (CurrentGameData != None)
		{
			CurrentGameData.CreateGameDataProvider(self);
		}
	}
}

simulated function CleanupGameDataStore()
{
	if (CurrentGameData != None)
	{
		CurrentGameData.ClearDataProviders();
	}
	CurrentGameData = None;
}

simulated function StartMatch()
{
	if (WorldInfo.NetMode != NM_Standalone && !bMatchHasBegun)
	{
		OnlineSession_StartMatch();
	}
	bMatchHasBegun = true;
}

simulated function EndGame()
{
	bMatchIsOver = true;
	if (WorldInfo.NetMode != NM_Standalone)
	{
		OnlineSession_EndMatch();
	}
}

simulated function OnlineGameInterface GetOnlineGameInterface()
{
	local OnlineSubsystem OnlineSub;

	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if (OnlineSub != None)
	{
		return OnlineSub.GameInterface;
	}
	return None;
}

simulated event OnlineSession_StartMatch()
{
	local OnlineGameInterface GI;

	if (WorldInfo.NetMode == NM_Client)
	{
		GI = GetOnlineGameInterface();
		if (GI != None)
		{
			GI.StartOnlineGame();
		}
	}
}

simulated event OnlineSession_EndMatch()
{
	local OnlineGameInterface GI;

	GI = GetOnlineGameInterface();
	if (WorldInfo.NetMode == NM_Client)
	{
		if (GI != None)
		{
			if (bNeedsOnlineCleanup && !bIsArbitrated)
			{
				GI.EndOnlineGame();
			}
		}
	}
}

simulated event OnlineSession_EndSession(bool bForced)
{
	local OnlineGameInterface GI;

	GI = GetOnlineGameInterface();
	if (bForced || WorldInfo.NetMode != NM_Standalone)
	{
		if (bNeedsOnlineCleanup)
		{
			GI.DestroyOnlineGame();
		}
	}
}

simulated function bool IsMultiplayerGame()
{
	return WorldInfo.NetMode != NM_Standalone;
}

simulated function bool AllowViewTargetSwitching()
{
	return false;
}

simulated function bool IsCoopMultiplayerGame()
{
	return false;
}

simulated function bool PreventPause()
{
	return false;
}

simulated function bool ShouldShowGore()
{
	return true;
}

defaultproperties
{
	bStopCountDown=True
	ServerName="Mirror's Edge Server"
	ShortName="ME Server"
	MessageOfTheDay="Welcome to Mirror's Edge!"
	TickGroup=TG_DuringAsyncWork
}
