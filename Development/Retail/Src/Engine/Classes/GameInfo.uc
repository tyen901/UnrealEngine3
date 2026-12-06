class GameInfo extends Info
	native
	config(Game)
	hidecategories(Navigation, Movement, Collision)
	dependson(OnlineSubsystem);

var bool TdPaused;
var const bool bEnableLOI;
var bool bRestartLevel;
var bool bPauseable;
var bool bTeamGame;
var bool bGameEnded;
var bool bOverTime;
var bool bDelayedStart;
var bool bWaitingToStartMatch;
var globalconfig bool bChangeLevels;
var bool bAlreadyChanged;
var bool bLoggingGame;
var globalconfig bool bAdminCanPause;
var bool bGameRestarted;
var bool bLevelChange;
var globalconfig bool bKickLiveIdlers;
var bool bUsingArbitration;
var bool bHasArbitratedHandshakeBegun;
var bool bNeedsEndGameHandshake;
var bool bIsEndGameHandshakeComplete;
var bool bHasEndGameHandshakeBegun;
var bool bFixedPlayerStart;
var bool bAutomatedPerfTesting;
var bool bAutoContinueToNextRound;
var bool bUsingAutomatedTestingMapList;
var bool bAutomatedTestingWithOpen;
var bool bDoingAFlyThrough;
var bool bCheckingForFragmentation;
var bool bCheckingForMemLeaks;
var bool bDoingMemStartupStats;
var bool bDoFearCostFallOff;
var bool bUseSeamlessTravel;
var bool bHasNetworkError;
var const bool bRequiresPushToTalk;
var float SavedGameSpeed;
var const float PauseGameSpeed;
var int AutomatedPerfRemainingTime;
var int AutomatedTestingMapIndex;
var globalconfig array<string> AutomatedMapTestingList;
var globalconfig int NumAutomatedMapTestingCycles;
var int NumberOfMatchesPlayed;
var int NumMapListCyclesDone;
var string AutomatedTestingExecCommandToRunAtStartMatch;
var string AutomatedMapTestingTransitionMap;
var string BugLocString;
var string BugRotString;
var array<PlayerController> PendingArbitrationPCs;
var array<PlayerController> ArbitrationPCs;
var globalconfig float ArbitrationHandshakeTimeout;
var globalconfig float GameDifficulty;
var globalconfig int GoreLevel;
var float GameSpeed;
var class<Pawn> DefaultPawnClass;
var class<ScoreBoard> ScoreBoardType;
var class<HUD> HUDType;
var globalconfig int MaxSpectators;
var int MaxSpectatorsAllowed;
var int NumSpectators;
var globalconfig int MaxPlayers;
var int MaxPlayersAllowed;
var int NumPlayers;
var int NumBots;
var int NumTravellingPlayers;
var int CurrentID;
var const localized string DefaultPlayerName;
var const localized string GameName;
var float FearCostFallOff;
var config int GoalScore;
var config int MaxLives;
var config int TimeLimit;
var class<LocalMessage> DeathMessageClass;
var class<GameMessage> GameMessageClass;
var Mutator BaseMutator;
var class<AccessControl> AccessControlClass;
var AccessControl AccessControl;
var GameRules GameRulesModifiers;
var class<BroadcastHandler> BroadcastHandlerClass;
var BroadcastHandler BroadcastHandler;
var class<PlayerController> PlayerControllerClass;
var class<PlayerReplicationInfo> PlayerReplicationInfoClass;
var string DialogueManagerClass;
var DialogueManager DialogueManager;
var(GameInfo) class<GameReplicationInfo> GameReplicationInfoClass;
var GameReplicationInfo GameReplicationInfo;
var globalconfig float MaxIdleTime;
var globalconfig float MaxTimeMargin;
var globalconfig float TimeMarginSlack;
var globalconfig float MinTimeMargin;
var array<PlayerReplicationInfo> InactivePRIArray;
var array<delegate<CanUnpause> > Pausers;
var OnlineSubsystem OnlineSub;
var OnlineGameInterface GameInterface;
var OnlineGameSettings GameSettings;
var class<OnlineStatsWrite> OnlineStatsWriteClass;
var CoverReplicator CoverReplicatorBase;
var const class<OnlineGameSettings> OnlineGameSettingsClass;
var string ServerOptions;

event PreBeginPlay()
{
	if (GameInterface != None)
	{
		GameSettings = GameInterface.GetGameSettings();
		if (GameSettings != None)
		{
			bUsingArbitration = GameSettings.bUsesArbitration;
		}
	}

	SetGameSpeed(GameSpeed);
	GameReplicationInfo = Spawn(GameReplicationInfoClass);
	WorldInfo.GRI = GameReplicationInfo;
	GameReplicationInfo.bIsArbitrated = bUsingArbitration;
	InitGameReplicationInfo();

	if (DialogueManagerClass != "")
	{
		DialogueManager = Spawn(class<DialogueManager>(DynamicLoadObject(DialogueManagerClass, class'Class')));
	}
}

function string FindPlayerByID(int PlayerId)
{
	local PlayerReplicationInfo PRI;

	PRI = GameReplicationInfo.FindPlayerByID(PlayerId);
	if (PRI != None)
	{
		return PRI.PlayerName;
	}
	return "";
}

static function bool UseLowGore(WorldInfo WI)
{
	return default.GoreLevel > 0 && WI.NetMode != NM_DedicatedServer;
}

function CoverReplicator GetCoverReplicator()
{
	if (CoverReplicatorBase == None && WorldInfo.NetMode != NM_Standalone)
	{
		CoverReplicatorBase = Spawn(class'CoverReplicator');
	}
	return CoverReplicatorBase;
}

event PostBeginPlay()
{
	if (MaxIdleTime > 0)
	{
		MaxIdleTime = FMax(MaxIdleTime, 20);
	}
	if (WorldInfo.NetMode == NM_DedicatedServer)
	{
		UpdateGameSettings();
	}
}

function Reset()
{
	Super.Reset();
	bGameEnded = false;
	bOverTime = false;
	InitGameReplicationInfo();
}

function bool ShouldReset(Actor ActorToReset)
{
	return true;
}

function ResetLevel()
{
	local Controller C;
	local Actor A;
	local Sequence GameSeq;
	local array<SequenceObject> AllSeqEvents;
	local int I;

	foreach WorldInfo.AllControllers(class'Controller', C)
	{
		if (PlayerController(C) != None)
		{
			PlayerController(C).ClientReset();
		}
		C.Reset();
	}
	foreach AllActors(class'Actor', A)
	{
		if (A != self && !A.IsA('Controller') && ShouldReset(A))
		{
			A.Reset();
		}
	}

	Reset();
	GameSeq = WorldInfo.GetGameSequence();
	if (GameSeq != None)
	{
		GameSeq.Reset();
		GameSeq.FindSeqObjectsByClass(class'SeqEvent_LevelReset', true, AllSeqEvents);
		for (I = 0; I < AllSeqEvents.Length; I++)
		{
			SeqEvent_LevelReset(AllSeqEvents[I]).CheckActivate(WorldInfo, None);
		}
	}
}

event Timer()
{
	BroadcastHandler.UpdateSentText();
	if (bDoFearCostFallOff)
	{
		DoNavFearCostFallOff();
	}
	if (bAutomatedPerfTesting && AutomatedPerfRemainingTime > 0 && bAutoContinueToNextRound == false)
	{
		AutomatedPerfRemainingTime--;
		if (AutomatedPerfRemainingTime <= 0)
		{
			ConsoleCommand("EXIT");
		}
	}
}

final native function DoNavFearCostFallOff();

function NotifyNavigationChanged(NavigationPoint N);

event GameEnding()
{
	EndLogging("serverquit");
}

event KickIdler(PlayerController PC)
{
	AccessControl.KickPlayer(PC, AccessControl.IdleKickReason);
}

function InitGameReplicationInfo()
{
	GameReplicationInfo.GameClass = Class;
	GameReplicationInfo.MaxLives = MaxLives;
}

native function string GetNetworkNumber();

function int GetNumPlayers()
{
	return NumPlayers + NumTravellingPlayers;
}

function int GetServerPort()
{
	local string S;
	local int I;

	S = WorldInfo.GetAddressURL();
	I = InStr(S, ":");
	assert(I >= 0);
	return int(Mid(S, I + 1));
}

function bool CanOpenPauseMenu()
{
	return true;
}

delegate bool CanUnpause()
{
	return true;
}

function bool SetPause(PlayerController PC, optional delegate<CanUnpause> CanUnpauseDelegate)
{
	local int FoundIndex;

	if (bPauseable || (bAdminCanPause && AccessControl.IsAdmin(PC)) || WorldInfo.NetMode == NM_Standalone)
	{
		FoundIndex = Pausers.Find(CanUnpauseDelegate);
		if (FoundIndex == INDEX_NONE)
		{
			FoundIndex = Pausers.Length;
			Pausers.Length = FoundIndex + 1;
			Pausers[FoundIndex] = CanUnpauseDelegate;
		}
		if (WorldInfo.Pauser == None)
		{
			WorldInfo.Pauser = PC.PlayerReplicationInfo;
		}
		return true;
	}
	return false;
}

