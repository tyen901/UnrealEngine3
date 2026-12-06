class OnlineGameInterfaceImpl extends Object within OnlineSubsystemCommonImpl
	native
	config(Engine)
	implements(OnlineGameInterface);

var OnlineSubsystemCommonImpl OwningSubsystem;
var const OnlineGameSettings GameSettings;
var const OnlineGameSearch GameSearch;
var const OnlineSubsystem.EOnlineGameState CurrentGameState;
var const OnlineSubsystem.ELanBeaconState LanBeaconState;
var const byte LanNonce[8];
var array< delegate<OnCreateOnlineGameComplete> > CreateOnlineGameCompleteDelegates;
var array< delegate<OnDestroyOnlineGameComplete> > DestroyOnlineGameCompleteDelegates;
var array< delegate<OnJoinOnlineGameComplete> > JoinOnlineGameCompleteDelegates;
var array< delegate<OnStartOnlineGameComplete> > StartOnlineGameCompleteDelegates;
var array< delegate<OnEndOnlineGameComplete> > EndOnlineGameCompleteDelegates;
var array< delegate<OnFindOnlineGamesComplete> > FindOnlineGamesCompleteDelegates;
var array< delegate<OnCancelFindOnlineGamesComplete> > CancelFindOnlineGamesCompleteDelegates;
var const config int LanAnnouncePort;
var const config int LanGameUniqueId;
var const config int LanPacketPlatformMask;
var float LanQueryTimeLeft;
var config float LanQueryTimeout;
var native const transient Pointer LanBeacon;
var private native const transient Pointer SessionInfo;

delegate OnFindOnlineGamesComplete(bool bWasSuccessful);

function OnlineSubsystem.EOnlineGameState GetOnlineGameState()
{
	return CurrentGameState;
}

function OnlineGameSettings GetGameSettings()
{
	return GameSettings;
}

function OnlineGameSearch GetGameSearch()
{
	return GameSearch;
}

native function bool CreateOnlineGame(byte HostingPlayerNum, OnlineGameSettings NewGameSettings);

delegate OnCreateOnlineGameComplete(bool bWasSuccessful);

function AddCreateOnlineGameCompleteDelegate(delegate<OnCreateOnlineGameComplete> CreateOnlineGameCompleteDelegate)
{
	if(CreateOnlineGameCompleteDelegates.Find(CreateOnlineGameCompleteDelegate) == -1)
	{
		CreateOnlineGameCompleteDelegates[CreateOnlineGameCompleteDelegates.Length] = CreateOnlineGameCompleteDelegate;
	}
}

function ClearCreateOnlineGameCompleteDelegate(delegate<OnCreateOnlineGameComplete> CreateOnlineGameCompleteDelegate)
{
	local int RemoveIndex;

	RemoveIndex = CreateOnlineGameCompleteDelegates.Find(CreateOnlineGameCompleteDelegate);
	if(RemoveIndex != -1)
	{
		CreateOnlineGameCompleteDelegates.Remove(RemoveIndex, 1);
	}
}

function bool UpdateOnlineGame(OnlineGameSettings UpdatedGameSettings);

native function bool DestroyOnlineGame();

delegate OnDestroyOnlineGameComplete(bool bWasSuccessful);

function AddDestroyOnlineGameCompleteDelegate(delegate<OnDestroyOnlineGameComplete> DestroyOnlineGameCompleteDelegate)
{
	if(DestroyOnlineGameCompleteDelegates.Find(DestroyOnlineGameCompleteDelegate) == -1)
	{
		DestroyOnlineGameCompleteDelegates[DestroyOnlineGameCompleteDelegates.Length] = DestroyOnlineGameCompleteDelegate;
	}
}

