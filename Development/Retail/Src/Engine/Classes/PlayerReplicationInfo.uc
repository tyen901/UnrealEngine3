class PlayerReplicationInfo extends ReplicationInfo
	native
	nativereplication
	notplaceable
	hidecategories(Navigation, Movement, Collision);

struct native AutomatedTestingDatum
{
	var int NumberOfMatchesPlayed;
	var int NumMapListCyclesDone;
};

var databinding float Score;
var databinding float Deaths;
var byte Ping;
var byte PacketLoss;
var Actor PlayerLocationHint;
var databinding int NumLives;
var databinding repnotify string PlayerName;
var databinding repnotify string PlayerAlias;
var string OldName;
var int PlayerId;
var repnotify TeamInfo Team;
var int TeamId;
var databinding bool bAdmin;
var databinding bool bIsFemale;
var databinding bool bIsSpectator;
var databinding bool bOnlySpectator;
var databinding bool bWaitingPlayer;
var databinding bool bReadyToPlay;
var databinding bool bOutOfLives;
var databinding bool bBot;
var databinding bool bHasFlag;
var databinding bool bHasBeenWelcomed;
var repnotify bool bIsInactive;
var bool bFromPreviousLevel;
var bool bControllerVibrationAllowed;
var int StartTime;
var localized string StringDead;
var localized string StringSpectating;
var localized string StringUnknown;
var databinding int Kills;
var class<GameMessage> GameMessageClass;
var float ExactPing;
var string SavedNetworkAddress;
var repnotify OnlineSubsystem.UniqueNetId UniqueId;
var AutomatedTestingDatum AutomatedTestingData;

replication
{
	if (bNetDirty && Role == ROLE_Authority)
		Score, Deaths, PlayerLocationHint, PlayerName, PlayerAlias, Team, TeamId, bAdmin, bIsFemale,
			bIsSpectator, bOnlySpectator, bWaitingPlayer, bReadyToPlay, bOutOfLives, bHasFlag,
			bControllerVibrationAllowed, StartTime, UniqueId;

	if (bNetDirty && Role == ROLE_Authority && !bNetOwner)
		Ping, PacketLoss;

	if (bNetInitial && Role == ROLE_Authority)
		PlayerId, bBot, bIsInactive;
}

native final function bool AreUniqueNetIdsEqual(PlayerReplicationInfo OtherPRI);

native function string GetPlayerAlias();

simulated event PostBeginPlay()
{
	if (WorldInfo.GRI != None)
	{
		WorldInfo.GRI.AddPRI(self);
	}
	if (Role < ROLE_Authority)
	{
		return;
	}
	if (AIController(Owner) != None)
	{
		bBot = true;
	}
	StartTime = WorldInfo.GRI.ElapsedTime;
	Timer();
	SetTimer((1.5 + FRand()), true);
}

simulated function ClientInitialize(Controller C)
{
	local Actor A;

	SetOwner(C);
	if (PlayerController(C) != None)
	{
		BindPlayerOwnerDataProvider();
		if (Team != default.Team)
		{
			foreach AllActors(class'Actor', A)
			{
				A.NotifyLocalPlayerTeamReceived();
			}
		}
	}
}

simulated event ReplicatedEvent(name VarName)
{
	local Pawn P;
	local PlayerController PC;
	local int WelcomeMessageNum;
	local Actor A;
	local OnlineSubsystem Online;

	if (VarName == 'Team')
	{
		foreach DynamicActors(class'Pawn', P)
		{
			if (P.PlayerReplicationInfo == self)
			{
				P.NotifyTeamChanged();
				break;
			}
		}
		foreach LocalPlayerControllers(class'PlayerController', PC)
		{
			if (PC.PlayerReplicationInfo == self)
			{
				foreach AllActors(class'Actor', A)
				{
					A.NotifyLocalPlayerTeamReceived();
				}
			}
			break;
		}
	}
	else if (VarName == 'PlayerName')
	{
		if (IsInvalidName())
		{
			return;
		}
		if (WorldInfo.TimeSeconds < 2.0)
		{
			bHasBeenWelcomed = true;
			OldName = PlayerName;
			return;
		}
		if (bHasBeenWelcomed)
		{
			if (ShouldBroadCastWelcomeMessage())
			{
				foreach LocalPlayerControllers(class'PlayerController', PC)
				{
					PC.ReceiveLocalizedMessage(GameMessageClass, 2, self);
				}
			}
		}
		else
		{
			if (bOnlySpectator)
			{
				WelcomeMessageNum = 16;
			}
			else
			{
				WelcomeMessageNum = 1;
			}
			bHasBeenWelcomed = true;
			if (ShouldBroadCastWelcomeMessage())
			{
				foreach LocalPlayerControllers(class'PlayerController', PC)
				{
					PC.ReceiveLocalizedMessage(GameMessageClass, WelcomeMessageNum, self);
				}
			}
		}
		OldName = PlayerName;
	}
	else if (VarName == 'UniqueId')
	{
		Online = class'GameEngine'.static.GetOnlineSubsystem();
		if (((Online != None) && NotEqual_InterfaceInterface(Online.GameInterface, OnlineGameInterface(None))) && (Online.GameInterface.GetGameSettings() != None))
		{
			Online.GameInterface.RegisterPlayer(UniqueId, false);
		}
	}
	else if (VarName == 'bIsInactive')
	{
		WorldInfo.GRI.RemovePRI(self);
		WorldInfo.GRI.AddPRI(self);
	}
}