function ClearPause()
{
	local int Index;
	local delegate<CanUnpause> CanUnpauseCriteriaMet;

	for (Index = 0; Index < Pausers.Length; Index++)
	{
		CanUnpauseCriteriaMet = Pausers[Index];
		if (CanUnpauseCriteriaMet())
		{
			Pausers.Remove(Index, 1);
			Index--;
		}
	}
	if (Pausers.Length == 0)
	{
		WorldInfo.Pauser = None;
	}
}

function DebugPause()
{
	local int Index;
	local delegate<CanUnpause> CanUnpauseCriteriaMet;

	for (Index = 0; Index < Pausers.Length; Index++)
	{
		CanUnpauseCriteriaMet = Pausers[Index];
		CanUnpauseCriteriaMet();
	}
}

exec function TdPause()
{
	if (TdPaused && WorldInfo.TimeDilation != PauseGameSpeed)
	{
		TdPaused = false;
	}
	TdPaused = !TdPaused;
	if (TdPaused)
	{
		SavedGameSpeed = WorldInfo.TimeDilation;
	}
	WorldInfo.TimeDilation = TdPaused ? PauseGameSpeed : SavedGameSpeed;
}

native function bool IsTdPaused();

function SetGameSpeed(float T)
{
	GameSpeed = FMax(T, 0.1);
	WorldInfo.TimeDilation = GameSpeed;
	SetTimer(WorldInfo.TimeDilation, true);
}

static function bool GrabOption(out string Options, out string Result)
{
	if (Left(Options, 1) == "?")
	{
		Result = Mid(Options, 1);
		if (InStr(Result, "?") >= 0)
		{
			Result = Left(Result, InStr(Result, "?"));
		}
		Options = Mid(Options, 1);
		if (InStr(Options, "?") >= 0)
		{
			Options = Mid(Options, InStr(Options, "?"));
		}
		else
		{
			Options = "";
		}
		return true;
	}
	return false;
}

static function GetKeyValue(string Pair, out string Key, out string Value)
{
	if (InStr(Pair, "=") >= 0)
	{
		Key = Left(Pair, InStr(Pair, "="));
		Value = Mid(Pair, InStr(Pair, "=") + 1);
	}
	else
	{
		Key = Pair;
		Value = "";
	}
}

static function string ParseOption(string Options, string InKey)
{
	local string Pair;
	local string Key;
	local string Value;

	while (GrabOption(Options, Pair))
	{
		GetKeyValue(Pair, Key, Value);
		if (Key ~= InKey)
		{
			return Value;
		}
	}
	return "";
}

static function bool HasOption(string Options, string InKey)
{
	local string Pair;
	local string Key;
	local string Value;

	while (GrabOption(Options, Pair))
	{
		GetKeyValue(Pair, Key, Value);
		if (Key ~= InKey)
		{
			return true;
		}
	}
	return false;
}

static function int GetIntOption(string Options, string ParseString, int CurrentValue)
{
	local string InOpt;

	InOpt = ParseOption(Options, ParseString);
	if (InOpt != "")
	{
		return int(InOpt);
	}
	return CurrentValue;
}

static event class<GameInfo> SetGameType(string MapName, string Options, string Portal)
{
	return default.Class;
}

event InitGame(string Options, out string ErrorMessage)
{
	local string InOpt;
	local string LeftOpt;
	local int pos;
	local class<AccessControl> ACClass;

	MaxPlayers = Clamp(GetIntOption(Options, "MaxPlayers", MaxPlayers), 0, MaxPlayersAllowed);
	MaxSpectators = Clamp(GetIntOption(Options, "MaxSpectators", MaxSpectators), 0, MaxSpectatorsAllowed);
	GameDifficulty = FMax(0, GetIntOption(Options, "Difficulty", int(GameDifficulty)));
	InOpt = ParseOption(Options, "GameSpeed");
	if (InOpt != "")
	{
		SetGameSpeed(float(InOpt));
	}
	TimeLimit = Max(0, GetIntOption(Options, "TimeLimit", TimeLimit));
	AutomatedPerfRemainingTime = 60 * TimeLimit;
	BroadcastHandler = Spawn(BroadcastHandlerClass);

	InOpt = ParseOption(Options, "AccessControl");
	if (InOpt != "")
	{
		ACClass = class<AccessControl>(DynamicLoadObject(InOpt, class'Class'));
	}
	if (ACClass == None)
	{
		ACClass = AccessControlClass;
	}

	LeftOpt = ParseOption(Options, "AdminName");
	InOpt = ParseOption(Options, "AdminPassword");
	if (WorldInfo.NetMode == NM_ListenServer || WorldInfo.NetMode == NM_DedicatedServer)
	{
		AccessControl = Spawn(ACClass);
		if (AccessControl != None && InOpt != "")
		{
			AccessControl.SetAdminPassword(InOpt);
		}
	}

	InOpt = ParseOption(Options, "Mutator");
	if (InOpt != "")
	{
		while (InOpt != "")
		{
			pos = InStr(InOpt, ",");
			if (pos > 0)
			{
				LeftOpt = Left(InOpt, pos);
				InOpt = Right(InOpt, Len(InOpt) - pos - 1);
			}
			else
			{
				LeftOpt = InOpt;
				InOpt = "";
			}
			AddMutator(LeftOpt, true);
		}
	}
	InOpt = ParseOption(Options, "GamePassword");
	if (InOpt != "" && AccessControl != None)
	{
		AccessControl.SetGamePassword(InOpt);
	}

	bAutomatedPerfTesting = ParseOption(Options, "AutomatedPerfTesting") ~= "1";
	bFixedPlayerStart = ParseOption(Options, "FixedPlayerStart") ~= "1";
	bDoingAFlyThrough = ParseOption(Options, "causeevent") ~= "FlyThrough";
	bCheckingForFragmentation = ParseOption(Options, "CheckingForFragmentation") ~= "1";
	bCheckingForMemLeaks = ParseOption(Options, "CheckingForMemLeaks") ~= "1";
	bDoingMemStartupStats = ParseOption(Options, "DoingMemStartupStats") ~= "1";
	BugLocString = ParseOption(Options, "BugLoc");
	BugRotString = ParseOption(Options, "BugRot");

	if (BaseMutator != None)
	{
		BaseMutator.InitMutator(Options, ErrorMessage);
	}
	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if (OnlineSub != None)
	{
		GameInterface = OnlineSub.GameInterface;
	}
	if (WorldInfo.NetMode != NM_Standalone && OnlineSub != None && OnlineSub.GameInterface != None
		&& GameInterface.GetGameSettings() == None)
	{
		ServerOptions = Options;
		if (ProcessServerLogin() == false)
		{
			RegisterServer();
		}
	}
}

function ParseAutomatedTestingOptions(string Options)
{
	local string InOpt;

	InOpt = ParseOption(Options, "bUsingAutomatedTestingMapList");
	if (InOpt != "")
	{
		bUsingAutomatedTestingMapList = bool(InOpt);
	}
	if (bUsingAutomatedTestingMapList == true)
	{
		if (AutomatedMapTestingList.Length == 0)
		{
			bUsingAutomatedTestingMapList = false;
		}
	}
	InOpt = ParseOption(Options, "bAutomatedTestingWithOpen");
	if (InOpt != "")
	{
		bAutomatedTestingWithOpen = bool(InOpt);
	}
	AutomatedTestingExecCommandToRunAtStartMatch = ParseOption(Options, "AutomatedTestingExecCommandToRunAtStartMatch");
	AutomatedMapTestingTransitionMap = ParseOption(Options, "AutomatedMapTestingTransitionMap");
	InOpt = ParseOption(Options, "AutomatedTestingMapIndex");
	if (InOpt != "")
	{
		AutomatedTestingMapIndex = int(InOpt);
	}
	if (bAutomatedTestingWithOpen == true)
	{
		InOpt = ParseOption(Options, "NumberOfMatchesPlayed");
		if (InOpt != "")
		{
			NumberOfMatchesPlayed = int(InOpt);
		}
		InOpt = ParseOption(Options, "NumMapListCyclesDone");
		if (InOpt != "")
		{
			NumMapListCyclesDone = int(InOpt);
		}
	}
	else
	{
		AutomatedMapTestingTransitionMap = "";
	}
}

function AddMutator(string mutname, optional bool bUserAdded)
{
	local class<Mutator> mutClass;
	local Mutator mut;
	local int I;

	if (!AllowMutator(mutname))
	{
		return;
	}
	mutClass = class<Mutator>(DynamicLoadObject(mutname, class'Class'));
	if (mutClass == None)
	{
		return;
	}
	if (mutClass.default.GroupNames.Length > 0 && BaseMutator != None)
	{
		mut = BaseMutator;
		while (mut != None)
		{
			for (I = 0; I < mut.GroupNames.Length; I++)
			{
				if (mutClass.default.GroupNames.Find(mut.GroupNames[I]) != INDEX_NONE)
				{
					return;
				}
			}
			mut = mut.NextMutator;
		}
	}
	mut = BaseMutator;
	while (mut != None)
	{
		if (mut.Class == mutClass)
		{
			return;
		}
		mut = mut.NextMutator;
	}
	mut = Spawn(mutClass);
	if (mut == None)
	{
		return;
	}
	mut.bUserAdded = bUserAdded;
	if (BaseMutator == None)
	{
		BaseMutator = mut;
	}
	else
	{
		BaseMutator.AddMutator(mut);
	}
}