function ClearDestroyOnlineGameCompleteDelegate(delegate<OnDestroyOnlineGameComplete> DestroyOnlineGameCompleteDelegate)
{
	local int RemoveIndex;

	RemoveIndex = DestroyOnlineGameCompleteDelegates.Find(DestroyOnlineGameCompleteDelegate);
	if(RemoveIndex != -1)
	{
		DestroyOnlineGameCompleteDelegates.Remove(RemoveIndex, 1);
	}
}

native function bool FindOnlineGames(byte SearchingPlayerNum, OnlineGameSearch SearchSettings);

function AddFindOnlineGamesCompleteDelegate(delegate<OnFindOnlineGamesComplete> FindOnlineGamesCompleteDelegate)
{
	if(FindOnlineGamesCompleteDelegates.Find(FindOnlineGamesCompleteDelegate) == -1)
	{
		FindOnlineGamesCompleteDelegates[FindOnlineGamesCompleteDelegates.Length] = FindOnlineGamesCompleteDelegate;
	}
}

function ClearFindOnlineGamesCompleteDelegate(delegate<OnFindOnlineGamesComplete> FindOnlineGamesCompleteDelegate)
{
	local int RemoveIndex;

	RemoveIndex = FindOnlineGamesCompleteDelegates.Find(FindOnlineGamesCompleteDelegate);
	if(RemoveIndex != -1)
	{
		FindOnlineGamesCompleteDelegates.Remove(RemoveIndex, 1);
	}
}

native function bool CancelFindOnlineGames();

delegate OnCancelFindOnlineGamesComplete(bool bWasSuccessful);

function AddCancelFindOnlineGamesCompleteDelegate(delegate<OnCancelFindOnlineGamesComplete> CancelFindOnlineGamesCompleteDelegate)
{
	if(CancelFindOnlineGamesCompleteDelegates.Find(CancelFindOnlineGamesCompleteDelegate) == -1)
	{
		CancelFindOnlineGamesCompleteDelegates[CancelFindOnlineGamesCompleteDelegates.Length] = CancelFindOnlineGamesCompleteDelegate;
	}
}

function ClearCancelFindOnlineGamesCompleteDelegate(delegate<OnCancelFindOnlineGamesComplete> CancelFindOnlineGamesCompleteDelegate)
{
	local int RemoveIndex;

	RemoveIndex = CancelFindOnlineGamesCompleteDelegates.Find(CancelFindOnlineGamesCompleteDelegate);
	if(RemoveIndex != -1)
	{
		CancelFindOnlineGamesCompleteDelegates.Remove(RemoveIndex, 1);
	}
}

native function bool FreeSearchResults(OnlineGameSearch Search);

native function bool JoinOnlineGame(byte PlayerNum, const out OnlineGameSearch.OnlineGameSearchResult DesiredGame);

delegate OnJoinOnlineGameComplete(bool bWasSuccessful);

function AddJoinOnlineGameCompleteDelegate(delegate<OnJoinOnlineGameComplete> JoinOnlineGameCompleteDelegate)
{
	if(JoinOnlineGameCompleteDelegates.Find(JoinOnlineGameCompleteDelegate) == -1)
	{
		JoinOnlineGameCompleteDelegates[JoinOnlineGameCompleteDelegates.Length] = JoinOnlineGameCompleteDelegate;
	}
}

function ClearJoinOnlineGameCompleteDelegate(delegate<OnJoinOnlineGameComplete> JoinOnlineGameCompleteDelegate)
{
	local int RemoveIndex;

	RemoveIndex = JoinOnlineGameCompleteDelegates.Find(JoinOnlineGameCompleteDelegate);
	if(RemoveIndex != -1)
	{
		JoinOnlineGameCompleteDelegates.Remove(RemoveIndex, 1);
	}
}

native function bool GetResolvedConnectString(out string ConnectInfo);

function bool RegisterPlayer(OnlineSubsystem.UniqueNetId PlayerId, bool bWasInvited);

delegate OnRegisterPlayerComplete(bool bWasSuccessful);