native final function UpdatePing(float TimeStamp);

simulated function bool ShouldBroadCastWelcomeMessage()
{
	return (!bIsInactive) && (WorldInfo.NetMode != NM_Standalone);
}

simulated event Destroyed()
{
	local PlayerController PC;
	local OnlineSubsystem OnlineSub;
	local OnlineSubsystem.UniqueNetId ZeroId;

	if (WorldInfo.GRI != None)
	{
		WorldInfo.GRI.RemovePRI(self);
	}
	if (ShouldBroadCastWelcomeMessage())
	{
		foreach LocalPlayerControllers(class'PlayerController', PC)
		{
			PC.ReceiveLocalizedMessage(GameMessageClass, 4, self);
		}
	}
	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if (((((WorldInfo.NetMode == NM_Client) && (OnlineSub != None)) && NotEqual_InterfaceInterface(OnlineSub.GameInterface, OnlineGameInterface(None))) && (OnlineSub.GameInterface.GetGameSettings() != None)) && (UniqueId != ZeroId))
	{
		OnlineSub.GameInterface.UnregisterPlayer(UniqueId);
	}
	Super.Destroyed();
}

function Reset()
{
	Super.Reset();
	Score = 0.0;
	Kills = 0;
	Deaths = 0.0;
	bReadyToPlay = false;
	NumLives = 0;
	bOutOfLives = false;
	bForceNetUpdate = true;
}

simulated function string GetHumanReadableName()
{
	return PlayerName;
}

simulated function string GetLocationName()
{
	local string LocationString;

	if (PlayerLocationHint == None)
	{
		return StringSpectating;
	}
	LocationString = PlayerLocationHint.GetLocationStringFor(self);
	return (LocationString == "") ? StringUnknown : LocationString;
}

function UpdatePlayerLocation()
{
	local Volume V;
	local Volume Best;
	local Pawn P;

	if (Controller(Owner) != None)
	{
		P = Controller(Owner).Pawn;
	}
	if (P == None)
	{
		PlayerLocationHint = None;
		return;
	}
	foreach P.TouchingActors(class'Volume', V)
	{
		if (V.LocationName == "")
		{
			continue;
		}
		if ((Best != None) && (V.LocationPriority <= Best.LocationPriority))
		{
			continue;
		}
		if (V.Encompasses(P))
		{
			Best = V;
		}
	}
	PlayerLocationHint = ((Best != None) ? Best : P.WorldInfo);
}

simulated function DisplayDebug(HUD HUD, out float YL, out float YPos)
{
	local float XS;
	local float YS;

	if (Team == None)
	{
		HUD.Canvas.SetDrawColor(255, 255, 0);
	}
	else if (Team.TeamIndex == 0)
	{
		HUD.Canvas.SetDrawColor(255, 0, 0);
	}
	else
	{
		HUD.Canvas.SetDrawColor(64, 64, 255);
	}
	HUD.Canvas.SetPos(4.0, YPos);
	HUD.Canvas.Font = class'Engine'.static.GetSmallFont();
	HUD.Canvas.StrLen((((PlayerName @ "[") $ GetPlayerAlias()) $ "]"), XS, YS);
	HUD.Canvas.DrawText((((PlayerName @ "[") $ GetPlayerAlias()) $ "]"));
	HUD.Canvas.SetPos((4.0 + XS), YPos);
	HUD.Canvas.Font = class'Engine'.static.GetTinyFont();
	HUD.Canvas.SetDrawColor(255, 255, 0);
	if (bHasFlag)
	{
		HUD.Canvas.DrawText("   has flag ");
	}
	YPos += YS;
	HUD.Canvas.SetPos(4.0, YPos);
	if ((!bBot) && (PlayerController(HUD.Owner).ViewTarget != PlayerController(HUD.Owner).Pawn))
	{
		HUD.Canvas.SetDrawColor(128, 128, 255);
		HUD.Canvas.DrawText(((((((((("      bIsSpec:" @ string(bIsSpectator)) @ "OnlySpec:") $ string(bOnlySpectator)) @ "Waiting:") $ string(bWaitingPlayer)) @ "Ready:") $ string(bReadyToPlay)) @ "OutOfLives:") $ string(bOutOfLives)));
		YPos += YL;
		HUD.Canvas.SetPos(4.0, YPos);
	}
}