function AddGameRules(class<GameRules> GRClass)
{
	if (GRClass != None)
	{
		if (GameRulesModifiers == None)
		{
			GameRulesModifiers = Spawn(GRClass);
		}
		else
		{
			GameRulesModifiers.AddGameRules(Spawn(GRClass));
		}
	}
}

function RemoveMutator(Mutator MutatorToRemove)
{
	local Mutator M;

	if (BaseMutator == MutatorToRemove)
	{
		BaseMutator = MutatorToRemove.NextMutator;
	}
	else if (BaseMutator != None)
	{
		M = BaseMutator;
		while (M != None)
		{
			if (M.NextMutator == MutatorToRemove)
			{
				M.NextMutator = MutatorToRemove.NextMutator;
				break;
			}
			M = M.NextMutator;
		}
	}
}

event string GetBeaconText()
{
	return WorldInfo.ComputerName $ " " $ Left(WorldInfo.Title, 24) $ "	" $ GetNumPlayers() $ "/" $ MaxPlayers;
}

function ProcessServerTravel(string URL, optional bool bAbsolute)
{
	local PlayerController P;
	local PlayerController LocalPlayer;
	local bool bSeamless;
	local string NextMap;
	local Guid NextMapGuid;
	local int OptionStart;

	bLevelChange = true;
	EndLogging("mapchange");
	bSeamless = bUseSeamlessTravel && WorldInfo.TimeSeconds < 172800;

	if (InStr(Caps(URL), "?RESTART") != INDEX_NONE)
	{
		NextMap = string(WorldInfo.GetPackageName());
	}
	else
	{
		OptionStart = InStr(URL, "?");
		if (OptionStart == INDEX_NONE)
		{
			NextMap = URL;
		}
		else
		{
			NextMap = Left(URL, OptionStart);
		}
	}
	NextMapGuid = GetPackageGuid(name(NextMap));
	foreach WorldInfo.AllControllers(class'PlayerController', P)
	{
		if (NetConnection(P.Player) != None)
		{
			P.ClientTravel(URL, TRAVEL_Relative, bSeamless, NextMapGuid);
		}
		else
		{
			LocalPlayer = P;
			P.PreClientTravel();
		}
	}
	if (WorldInfo.NetMode == NM_ListenServer && LocalPlayer != None)
	{
		WorldInfo.NextURL = WorldInfo.NextURL $ "?Team=" $ LocalPlayer.GetDefaultURL("Team")
			$ "?Name=" $ LocalPlayer.GetDefaultURL("Name") $ "?Class=" $ LocalPlayer.GetDefaultURL("Class")
			$ "?Character=" $ LocalPlayer.GetDefaultURL("Character");
	}
	if (bSeamless)
	{
		WorldInfo.SeamlessTravel(WorldInfo.NextURL, bAbsolute);
		WorldInfo.NextURL = "";
	}
	else if (WorldInfo.NetMode != NM_DedicatedServer && WorldInfo.NetMode != NM_ListenServer)
	{
		WorldInfo.NextSwitchCountdown = 0;
	}
}

function bool RequiresPassword()
{
	return AccessControl != None && AccessControl.RequiresPassword();
}

event PreLogin(string Options, string Address, out string ErrorMessage)
{
	local bool bSpectator;
	local bool bPerfTesting;

	if (WorldInfo.NetMode != NM_Standalone && bUsingArbitration && bHasArbitratedHandshakeBegun)
	{
		ErrorMessage = GameMessageClass.default.ArbitrationMessage;
		return;
	}
	bPerfTesting = ParseOption(Options, "AutomatedPerfTesting") ~= "1";
	bSpectator = bPerfTesting || ParseOption(Options, "SpectatorOnly") ~= "1";
	if (AccessControl != None)
	{
		AccessControl.PreLogin(Options, Address, ErrorMessage, bSpectator);
	}
}

function bool AtCapacity(bool bSpectator)
{
	if (WorldInfo.NetMode == NM_Standalone)
	{
		return false;
	}
	if (bSpectator)
	{
		return NumSpectators >= MaxSpectators && (WorldInfo.NetMode != NM_ListenServer || NumPlayers > 0);
	}
	return MaxPlayers > 0 && GetNumPlayers() >= MaxPlayers;
}

event PlayerController Login(string Portal, string Options, out string ErrorMessage)
{
	local NavigationPoint StartSpot;
	local PlayerController NewPlayer;
	local string InName;
	local string inCharacter;
	local string InPassword;
	local byte InTeam;
	local bool bSpectator;
	local bool bAdmin;
	local bool bPerfTesting;
	local Rotator SpawnRotation;

	bAdmin = false;
	if (bUsingArbitration && bHasArbitratedHandshakeBegun)
	{
		ErrorMessage = GameMessageClass.default.MaxedOutMessage;
		return None;
	}
	if (BaseMutator != None)
	{
		BaseMutator.ModifyLogin(Portal, Options);
	}
	bPerfTesting = ParseOption(Options, "AutomatedPerfTesting") ~= "1";
	bSpectator = bPerfTesting || ParseOption(Options, "SpectatorOnly") ~= "1";
	InName = Left(ParseOption(Options, "Name"), 20);
	InTeam = byte(GetIntOption(Options, "Team", 255));
	InPassword = ParseOption(Options, "Password");
	if (AccessControl != None)
	{
		bAdmin = AccessControl.ParseAdminOptions(Options);
	}
	if (!bAdmin && AtCapacity(bSpectator))
	{
		ErrorMessage = GameMessageClass.default.MaxedOutMessage;
		return None;
	}
	if (bAdmin && AtCapacity(false))
	{
		bSpectator = true;
	}
	InTeam = PickTeam(InTeam, None);
	StartSpot = FindPlayerStart(None, InTeam, Portal);
	if (StartSpot == None)
	{
		ErrorMessage = GameMessageClass.default.FailedPlaceMessage;
		return None;
	}
	SpawnRotation.Yaw = StartSpot.Rotation.Yaw;
	NewPlayer = Spawn(PlayerControllerClass,,, StartSpot.Location, SpawnRotation);
	if (NewPlayer == None)
	{
		ErrorMessage = GameMessageClass.default.FailedSpawnMessage;
		return None;
	}
	NewPlayer.StartSpot = StartSpot;
	NewPlayer.PlayerReplicationInfo.PlayerID = CurrentID++;
	if (InName == "")
	{
		InName = DefaultPlayerName $ NewPlayer.PlayerReplicationInfo.PlayerID;
	}
	ChangeName(NewPlayer, InName, false);
	inCharacter = ParseOption(Options, "Character");
	NewPlayer.SetCharacter(inCharacter);
	if (bSpectator || NewPlayer.PlayerReplicationInfo.bOnlySpectator || !ChangeTeam(NewPlayer, InTeam, false))
	{
		NewPlayer.GotoState('Spectating');
		NewPlayer.PlayerReplicationInfo.bOnlySpectator = true;
		NewPlayer.PlayerReplicationInfo.bIsSpectator = true;
		NewPlayer.PlayerReplicationInfo.bOutOfLives = true;
		return NewPlayer;
	}
	if (AccessControl != None && AccessControl.AdminLogin(NewPlayer, InPassword))
	{
		AccessControl.AdminEntered(NewPlayer);
	}
	if (bDelayedStart)
	{
		NewPlayer.GotoState('PlayerWaiting');
	}
	return NewPlayer;
}

function StartMatch()
{
	local Actor A;

	foreach AllActors(class'Actor', A)
	{
		A.MatchStarting();
	}
	StartHumans();
	StartBots();
	bWaitingToStartMatch = false;
	StartOnlineGame();
	WorldInfo.NotifyMatchStarted();
}

function StartOnlineGame()
{
	if (GameInterface != None)
	{
		GameInterface.AddStartOnlineGameCompleteDelegate(OnStartOnlineGameComplete);
		GameInterface.StartOnlineGame();
	}
	else
	{
		GameReplicationInfo.StartMatch();
	}
}

function OnStartOnlineGameComplete(bool bWasSuccessful)
{
	local PlayerController PC;
	local string StatGuid;

	GameInterface.ClearStartOnlineGameCompleteDelegate(OnStartOnlineGameComplete);
	if (bWasSuccessful && OnlineSub.StatsInterface != None)
	{
		StatGuid = OnlineSub.StatsInterface.GetHostStatGuid();
		if (StatGuid != "")
		{
			foreach WorldInfo.AllControllers(class'PlayerController', PC)
			{
				if (PC.IsLocalPlayerController() == false)
				{
					PC.ClientRegisterHostStatGuid(StatGuid);
				}
			}
		}
	}
	GameReplicationInfo.StartMatch();
}

function StartHumans()
{
	local PlayerController P;

	foreach WorldInfo.AllControllers(class'PlayerController', P)
	{
		if (P.Pawn == None)
		{
			if (bGameEnded)
			{
				return;
			}
			else if (P.CanRestartPlayer())
			{
				RestartPlayer(P);
			}
		}
	}
}

function StartBots()
{
	local Controller P;

	foreach WorldInfo.AllControllers(class'Controller', P)
	{
		if (P.bIsPlayer && !P.IsA('PlayerController'))
		{
			if (WorldInfo.NetMode == NM_Standalone)
			{
				RestartPlayer(P);
			}
			else
			{
				P.GotoState('Dead', 'MPStart');
			}
		}
	}
}