function AddRegisterPlayerCompleteDelegate(delegate<OnRegisterPlayerComplete> RegisterPlayerCompleteDelegate);

function ClearRegisterPlayerCompleteDelegate(delegate<OnRegisterPlayerComplete> RegisterPlayerCompleteDelegate);

function bool UnregisterPlayer(OnlineSubsystem.UniqueNetId PlayerId);

delegate OnUnregisterPlayerComplete(bool bWasSuccessful);

function AddUnregisterPlayerCompleteDelegate(delegate<OnUnregisterPlayerComplete> UnregisterPlayerCompleteDelegate);

function ClearUnregisterPlayerCompleteDelegate(delegate<OnUnregisterPlayerComplete> UnregisterPlayerCompleteDelegate);

native function bool StartOnlineGame();

delegate OnStartOnlineGameComplete(bool bWasSuccessful);

function AddStartOnlineGameCompleteDelegate(delegate<OnStartOnlineGameComplete> StartOnlineGameCompleteDelegate)
{
	if(StartOnlineGameCompleteDelegates.Find(StartOnlineGameCompleteDelegate) == -1)
	{
		StartOnlineGameCompleteDelegates[StartOnlineGameCompleteDelegates.Length] = StartOnlineGameCompleteDelegate;
	}
}

function ClearStartOnlineGameCompleteDelegate(delegate<OnStartOnlineGameComplete> StartOnlineGameCompleteDelegate)
{
	local int RemoveIndex;

	RemoveIndex = StartOnlineGameCompleteDelegates.Find(StartOnlineGameCompleteDelegate);
	if(RemoveIndex != -1)
	{
		StartOnlineGameCompleteDelegates.Remove(RemoveIndex, 1);
	}
}

native function bool EndOnlineGame();

delegate OnEndOnlineGameComplete(bool bWasSuccessful);

function AddEndOnlineGameCompleteDelegate(delegate<OnEndOnlineGameComplete> EndOnlineGameCompleteDelegate)
{
	if(EndOnlineGameCompleteDelegates.Find(EndOnlineGameCompleteDelegate) == -1)
	{
		EndOnlineGameCompleteDelegates[EndOnlineGameCompleteDelegates.Length] = EndOnlineGameCompleteDelegate;
	}
}

function ClearEndOnlineGameCompleteDelegate(delegate<OnEndOnlineGameComplete> EndOnlineGameCompleteDelegate)
{
	local int RemoveIndex;

	RemoveIndex = EndOnlineGameCompleteDelegates.Find(EndOnlineGameCompleteDelegate);
	if(RemoveIndex != -1)
	{
		EndOnlineGameCompleteDelegates.Remove(RemoveIndex, 1);
	}
}

function bool RegisterForArbitration();

delegate OnArbitrationRegistrationComplete(bool bWasSuccessful);

function AddArbitrationRegistrationCompleteDelegate(delegate<OnArbitrationRegistrationComplete> ArbitrationRegistrationCompleteDelegate);

function ClearArbitrationRegistrationCompleteDelegate(delegate<OnArbitrationRegistrationComplete> ArbitrationRegistrationCompleteDelegate);

function array<OnlineSubsystem.OnlineArbitrationRegistrant> GetArbitratedPlayers();

function AddGameInviteAcceptedDelegate(byte LocalUserNum, delegate<OnGameInviteAccepted> GameInviteAcceptedDelegate);

function ClearGameInviteAcceptedDelegate(byte LocalUserNum, delegate<OnGameInviteAccepted> GameInviteAcceptedDelegate);

delegate OnGameInviteAccepted(OnlineGameSettings GameInviteSettings);

function bool AcceptGameInvite(byte LocalUserNum);

function bool RecalculateSkillRating(const out array<OnlineSubsystem.UniqueNetId> Players);

defaultproperties
{
	LanAnnouncePort=14001
	LanQueryTimeout=5.0000000
}