event Timer()
{
	UpdatePlayerLocation();
	SetTimer((1.5 + FRand()), true);
}

event SetPlayerName(string S)
{
	PlayerName = S;
	if ((WorldInfo.NetMode == NM_Standalone) || (WorldInfo.NetMode == NM_ListenServer))
	{
		ReplicatedEvent('PlayerName');
	}
	OldName = PlayerName;
	bForceNetUpdate = true;
}

function SetWaitingPlayer(bool B)
{
	bIsSpectator = B;
	bWaitingPlayer = B;
	bForceNetUpdate = true;
}

function PlayerReplicationInfo Duplicate()
{
	local PlayerReplicationInfo NewPRI;

	NewPRI = Spawn(Class);
	CopyProperties(NewPRI);
	return NewPRI;
}

function OverrideWith(PlayerReplicationInfo PRI)
{
	bIsSpectator = PRI.bIsSpectator;
	bOnlySpectator = PRI.bOnlySpectator;
	bWaitingPlayer = PRI.bWaitingPlayer;
	bReadyToPlay = PRI.bReadyToPlay;
	bOutOfLives = (PRI.bOutOfLives || bOutOfLives);
	Team = PRI.Team;
	TeamId = PRI.TeamId;
}

function CopyProperties(PlayerReplicationInfo PRI)
{
	PRI.Score = Score;
	PRI.Deaths = Deaths;
	PRI.Ping = Ping;
	PRI.NumLives = NumLives;
	PRI.PlayerName = PlayerName;
	PRI.PlayerId = PlayerId;
	PRI.StartTime = StartTime;
	PRI.Kills = Kills;
	PRI.bOutOfLives = bOutOfLives;
	PRI.SavedNetworkAddress = SavedNetworkAddress;
	PRI.Team = Team;
	PRI.UniqueId = UniqueId;
	PRI.AutomatedTestingData = AutomatedTestingData;
}

function SeamlessTravelTo(PlayerReplicationInfo NewPRI)
{
	CopyProperties(NewPRI);
	NewPRI.bOnlySpectator = bOnlySpectator;
}

simulated function BindPlayerOwnerDataProvider()
{
	local PlayerController PlayerOwner;
	local LocalPlayer LP;
	local DataStoreClient DataStoreManager;
	local CurrentGameDataStore CurrentGameData;
	local PlayerDataProvider DataProvider;

	PlayerOwner = PlayerController(Owner);
	if (PlayerOwner != None)
	{
		LP = LocalPlayer(PlayerOwner.Player);
		if (LP != None)
		{
			DataStoreManager = class'UIInteraction'.static.GetDataStoreClient();
			if (DataStoreManager != None)
			{
				CurrentGameData = CurrentGameDataStore(DataStoreManager.FindDataStore('CurrentGame'));
				if (CurrentGameData != None)
				{
					DataProvider = CurrentGameData.GetPlayerDataProvider(self);
					if (DataProvider != None)
					{
						PlayerOwner.SetPlayerDataProvider(DataProvider);
					}
				}
			}
		}
	}
}

simulated function bool IsLocalPlayerPRI()
{
	local PlayerController PC;
	local LocalPlayer LP;

	PC = PlayerController(Owner);
	if (PC != None)
	{
		LP = LocalPlayer(PC.Player);
		return LP != None;
	}
	return false;
}

native simulated function byte GetTeamNum();

simulated function bool IsInvalidName()
{
	local LocalPlayer LocPlayer;
	local PlayerController PC;
	local string ProfileName;
	local OnlineSubsystem OnlineSub;

	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if (OnlineSub != None)
	{
		PC = PlayerController(Owner);
		if (PC != None)
		{
			LocPlayer = LocalPlayer(PC.Player);
			if (((LocPlayer != None) && NotEqual_InterfaceInterface(OnlineSub.GameInterface, OnlineGameInterface(None))) && NotEqual_InterfaceInterface(OnlineSub.PlayerInterface, OnlinePlayerInterface(None)))
			{
				if (int(OnlineSub.PlayerInterface.GetLoginStatus(byte(LocPlayer.ControllerId))) == 2)
				{
					ProfileName = OnlineSub.PlayerInterface.GetPlayerNickname(byte(LocPlayer.ControllerId));
					if (ProfileName != PlayerName)
					{
						PC.SetName(ProfileName);
						return true;
					}
				}
			}
		}
	}
	return false;
}

function SetPlayerAlias(string NewAlias)
{
	PlayerAlias = NewAlias;
}

defaultproperties
{
	bControllerVibrationAllowed=True
	StringDead="Dead"
	StringSpectating="Spectating"
	StringUnknown="Unknown"
	GameMessageClass=class'GameMessage'
	TickGroup=TG_DuringAsyncWork
	NetUpdateFrequency=1
}