function RestartPlayer(Controller NewPlayer)
{
	local NavigationPoint StartSpot;
	local int TeamNum;
	local int Idx;
	local array<SequenceObject> Events;
	local SeqEvent_PlayerSpawned SpawnedEvent;

	if (bRestartLevel && WorldInfo.NetMode != NM_DedicatedServer && WorldInfo.NetMode != NM_ListenServer)
	{
		return;
	}

	TeamNum = (NewPlayer.PlayerReplicationInfo == None || NewPlayer.PlayerReplicationInfo.Team == None)
		? 255 : NewPlayer.PlayerReplicationInfo.Team.TeamIndex;
	StartSpot = FindPlayerStart(NewPlayer, byte(TeamNum));
	if (StartSpot == None)
	{
		if (NewPlayer.StartSpot != None)
		{
			StartSpot = NewPlayer.StartSpot;
		}
		else
		{
			return;
		}
	}

	if (NewPlayer.Pawn == None)
	{
		NewPlayer.Pawn = SpawnDefaultPawnFor(NewPlayer, StartSpot);
	}
	if (NewPlayer.Pawn == None)
	{
		NewPlayer.GotoState('Dead');
		if (PlayerController(NewPlayer) != None)
		{
			PlayerController(NewPlayer).ClientGotoState('Dead', 'Begin');
		}
		return;
	}

	NewPlayer.Pawn.SetAnchor(StartSpot);
	if (PlayerController(NewPlayer) != None)
	{
		PlayerController(NewPlayer).TimeMargin = -0.1;
		StartSpot.AnchoredPawn = None;
	}
	NewPlayer.Pawn.LastStartSpot = PlayerStart(StartSpot);
	NewPlayer.Pawn.LastStartTime = WorldInfo.TimeSeconds;
	NewPlayer.Possess(NewPlayer.Pawn, false);
	NewPlayer.Pawn.PlayTeleportEffect(true, true);
	NewPlayer.ClientSetRotation(NewPlayer.Pawn.Rotation);
	if (!WorldInfo.bNoDefaultInventoryForPlayer)
	{
		AddDefaultInventory(NewPlayer.Pawn);
	}
	SetPlayerDefaults(NewPlayer.Pawn);

	if (WorldInfo.GetGameSequence() != None)
	{
		WorldInfo.GetGameSequence().FindSeqObjectsByClass(class'SeqEvent_PlayerSpawned', true, Events);
		for (Idx = 0; Idx < Events.Length; Idx++)
		{
			SpawnedEvent = SeqEvent_PlayerSpawned(Events[Idx]);
			if (SpawnedEvent != None && SpawnedEvent.CheckActivate(NewPlayer, NewPlayer))
			{
				SpawnedEvent.SpawnPoint = StartSpot;
				SpawnedEvent.PopulateLinkedVariableValues();
			}
		}
	}
}

function Pawn SpawnDefaultPawnFor(Controller NewPlayer, NavigationPoint StartSpot)
{
	local class<Pawn> DefaultPlayerClass;
	local Rotator StartRotation;
	local Pawn ResultPawn;

	DefaultPlayerClass = GetDefaultPlayerClass(NewPlayer);
	StartRotation.Yaw = StartSpot.Rotation.Yaw;
	ResultPawn = Spawn(DefaultPlayerClass,,, StartSpot.Location, StartRotation);
	return ResultPawn;
}

function class<Pawn> GetDefaultPlayerClass(Controller C)
{
	return DefaultPawnClass;
}

function ReplicateStreamingStatus(PlayerController PC)
{
	local int LevelIndex;
	local LevelStreaming TheLevel;

	if (LocalPlayer(PC.Player) == None && ChildConnection(PC.Player) == None)
	{
		if (WorldInfo.CommittedLevelNames.Length > 0)
		{
			for (LevelIndex = 0; LevelIndex < WorldInfo.CommittedLevelNames.Length; LevelIndex++)
			{
				PC.ClientPrepareMapChange(WorldInfo.CommittedLevelNames[LevelIndex], LevelIndex == 0,
					LevelIndex == WorldInfo.CommittedLevelNames.Length - 1);
			}
			PC.ClientCommitMapChange();
		}
		if (WorldInfo.StreamingLevels.Length > 0)
		{
			for (LevelIndex = 0; LevelIndex < WorldInfo.StreamingLevels.Length; LevelIndex++)
			{
				TheLevel = WorldInfo.StreamingLevels[LevelIndex];
				if (TheLevel != None)
				{
					PC.ClientUpdateLevelStreamingStatus(TheLevel.PackageName, TheLevel.bShouldBeLoaded,
						TheLevel.bShouldBeVisible, TheLevel.bShouldBlockOnLoad);
				}
			}
			PC.ClientFlushLevelStreaming();
		}
		if (WorldInfo.PreparingLevelNames.Length > 0)
		{
			for (LevelIndex = 0; LevelIndex < WorldInfo.PreparingLevelNames.Length; LevelIndex++)
			{
				PC.ClientPrepareMapChange(WorldInfo.PreparingLevelNames[LevelIndex], LevelIndex == 0,
					LevelIndex == WorldInfo.PreparingLevelNames.Length - 1);
			}
		}
	}
}

event PostLogin(PlayerController NewPlayer)
{
	local string Address;
	local string StatGuid;
	local int pos;

	if (NewPlayer.PlayerReplicationInfo.bOnlySpectator)
	{
		NumSpectators++;
	}
	else if (WorldInfo.IsInSeamlessTravel() || NewPlayer.HasClientLoadedCurrentWorld())
	{
		NumPlayers++;
	}
	else
	{
		NumTravellingPlayers++;
	}
	UpdateGameSettingsCounts();

	Address = NewPlayer.GetPlayerNetworkAddress();
	pos = InStr(Address, ":");
	NewPlayer.PlayerReplicationInfo.SavedNetworkAddress = pos > 0 ? Left(Address, pos) : Address;
	FindInactivePRI(NewPlayer);
	if (!bDelayedStart)
	{
		bRestartLevel = false;
		if (bWaitingToStartMatch)
		{
			StartMatch();
		}
		else
		{
			RestartPlayer(NewPlayer);
		}
		bRestartLevel = default.bRestartLevel;
	}

	NewPlayer.ClientSetHUD(HUDType, ScoreBoardType);
	if (NewPlayer.Pawn != None)
	{
		NewPlayer.Pawn.ClientSetRotation(NewPlayer.Pawn.Rotation);
	}
	NewPlayer.ClientCapBandwidth(NewPlayer.Player.CurrentNetSpeed);
	if (BaseMutator != None)
	{
		BaseMutator.NotifyLogin(NewPlayer);
	}
	ReplicateStreamingStatus(NewPlayer);
	NewPlayer.ServerSendMusicInfo();
	if (CoverReplicatorBase != None)
	{
		NewPlayer.SpawnCoverReplicator();
	}
	NewPlayer.ClientSetOnlineStatus();
	if (GameReplicationInfo.bMatchHasBegun && OnlineSub != None && OnlineSub.StatsInterface != None)
	{
		StatGuid = OnlineSub.StatsInterface.GetHostStatGuid();
		if (StatGuid != "")
		{
			NewPlayer.ClientRegisterHostStatGuid(StatGuid);
		}
	}
	if (bRequiresPushToTalk)
	{
		NewPlayer.ClientStopNetworkedVoice();
	}
	else
	{
		NewPlayer.ClientStartNetworkedVoice();
	}
	if (NewPlayer.PlayerReplicationInfo.bOnlySpectator)
	{
		NewPlayer.ClientGotoState('Spectating');
	}
}

event PreExit();

function Logout(Controller Exiting)
{
	local PlayerController PC;
	local int PCIndex;

	PC = PlayerController(Exiting);
	if (PC != None)
	{
		if (PC.PlayerReplicationInfo.bOnlySpectator)
		{
			NumSpectators--;
		}
		else
		{
			if (WorldInfo.IsInSeamlessTravel() || PC.HasClientLoadedCurrentWorld())
			{
				NumPlayers--;
			}
			else
			{
				NumTravellingPlayers--;
			}
			UpdateGameSettingsCounts();
		}

		if (WorldInfo.NetMode != NM_Standalone && GameInterface != None && GameInterface.GetGameSettings() != None)
		{
			GameInterface.UnregisterPlayer(PC.PlayerReplicationInfo.UniqueId);
		}
		if (bUsingArbitration)
		{
			PCIndex = ArbitrationPCs.Find(PC);
			if (PCIndex != INDEX_NONE)
			{
				ArbitrationPCs.Remove(PCIndex, 1);
			}
		}
	}

	if (BaseMutator != None)
	{
		BaseMutator.NotifyLogout(Exiting);
	}
}

event AcceptInventory(Pawn PlayerPawn);

event AddDefaultInventory(Pawn P)
{
	P.AddDefaultInventory();
}

function Mutate(string MutateString, PlayerController Sender)
{
	if (BaseMutator != None)
	{
		BaseMutator.Mutate(MutateString, Sender);
	}
}

function SetPlayerDefaults(Pawn PlayerPawn)
{
	PlayerPawn.AirControl = PlayerPawn.default.AirControl;
	PlayerPawn.GroundSpeed = PlayerPawn.default.GroundSpeed;
	PlayerPawn.WaterSpeed = PlayerPawn.default.WaterSpeed;
	PlayerPawn.AirSpeed = PlayerPawn.default.AirSpeed;
	PlayerPawn.Acceleration = PlayerPawn.default.Acceleration;
	PlayerPawn.AccelRate = PlayerPawn.default.AccelRate;
	PlayerPawn.JumpZ = PlayerPawn.default.JumpZ;
	if (BaseMutator != None)
	{
		BaseMutator.ModifyPlayer(PlayerPawn);
	}
	PlayerPawn.PhysicsVolume.ModifyPlayer(PlayerPawn);
}

function NotifyKilled(Controller Killer, Controller Killed, Pawn KilledPawn)
{
	local Controller C;

	foreach WorldInfo.AllControllers(class'Controller', C)
	{
		C.NotifyKilled(Killer, Killed, KilledPawn);
	}
}

function Killed(Controller Killer, Controller KilledPlayer, Pawn KilledPawn, class<DamageType> DamageType)
{
	if (KilledPlayer != None && KilledPlayer.bIsPlayer)
	{
		KilledPlayer.PlayerReplicationInfo.Deaths += 1;
		KilledPlayer.PlayerReplicationInfo.SetNetUpdateTime(
			FMin(KilledPlayer.PlayerReplicationInfo.NetUpdateTime, WorldInfo.TimeSeconds + 0.3 * FRand()));
		BroadcastDeathMessage(Killer, KilledPlayer, DamageType);
	}
	if (KilledPlayer != None)
	{
		ScoreKill(Killer, KilledPlayer);
	}
	DiscardInventory(KilledPawn, Killer);
	NotifyKilled(Killer, KilledPlayer, KilledPawn);
}

function bool PreventDeath(Pawn KilledPawn, Controller Killer, class<DamageType> DamageType, Vector HitLocation)
{
	if (GameRulesModifiers == None)
	{
		return false;
	}
	return GameRulesModifiers.PreventDeath(KilledPawn, Killer, DamageType, HitLocation);
}

function BroadcastDeathMessage(Controller Killer, Controller Other, class<DamageType> DamageType)
{
	if (Killer == Other || Killer == None)
	{
		BroadcastLocalized(self, DeathMessageClass, 1, None, Other.PlayerReplicationInfo, DamageType);
	}
	else
	{
		BroadcastLocalized(self, DeathMessageClass, 0, Killer.PlayerReplicationInfo, Other.PlayerReplicationInfo, DamageType);
	}
}

static function string ParseKillMessage(string KillerName, string VictimName, string DeathMessage)
{
	return Repl(Repl(DeathMessage, "`k", KillerName), "`o", VictimName);
}

function Kick(string S)
{
	if (AccessControl != None)
	{
		AccessControl.Kick(S);
	}
}

function KickBan(string S)
{
	if (AccessControl != None)
	{
		AccessControl.KickBan(S);
	}
}

function bool CanSpectate(PlayerController Viewer, PlayerReplicationInfo ViewTarget)
{
	return true;
}

function ReduceDamage(out int Damage, Pawn injured, Controller InstigatedBy, Vector HitLocation, out Vector Momentum, class<DamageType> DamageType)
{
	local int OriginalDamage;

	OriginalDamage = Damage;
	if (injured.PhysicsVolume.bNeutralZone || injured.InGodMode())
	{
		Damage = 0;
		return;
	}
	else if (Damage > 0 && injured.InvManager != None)
	{
		injured.InvManager.ModifyDamage(Damage, InstigatedBy, HitLocation, Momentum, DamageType);
	}
	if (GameRulesModifiers != None)
	{
		GameRulesModifiers.NetDamage(OriginalDamage, Damage, injured, InstigatedBy, HitLocation, Momentum, DamageType);
	}
}

function bool CheckRelevance(Actor Other)
{
	if (Other.bPhysXMutatable)
	{
		if (!IsPhysXEnhanced() && InStr("PHYSXONLY", Caps(string(Other.Group))) >= 0)
		{
			return false;
		}
		else if (IsPhysXEnhanced() && InStr("PHYSXREMOVE", Caps(string(Other.Group))) >= 0)
		{
			return false;
		}
	}
	if (BaseMutator == None)
	{
		return true;
	}
	return BaseMutator.CheckRelevance(Other);
}

function bool ShouldRespawn(PickupFactory Other)
{
	return WorldInfo.NetMode != NM_Standalone;
}

function bool PickupQuery(Pawn Other, class<Inventory> ItemClass, Actor Pickup)
{
	local byte bAllowPickup;

	if (GameRulesModifiers != None && GameRulesModifiers.OverridePickupQuery(Other, ItemClass, Pickup, bAllowPickup))
	{
		return bool(bAllowPickup);
	}
	if (Other.InvManager == None)
	{
		return false;
	}
	return Other.InvManager.HandlePickupQuery(ItemClass, Pickup);
}

function DiscardInventory(Pawn Other, optional Controller Killer)
{
	if (Other.InvManager != None)
	{
		Other.InvManager.DiscardInventory();
	}
}

function ChangeName(Controller Other, coerce string S, bool bNameChange)
{
	if (S == "")
	{
		return;
	}
	Other.PlayerReplicationInfo.SetPlayerName(S);
}

function bool ChangeTeam(Controller Other, int N, bool bNewTeam)
{
	return true;
}

function byte PickTeam(byte Current, Controller C)
{
	return Current;
}

function SendPlayer(PlayerController aPlayer, string URL)
{
	aPlayer.ClientTravel(URL, TRAVEL_Relative);
}

function string GetNextMap();

function string GetNextAutomatedTestingMap()
{
	local string MapName;
	local PlayerController PC;
	local bool bResetMapIndex;

	if (bUsingAutomatedTestingMapList)
	{
		if (AutomatedTestingMapIndex >= 0 && Len(AutomatedMapTestingTransitionMap) > 0)
		{
			AutomatedTestingMapIndex++;
			AutomatedTestingMapIndex *= -1;
			MapName = AutomatedMapTestingTransitionMap;
		}
		else
		{
			if (Len(AutomatedMapTestingTransitionMap) > 0)
			{
				AutomatedTestingMapIndex *= -1;
			}
			if (AutomatedTestingMapIndex >= AutomatedMapTestingList.Length)
			{
				AutomatedTestingMapIndex = 0;
				NumMapListCyclesDone++;
				bResetMapIndex = true;
			}
			MapName = AutomatedMapTestingList[AutomatedTestingMapIndex];
		}

		if (bAutomatedTestingWithOpen == true)
		{
			if (NumMapListCyclesDone >= NumAutomatedMapTestingCycles && NumAutomatedMapTestingCycles != 0)
			{
				if (bCheckingForMemLeaks == true)
				{
					ConsoleCommand("STOPTRACKING");
					ConsoleCommand("DUMPALLOCSTOFILE");
				}
			}
		}
		else
		{
			foreach WorldInfo.AllControllers(class'PlayerController', PC)
			{
				if (bResetMapIndex)
				{
					PC.PlayerReplicationInfo.AutomatedTestingData.NumMapListCyclesDone++;
				}
				if (PC.PlayerReplicationInfo.AutomatedTestingData.NumMapListCyclesDone >= NumAutomatedMapTestingCycles
					&& NumAutomatedMapTestingCycles != 0)
				{
					if (bCheckingForMemLeaks == true)
					{
						ConsoleCommand("STOPTRACKING");
						ConsoleCommand("DUMPALLOCSTOFILE");
					}
				}
			}
		}
		return MapName;
	}
	return "";
}

function bool GetTravelType()
{
	return false;
}

function RestartGame()
{
	local string NextMap;
	local string TransitionMapCmdLine;
	local string URLString;
	local int URLMapLen;
	local int MapNameLen;

	if (bUsingArbitration)
	{
		if (bIsEndGameHandshakeComplete)
		{
			NotifyArbitratedMatchEnd();
		}
		return;
	}
	if (GameRulesModifiers != None && GameRulesModifiers.HandleRestartGame())
	{
		return;
	}
	if (bGameRestarted)
	{
		return;
	}
	bGameRestarted = true;
	if (bChangeLevels && !bAlreadyChanged)
	{
		bAlreadyChanged = true;
		if (bUsingAutomatedTestingMapList)
		{
			NextMap = GetNextAutomatedTestingMap();
		}
		else
		{
			NextMap = GetNextMap();
		}

		if (NextMap != "")
		{
			if (bUsingAutomatedTestingMapList == false)
			{
				WorldInfo.ServerTravel(NextMap, GetTravelType());
			}
			else if (bAutomatedTestingWithOpen == false)
			{
				URLString = WorldInfo.GetLocalURL();
				URLMapLen = Len(URLString);
				MapNameLen = InStr(URLString, "?");
				if (MapNameLen != INDEX_NONE)
				{
					URLString = Right(URLString, URLMapLen - MapNameLen);
				}
				TransitionMapCmdLine = NextMap $ URLString $ "?AutomatedTestingMapIndex=" $ AutomatedTestingMapIndex;
				WorldInfo.ServerTravel(TransitionMapCmdLine, GetTravelType());
			}
			else
			{
				TransitionMapCmdLine = "?AutomatedTestingMapIndex=" $ AutomatedTestingMapIndex
					$ "?NumberOfMatchesPlayed=" $ NumberOfMatchesPlayed $ "?NumMapListCyclesDone=" $ NumMapListCyclesDone;
				ConsoleCommand("open " $ NextMap $ TransitionMapCmdLine);
			}
			return;
		}
	}
	WorldInfo.ServerTravel("?Restart", GetTravelType());
}

event Broadcast(Actor Sender, coerce string msg, optional name Type)
{
	BroadcastHandler.Broadcast(Sender, msg, Type);
}

function BroadcastTeam(Controller Sender, coerce string msg, optional name Type)
{
	BroadcastHandler.BroadcastTeam(Sender, msg, Type);
}

event BroadcastLocalized(Actor Sender, class<LocalMessage> Message, optional int Switch, optional PlayerReplicationInfo RelatedPRI_1, optional PlayerReplicationInfo RelatedPRI_2, optional Object OptionalObject)
{
	BroadcastHandler.AllowBroadcastLocalized(Sender, Message, Switch, RelatedPRI_1, RelatedPRI_2, OptionalObject);
}

event BroadcastLocalizedTeam(int TeamIndex, Actor Sender, class<LocalMessage> Message, optional int Switch, optional PlayerReplicationInfo RelatedPRI_1, optional PlayerReplicationInfo RelatedPRI_2, optional Object OptionalObject)
{
	BroadcastHandler.AllowBroadcastLocalizedTeam(TeamIndex, Sender, Message, Switch, RelatedPRI_1, RelatedPRI_2, OptionalObject);
}

function bool CheckModifiedEndGame(PlayerReplicationInfo Winner, string Reason)
{
	return GameRulesModifiers != None && !GameRulesModifiers.CheckEndGame(Winner, Reason);
}

function bool CheckEndGame(PlayerReplicationInfo Winner, string Reason)
{
	local Controller P;

	if (CheckModifiedEndGame(Winner, Reason))
	{
		return false;
	}
	foreach WorldInfo.AllControllers(class'Controller', P)
	{
		P.GameHasEnded();
	}
	return true;
}

function WriteOnlineStats();

function WriteOnlinePlayerScores()
{
	local int Index;
	local array<OnlinePlayerScore> PlayerScores;

	if (OnlineSub != None && OnlineSub.StatsInterface != None)
	{
		PlayerScores.Length = GameReplicationInfo.PRIArray.Length;
		for (Index = 0; Index < GameReplicationInfo.PRIArray.Length; Index++)
		{
			PlayerScores[Index].PlayerId = GameReplicationInfo.PRIArray[Index].UniqueId;
			if (bTeamGame)
			{
				PlayerScores[Index].TeamId = GameReplicationInfo.PRIArray[Index].Team.TeamIndex;
				PlayerScores[Index].Score = int(GameReplicationInfo.PRIArray[Index].Team.Score);
			}
			else
			{
				PlayerScores[Index].TeamId = Index;
				PlayerScores[Index].Score = int(GameReplicationInfo.PRIArray[Index].Score);
			}
		}
		OnlineSub.StatsInterface.WriteOnlinePlayerScores(PlayerScores);
	}
}

function EndGame(PlayerReplicationInfo Winner, string Reason)
{
	local int Index;

	if (!CheckEndGame(Winner, Reason))
	{
		bOverTime = true;
		return;
	}
	if (!bUsingArbitration)
	{
		WriteOnlineStats();
		WriteOnlinePlayerScores();
		GameReplicationInfo.EndGame();
		GameInterface.EndOnlineGame();
	}
	else
	{
		GameReplicationInfo.bMatchIsOver = true;
		if (bNeedsEndGameHandshake)
		{
			for (Index = 0; Index < InactivePRIArray.Length; Index++)
			{
				InactivePRIArray[Index].bIsInactive = true;
				InactivePRIArray[Index].RemoteRole = InactivePRIArray[Index].default.RemoteRole;
			}
			SetTimer(2, false, 'ProcessEndGameHandshake');
			bNeedsEndGameHandshake = false;
			bIsEndGameHandshakeComplete = false;
		}
	}
	bGameEnded = true;
	EndLogging(Reason);
}

function EndLogging(string Reason);

function bool ShouldSpawnAtStartSpot(Controller Player)
{
	return WorldInfo.NetMode == NM_Standalone && Player != None && Player.StartSpot != None
		&& (bWaitingToStartMatch || (Player.PlayerReplicationInfo != None && Player.PlayerReplicationInfo.bWaitingPlayer));
}

function NavigationPoint FindPlayerStart(Controller Player, optional byte InTeam, optional string IncomingName)
{
	local NavigationPoint N;
	local NavigationPoint BestStart;
	local Teleporter Tel;

	if (GameRulesModifiers != None)
	{
		N = GameRulesModifiers.FindPlayerStart(Player, InTeam, IncomingName);
		if (N != None)
		{
			return N;
		}
	}
	if (IncomingName != "")
	{
		foreach WorldInfo.AllNavigationPoints(class'Teleporter', Tel)
		{
			if (string(Tel.Tag) ~= IncomingName)
			{
				return Tel;
			}
		}
	}
	if (ShouldSpawnAtStartSpot(Player) && (PlayerStart(Player.StartSpot) == None
		|| RatePlayerStart(PlayerStart(Player.StartSpot), InTeam, Player) >= 0))
	{
		return Player.StartSpot;
	}

	BestStart = ChoosePlayerStart(Player, InTeam);
	if (BestStart == None && Player == None)
	{
		foreach AllActors(class'NavigationPoint', N)
		{
			BestStart = N;
			break;
		}
	}
	return BestStart;
}

function PlayerStart ChoosePlayerStart(Controller Player, optional byte InTeam)
{
	local PlayerStart P;
	local PlayerStart BestStart;
	local float BestRating;
	local float NewRating;
	local byte Team;

	Team = (Player != None && Player.PlayerReplicationInfo != None && Player.PlayerReplicationInfo.Team != None)
		? byte(Player.PlayerReplicationInfo.Team.TeamIndex) : InTeam;
	foreach WorldInfo.AllNavigationPoints(class'PlayerStart', P)
	{
		NewRating = RatePlayerStart(P, Team, Player);
		if (NewRating > BestRating)
		{
			BestRating = NewRating;
			BestStart = P;
		}
	}
	return BestStart;
}

function float RatePlayerStart(PlayerStart P, byte Team, Controller Player)
{
	if (!P.bEnabled)
	{
		return 10;
	}
	return P.bPrimaryStart ? 100 : 20;
}

function AddObjectiveScore(PlayerReplicationInfo Scorer, int Score)
{
	if (Scorer != None)
	{
		Scorer.Score += Score;
	}
	if (GameRulesModifiers != None)
	{
		GameRulesModifiers.ScoreObjective(Scorer, Score);
	}
}

function ScoreObjective(PlayerReplicationInfo Scorer, int Score)
{
	AddObjectiveScore(Scorer, Score);
	CheckScore(Scorer);
}

function bool CheckScore(PlayerReplicationInfo Scorer)
{
	return true;
}

function ScoreKill(Controller Killer, Controller Other)
{
	if (Killer == Other || Killer == None)
	{
		if (Other != None && Other.PlayerReplicationInfo != None)
		{
			Other.PlayerReplicationInfo.Score -= 1;
			Other.PlayerReplicationInfo.bForceNetUpdate = true;
		}
	}
	else if (Killer.PlayerReplicationInfo != None)
	{
		Killer.PlayerReplicationInfo.Score += 1;
		Killer.PlayerReplicationInfo.bForceNetUpdate = true;
		Killer.PlayerReplicationInfo.Kills++;
	}
	if (GameRulesModifiers != None)
	{
		GameRulesModifiers.ScoreKill(Killer, Other);
	}
	if (Killer != None || MaxLives > 0)
	{
		CheckScore(Killer.PlayerReplicationInfo);
	}
}

function ModifyScoreKill(Controller Killer, Controller Other)
{
	if (GameRulesModifiers != None)
	{
		GameRulesModifiers.ScoreKill(Killer, Other);
	}
}

static function string ParseMessageString(Controller Who, string Message)
{
	return Message;
}

function DriverEnteredVehicle(Vehicle V, Pawn P)
{
	if (BaseMutator != None)
	{
		BaseMutator.DriverEnteredVehicle(V, P);
	}
}

function bool CanLeaveVehicle(Vehicle V, Pawn P)
{
	if (BaseMutator == None)
	{
		return true;
	}
	return BaseMutator.CanLeaveVehicle(V, P);
}

function DriverLeftVehicle(Vehicle V, Pawn P)
{
	if (BaseMutator != None)
	{
		BaseMutator.DriverLeftVehicle(V, P);
	}
}

exec function KillBots();

function bool PlayerCanRestartGame(PlayerController aPlayer)
{
	return true;
}

function bool PlayerCanRestart(PlayerController aPlayer)
{
	return true;
}

static function bool AllowReactionTime()
{
	return false;
}

static function bool AllowMutator(string MutatorClassName)
{
	return !class'WorldInfo'.static.IsDemoBuild();
}

function bool AllowCheats(PlayerController P)
{
	return WorldInfo.NetMode == NM_Standalone;
}

event PreCommitMapChange(string PreviousMapName, string NextMapName);

event PostCommitMapChange();

function AddInactivePRI(PlayerReplicationInfo PRI, PlayerController PC)
{
	local int I;
	local PlayerReplicationInfo NewPRI;
	local bool bIsConsole;

	if (!PRI.bFromPreviousLevel && !PRI.bOnlySpectator)
	{
		NewPRI = PRI.Duplicate();
		WorldInfo.GRI.RemovePRI(NewPRI);
		NewPRI.RemoteRole = ROLE_None;
		NewPRI.LifeSpan = 300;
		bIsConsole = WorldInfo.IsConsoleBuild();
		for (I = 0; I < InactivePRIArray.Length; I++)
		{
			if (InactivePRIArray[I] == None || InactivePRIArray[I].bDeleteMe
				|| (!bIsConsole && InactivePRIArray[I].SavedNetworkAddress == NewPRI.SavedNetworkAddress)
				|| (bIsConsole && InactivePRIArray[I].AreUniqueNetIdsEqual(NewPRI)))
			{
				InactivePRIArray.Remove(I, 1);
				I--;
			}
		}
		InactivePRIArray[InactivePRIArray.Length] = NewPRI;
		if (InactivePRIArray.Length > 16)
		{
			InactivePRIArray.Remove(0, InactivePRIArray.Length - 16);
		}
	}
	PRI.Destroy();
	RecalculateSkillRating();
}

function bool FindInactivePRI(PlayerController PC)
{
	local string NewNetworkAddress;
	local string NewName;
	local int I;
	local PlayerReplicationInfo OldPRI;
	local bool bIsConsole;

	if (PC.PlayerReplicationInfo.bOnlySpectator)
	{
		return false;
	}
	bIsConsole = WorldInfo.IsConsoleBuild();
	NewNetworkAddress = PC.PlayerReplicationInfo.SavedNetworkAddress;
	NewName = PC.PlayerReplicationInfo.PlayerName;
	for (I = 0; I < InactivePRIArray.Length; I++)
	{
		if (InactivePRIArray[I] == None || InactivePRIArray[I].bDeleteMe)
		{
			InactivePRIArray.Remove(I, 1);
			I--;
		}
		else if ((bIsConsole && InactivePRIArray[I].AreUniqueNetIdsEqual(PC.PlayerReplicationInfo))
			|| (!bIsConsole && InactivePRIArray[I].SavedNetworkAddress ~= NewNetworkAddress
				&& InactivePRIArray[I].PlayerName ~= NewName))
		{
			OldPRI = PC.PlayerReplicationInfo;
			PC.PlayerReplicationInfo = InactivePRIArray[I];
			PC.PlayerReplicationInfo.SetOwner(PC);
			PC.PlayerReplicationInfo.RemoteRole = ROLE_SimulatedProxy;
			PC.PlayerReplicationInfo.LifeSpan = 0;
			OverridePRI(PC, OldPRI);
			WorldInfo.GRI.AddPRI(PC.PlayerReplicationInfo);
			InactivePRIArray.Remove(I, 1);
			OldPRI.Destroy();
			return true;
		}
	}
	return false;
}

function OverridePRI(PlayerController PC, PlayerReplicationInfo OldPRI)
{
	PC.PlayerReplicationInfo.OverrideWith(OldPRI);
}

event GetSeamlessTravelActorList(bool bToEntry, out array<Actor> ActorList)
{
	local int I;

	for (I = 0; I < WorldInfo.GRI.PRIArray.Length; I++)
	{
		WorldInfo.GRI.PRIArray[I].bFromPreviousLevel = true;
		ActorList[ActorList.Length] = WorldInfo.GRI.PRIArray[I];
	}
	if (bToEntry)
	{
		ActorList[ActorList.Length] = WorldInfo.GRI;
		if (BroadcastHandler != None)
		{
			ActorList[ActorList.Length] = BroadcastHandler;
		}
	}
	if (BaseMutator != None)
	{
		BaseMutator.GetSeamlessTravelActorList(bToEntry, ActorList);
	}
}

final native function SwapPlayerControllers(PlayerController OldPC, PlayerController NewPC);

event PostSeamlessTravel()
{
	local Controller C;

	foreach WorldInfo.AllControllers(class'Controller', C)
	{
		if (C.bIsPlayer)
		{
			if (PlayerController(C) == None)
			{
				HandleSeamlessTravelPlayer(C);
			}
			else
			{
				if (!C.PlayerReplicationInfo.bOnlySpectator)
				{
					NumTravellingPlayers++;
				}
				if (PlayerController(C).HasClientLoadedCurrentWorld())
				{
					HandleSeamlessTravelPlayer(C);
				}
			}
		}
	}
	if (bWaitingToStartMatch && !bDelayedStart && NumPlayers + NumBots > 0)
	{
		StartMatch();
	}
	if (WorldInfo.NetMode == NM_DedicatedServer)
	{
		UpdateGameSettings();
	}
}

function UpdateGameSettings();

event HandleSeamlessTravelPlayer(out Controller C)
{
	local Rotator StartRotation;
	local NavigationPoint StartSpot;
	local PlayerController PC;
	local PlayerController NewPC;
	local PlayerReplicationInfo OldPRI;

	PC = PlayerController(C);
	if (PC != None && PC.Class != PlayerControllerClass)
	{
		if (PC.Player != None)
		{
			NewPC = Spawn(PlayerControllerClass,,, PC.Location, PC.Rotation);
			if (NewPC == None)
			{
				PC.Destroy();
				return;
			}
			PC.CleanUpAudioComponents();
			PC.SeamlessTravelTo(NewPC);
			NewPC.SeamlessTravelFrom(PC);
			SwapPlayerControllers(PC, NewPC);
			PC = NewPC;
			C = NewPC;
		}
		else
		{
			PC.Destroy();
		}
	}
	else
	{
		C.PlayerReplicationInfo.Reset();
		OldPRI = C.PlayerReplicationInfo;
		C.InitPlayerReplicationInfo();
		OldPRI.SeamlessTravelTo(C.PlayerReplicationInfo);
		OldPRI.Destroy();
	}
	if (!bTeamGame && C.PlayerReplicationInfo.Team != None)
	{
		C.PlayerReplicationInfo.Team.Destroy();
		C.PlayerReplicationInfo.Team = None;
	}

	StartSpot = FindPlayerStart(C, C.GetTeamNum());
	if (StartSpot != None)
	{
		StartRotation.Yaw = StartSpot.Rotation.Yaw;
		C.SetLocation(StartSpot.Location);
		C.SetRotation(StartRotation);
	}
	C.StartSpot = StartSpot;
	if (PC != None)
	{
		PC.CleanUpAudioComponents();
		PC.ClientInitializeDataStores();
		PC.SetViewTarget(PC);
		if (PC.PlayerReplicationInfo.bOnlySpectator)
		{
			PC.GotoState('Spectating');
			PC.ClientGotoState('Spectating');
			PC.PlayerReplicationInfo.bIsSpectator = true;
			PC.PlayerReplicationInfo.bOutOfLives = true;
			NumSpectators++;
		}
		else
		{
			NumPlayers++;
			NumTravellingPlayers--;
			PC.GotoState('PlayerWaiting');
		}
		PC.ClientSetHUD(HUDType, ScoreBoardType);
		ReplicateStreamingStatus(PC);
		PC.ServerSendMusicInfo();
		if (CoverReplicatorBase != None)
		{
			PC.SpawnCoverReplicator();
		}
		PC.ClientSetOnlineStatus();
	}
	else
	{
		NumBots++;
		C.GotoState('RoundEnded');
	}
	if (BaseMutator != None)
	{
		BaseMutator.NotifyLogin(C);
	}
}

function UpdateGameSettingsCounts()
{
	if (GameSettings != None && GameSettings.bIsLanMatch)
	{
		GameSettings.NumOpenPublicConnections = GameSettings.NumPublicConnections - GetNumPlayers();
		if (GameSettings.NumOpenPublicConnections < 0)
		{
			GameSettings.NumOpenPublicConnections = 0;
		}
	}
}

function ProcessClientRegistrationCompletion(PlayerController PC, bool bWasSuccessful);

function StartArbitrationRegistration();

function StartArbitratedMatch();

function RegisterServerForArbitration();

function ArbitrationRegistrationComplete(bool bWasSuccessful);

function bool MatchIsInProgress()
{
	return true;
}

auto state PendingMatch
{
	function bool MatchIsInProgress()
	{
		return false;
	}

	function StartMatch()
	{
		if (bUsingArbitration)
		{
			StartArbitrationRegistration();
		}
		else
		{
			Global.StartMatch();
		}
	}

	function StartArbitrationRegistration()
	{
		local PlayerController PC;
		local UniqueNetId HostId;

		if (!bHasArbitratedHandshakeBegun)
		{
			bHasArbitratedHandshakeBegun = true;
			foreach LocalPlayerControllers(class'PlayerController', PC)
			{
				HostId = PC.PlayerReplicationInfo.UniqueId;
				break;
			}
			PendingArbitrationPCs.Length = 0;
			foreach WorldInfo.AllControllers(class'PlayerController', PC)
			{
				if (!PC.IsLocalPlayerController())
				{
					PC.ClientSetHostUniqueId(HostId);
					PC.ClientRegisterForArbitration();
					PendingArbitrationPCs[PendingArbitrationPCs.Length] = PC;
				}
				else
				{
					ArbitrationPCs[ArbitrationPCs.Length] = PC;
				}
			}
			SetTimer(ArbitrationHandshakeTimeout, false, 'ArbitrationTimeout');
		}
	}

	function RegisterServerForArbitration()
	{
		if (GameInterface != None)
		{
			GameInterface.AddArbitrationRegistrationCompleteDelegate(ArbitrationRegistrationComplete);
			GameInterface.RegisterForArbitration();
		}
		else
		{
			ArbitrationRegistrationComplete(true);
		}
	}

	function ArbitrationRegistrationComplete(bool bWasSuccessful)
	{
		GameInterface.AddArbitrationRegistrationCompleteDelegate(ArbitrationRegistrationComplete);
		if (bWasSuccessful)
		{
			StartArbitratedMatch();
		}
		else
		{
			ConsoleCommand("Disconnect");
		}
	}

	function ArbitrationTimeout()
	{
		local int Index;

		for (Index = 0; Index < PendingArbitrationPCs.Length; Index++)
		{
			AccessControl.KickPlayer(PendingArbitrationPCs[Index], GameMessageClass.default.MaxedOutMessage);
		}
		PendingArbitrationPCs.Length = 0;
		RegisterServerForArbitration();
	}

	function StartArbitratedMatch()
	{
		bNeedsEndGameHandshake = true;
		Global.StartMatch();
	}

	function ProcessClientRegistrationCompletion(PlayerController PC, bool bWasSuccessful)
	{
		local int FoundIndex;

		FoundIndex = PendingArbitrationPCs.Find(PC);
		if (FoundIndex != INDEX_NONE)
		{
			PendingArbitrationPCs.Remove(FoundIndex, 1);
			if (bWasSuccessful)
			{
				ArbitrationPCs[ArbitrationPCs.Length] = PC;
			}
			else
			{
				AccessControl.KickPlayer(PC, GameMessageClass.default.MaxedOutMessage);
			}
		}
		if (PendingArbitrationPCs.Length == 0)
		{
			SetTimer(0, false, 'ArbitrationTimeout');
			RegisterServerForArbitration();
		}
	}

	event EndState(name NextStateName)
	{
		SetTimer(0, false, 'ArbitrationTimeout');
		if (GameInterface != None)
		{
			GameInterface.ClearArbitrationRegistrationCompleteDelegate(ArbitrationRegistrationComplete);
		}
	}
}

function ProcessEndGameHandshake()
{
	local int Index;

	bHasEndGameHandshakeBegun = true;
	for (Index = 0; Index < ArbitrationPCs.Length; Index++)
	{
		if (!ArbitrationPCs[Index].bDeleteMe)
		{
			ArbitrationPCs[Index].ClientWriteArbitrationEndGameData(OnlineStatsWriteClass);
			PendingArbitrationPCs[PendingArbitrationPCs.Length] = ArbitrationPCs[Index];
		}
	}
	if (PendingArbitrationPCs.Length == 0)
	{
		ServerWriteArbitrationEndGameData();
	}
	else
	{
		SetTimer(5, false, 'ServerWriteArbitrationEndGameData');
	}
}

function ProcessClientDataWriteCompletion(PlayerController PC)
{
	local int FoundIndex;

	FoundIndex = PendingArbitrationPCs.Find(PC);
	if (FoundIndex != INDEX_NONE)
	{
		PendingArbitrationPCs.Remove(FoundIndex, 1);
	}
	if (PendingArbitrationPCs.Length == 0)
	{
		ServerWriteArbitrationEndGameData();
	}
}

function ServerWriteArbitrationEndGameData()
{
	SetTimer(0, false, 'ServerWriteArbitrationEndGameData');
	WriteOnlineStats();
	WriteOnlinePlayerScores();
	if (GameInterface != None)
	{
		GameInterface.EndOnlineGame();
	}
	bIsEndGameHandshakeComplete = true;
	PendingArbitrationPCs.Length = 0;
	ArbitrationPCs.Length = 0;
	RestartGame();
}

function NotifyArbitratedMatchEnd()
{
	local PlayerController PC;

	foreach WorldInfo.AllControllers(class'PlayerController', PC)
	{
		if (PC.IsLocalPlayerController() == false)
		{
			PC.ClientArbitratedMatchEnded();
		}
	}
	foreach WorldInfo.AllControllers(class'PlayerController', PC)
	{
		if (PC.IsLocalPlayerController())
		{
			PC.ClientArbitratedMatchEnded();
		}
	}
}

function UpdateGameplayMuteList(PlayerController PC);

function RecalculateSkillRating()
{
	local int Index;
	local array<UniqueNetId> Players;
	local UniqueNetId ZeroId;

	if (WorldInfo.NetMode != NM_Standalone && OnlineSub != None && OnlineSub.GameInterface != None)
	{
		for (Index = 0; Index < GameReplicationInfo.PRIArray.Length; Index++)
		{
			if (ZeroId != GameReplicationInfo.PRIArray[Index].UniqueId)
			{
				Players[Players.Length] = GameReplicationInfo.PRIArray[Index].UniqueId;
			}
		}
		OnlineSub.GameInterface.RecalculateSkillRating(Players);
	}
}

event MatineeCancelled();

function bool ProcessServerLogin()
{
	if (OnlineSub != None && OnlineSub.PlayerInterface != None)
	{
		OnlineSub.PlayerInterface.AddLoginChangeDelegate(OnLoginChange);
		OnlineSub.PlayerInterface.AddLoginFailedDelegate(0, OnLoginFailed);
		if (OnlineSub.PlayerInterface.AutoLogin() == false)
		{
			ClearAutoLoginDelegates();
			return false;
		}
		return true;
	}
	return false;
}

function ClearAutoLoginDelegates()
{
	if (OnlineSub.PlayerInterface != None)
	{
		OnlineSub.PlayerInterface.ClearLoginChangeDelegate(OnLoginChange);
		OnlineSub.PlayerInterface.ClearLoginFailedDelegate(0, OnLoginFailed);
	}
}

function OnLoginFailed(byte LocalUserNum, EOnlineServerConnectionStatus ErrorCode)
{
	ClearAutoLoginDelegates();
}

function OnLoginChange()
{
	ClearAutoLoginDelegates();
	RegisterServer();
}

function RegisterServer()
{
	if (OnlineGameSettingsClass != None && OnlineSub != None && OnlineSub.GameInterface != None)
	{
		GameSettings = new OnlineGameSettingsClass;
		GameSettings.UpdateFromURL(ServerOptions, self);
		OnlineSub.GameInterface.AddCreateOnlineGameCompleteDelegate(OnServerCreateComplete);
		if (!OnlineSub.GameInterface.CreateOnlineGame(0, GameSettings))
		{
			OnlineSub.GameInterface.ClearCreateOnlineGameCompleteDelegate(OnServerCreateComplete);
		}
	}
}

function OnServerCreateComplete(bool bWasSuccessful)
{
	OnlineSub.GameInterface.ClearCreateOnlineGameCompleteDelegate(OnServerCreateComplete);
	if (bWasSuccessful == false)
	{
		if (GameSettings.bIsLanMatch == false)
		{
			GameSettings.bIsLanMatch = true;
			OnlineSub.GameInterface.AddCreateOnlineGameCompleteDelegate(OnServerCreateComplete);
			if (!OnlineSub.GameInterface.CreateOnlineGame(0, GameSettings))
			{
				OnlineSub.GameInterface.ClearCreateOnlineGameCompleteDelegate(OnServerCreateComplete);
			}
		}
	}
	else
	{
		UpdateGameSettings();
	}
}

event StartAutomatedMapTestTimer()
{
	if (WorldInfo != None && AutomatedTestingMapIndex < 0 && bCheckingForMemLeaks == true)
	{
		WorldInfo.DoMemoryTracking();
	}
	SetTimer(15, false, 'CloseAutomatedMapTestTimer');
}

function CloseAutomatedMapTestTimer()
{
	if (AutomatedTestingMapIndex < 0)
	{
		RestartGame();
	}
}

function IncrementAutomatedTestingMapIndex()
{
	if (bUsingAutomatedTestingMapList)
	{
		if (bAutomatedTestingWithOpen != true && AutomatedTestingMapIndex >= 0)
		{
			AutomatedTestingMapIndex++;
		}
	}
}

function IncrementNumberOfMatchesPlayed()
{
	NumberOfMatchesPlayed++;
}

event SetPlayerStart(string StartLocation);

native static function bool IsPhysXEnhanced();

defaultproperties
{
	bRestartLevel=true
	bPauseable=true
	bDelayedStart=true
	bChangeLevels=true
	PauseGameSpeed=0.0000001
	GameDifficulty=1.0
	GameSpeed=1.0
	HUDType=class'HUD'
	MaxSpectators=2
	MaxSpectatorsAllowed=32
	MaxPlayers=16
	MaxPlayersAllowed=32
	CurrentID=1
	DefaultPlayerName="Player"
	GameName="Game"
	FearCostFallOff=0.95
	DeathMessageClass=class'LocalMessage'
	GameMessageClass=class'GameMessage'
	AccessControlClass=class'AccessControl'
	BroadcastHandlerClass=class'BroadcastHandler'
	PlayerControllerClass=class'PlayerController'
	PlayerReplicationInfoClass=class'PlayerReplicationInfo'
	GameReplicationInfoClass=class'GameReplicationInfo'
	TimeMarginSlack=1.35
	MinTimeMargin=-1.0
	Components.Remove(Sprite)
}
