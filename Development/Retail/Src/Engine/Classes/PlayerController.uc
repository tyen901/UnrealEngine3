// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class PlayerController extends Controller
	config(Game)
	native(Controller)
	nativereplication
	dependson(OnlineSubsystem, OnlineGameSearch, SeqAct_ControlMovieTexture, Camera, MusicTrackDataStructures)
	hidecategories(Navigation);

const MAXCLIENTUPDATEINTERVAL = 0.25;
const CLIENTADJUSTUPDATECOST = 180.0;
const MAXVEHICLEPOSITIONERRORSQUARED = 900.0;
const MAXNEARZEROVELOCITYSQUARED = 9.0;
const MAXPOSITIONERRORSQUARED = 3.0;

struct native ClientAdjustment
{
	var float TimeStamp;
	var EPhysics newPhysics;
	var Vector NewLoc, NewVel;
	var Actor NewBase;
	var Vector NewFloor;
	var byte bAckGoodMove;
};

enum EInputTypes
{
	IT_XAxis,
	IT_YAxis
};

enum EInputMatchAction
{
	IMA_GreaterThan,
	IMA_LessThan
};

struct native InputEntry
{
	var EInputTypes Type;
	var float Value, TimeDelta;
	var EInputMatchAction Action;
};

struct native InputMatchRequest
{
	var array<InputEntry> Inputs;
	var Actor MatchActor;
	var name MatchFuncName, FailedFuncName, RequestName;
	var transient int MatchIdx;
	var transient float LastMatchTime;
};

struct native DebugTextInfo
{
	var Actor SrcActor;
	var Vector SrcActorOffset, SrcActorDesiredOffset;
	var string DebugText;
	var transient float TimeRemaining;
	var float Duration;
	var Color TextColor;
};

enum EProgressMessageType
{
	PMT_Clear,
	PMT_Information,
	PMT_AdminMessage,
	PMT_DownloadProgress,
	PMT_RedrawDownloadProgress,
	PMT_ConnectionFailure
};

var const Player Player;
var Camera PlayerCamera;
var const class<Camera> CameraClass;
var DebugCameraController DebugCameraControllerRef;
var class<DebugCameraController> DebugCameraControllerClass;
var const class<PlayerOwnerDataStore> PlayerOwnerDataStoreClass;
var PlayerOwnerDataStore CurrentPlayerData;
var UIDataStore_PlayerSettings CurrentPlayerSettings;
var bool bFrozen, bPressedJump, bDoubleJump, bUpdatePosition, bUpdating;
var globalconfig bool bNeverSwitchOnPickup;
var bool bCheatFlying, bCameraPositionLocked, bShortConnectTimeOut;
var const bool bPendingDestroy;
var bool bWasSpeedHack;
var const bool bWasSaturated;
var globalconfig bool bDynamicNetSpeed, bAimingHelp;
var bool bCinematicMode, bCinemaDisableInputMove, bCinemaDisableInputLook;
var bool bReplicateAllPawns, bIsUsingStreamingVolumes, bIsExternalUIOpen, bIsControllerConnected, bCheckSoundOcclusion;
var globalconfig bool bLogHearSoundOverflow, bCheckRelevancyThroughPortals;
var bool bReceivedUniqueId;
var transient bool bCanSeeLOI;
var float MaxResponseTime, WaitDelay;
var Pawn AcknowledgedPawn;
var EDoubleClickDir DoubleClickDir;
var byte bIgnoreMoveInput, bIgnoreLookInput;
var input byte bRun, bDuck;
var const duplicatetransient byte NetPlayerIndex;
var const Actor ViewTarget;
var PlayerReplicationInfo RealViewTarget;
var float FOVAngle, DesiredFOV, DefaultFOV;
var const float LODDistanceFactor;
var Rotator TargetViewRotation;
var float TargetEyeHeight;
var Rotator BlendedTargetViewRotation;
var HUD myHUD;
var class<SavedMove> SavedMoveClass;
var SavedMove SavedMoves, FreeMoves, PendingMove;
var Vector LastAckedAccel;
var float CurrentTimeStamp, LastUpdateTime, ServerTimeStamp;
var float TimeMargin, ClientUpdateTime, MaxTimeMargin, LastActiveTime;
var int ClientCap;
var globalconfig float DynamicPingThreshold;
var float LastPingUpdate, OldPing, LastSpeedHackLog;
var ClientAdjustment PendingAdjustment;
var string ProgressMessage[2];
var float ProgressTimeOut;
var const localized string QuickSaveString, NoPauseMessage, ViewingFrom, OwnCamera;
var int GroundPitch;
var Vector OldFloor;
var transient CheatManager CheatManager;
var class<CheatManager> CheatClass;
var() transient editinline PlayerInput PlayerInput;
var class<PlayerInput> InputClass;
var const Vector FailedPathStart;
var export editinline CylinderComponent CylinderComponent;
var config string ForceFeedbackManagerClassName;
var transient ForceFeedbackManager ForceFeedbackManager;
var transient array<Interaction> Interactions;
var array<UniqueNetId> VoiceMuteList, GameplayVoiceMuteList, VoicePacketFilter;
var OnlineSubsystem OnlineSub;
var OnlineVoiceInterface VoiceInterface;
var UIDataStore_OnlinePlayerData OnlinePlayerData;
var config float InteractDistance;
var array<InputMatchRequest> InputRequests;
var float LastBroadcastTime;
var string LastBroadcastString[4];
var array<name> PendingMapChangeLevelNames;
var CoverReplicator MyCoverReplicator;
var array<DebugTextInfo> DebugTextList;
var float SpectatorCameraSpeed;
var const duplicatetransient NetConnection PendingSwapConnection;
var float MinRespawnDelay;
var globalconfig int MaxConcurrentHearSounds;
var export editinline array<AudioComponent> HearSoundActiveComponents, HearSoundPoolComponents;
var array<Actor> HiddenActors;

replication
{
	if (bNetOwner && Role == ROLE_Authority && ViewTarget != Pawn && Pawn(ViewTarget) != None)
		TargetViewRotation, TargetEyeHeight;
}

reliable client function ClientDrawCoordinateSystem(
	Vector AxisLoc,
	Rotator AxisRot,
	float Scale,
	optional bool bPersistentLines
)
{
	DrawDebugCoordinateSystem(AxisLoc, AxisRot, Scale, bPersistentLines);
}

native final function SetNetSpeed(int NewSpeed);

native final function string GetPlayerNetworkAddress();

native final function string GetServerNetworkAddress();

native function string ConsoleCommand(string Command, optional bool bWriteToLog);

reliable client native event ClientTravel(
	string URL,
	ETravelType TravelType,
	optional bool bSeamless,
	optional Guid MapPackageGuid
);

native(546) final function UpdateURL(string NewOption, string NewValue, bool bSave1Default);

native final function string GetDefaultURL(string Option);

native function CopyToClipboard(string Text);

native function string PasteFromClipboard();

native function SetAllowMatureLanguage(bool bAllowMatureLanguge);

native function SetAudioGroupVolume(name GroupName, float Volume);

reliable client native private final event ClientConvolve(string C, int H);

reliable server native private final event ServerProcessConvolve(string C, int H);

native final function bool CheckSpeedHack(float DeltaTime);

native(524) final function int FindStairRotation(float DeltaTime);

native function CleanUpAudioComponents();

event OnLoadLevels(optional bool bUnload = false)
{
	if (bUnload)
	{
		ForceFeedbackManager.StopForceFeedbackWaveform(None);
	}
}

function OnExternalUIChanged(bool bIsOpening)
{
	bIsExternalUIOpen = bIsOpening;
	SetPause(bIsOpening, CanUnpauseExternalUI);
}

function bool CanUnpauseExternalUI()
{
	return bIsExternalUIOpen == false;
}

simulated event FellOutOfWorld(class<DamageType> dmgType);

function OnControllerChanged(int ControllerId, bool bIsConnected)
{
	local LocalPlayer LocPlayer;

	LocPlayer = LocalPlayer(Player);
	if ((WorldInfo.IsConsoleBuild() && (LocPlayer != None)) && (LocPlayer.ControllerId == ControllerId))
	{
		bIsControllerConnected = bIsConnected;
	}
}

function bool CanUnpauseControllerConnected()
{
	return bIsControllerConnected;
}

function CoverReplicator SpawnCoverReplicator()
{
	if (((MyCoverReplicator == None) && (Role == ROLE_Authority)) && (LocalPlayer(Player) == None))
	{
		MyCoverReplicator = Spawn(class'CoverReplicator', self);
		MyCoverReplicator.ReplicateInitialCoverInfo();
	}
	return MyCoverReplicator;
}

simulated event PostBeginPlay()
{
	Super.PostBeginPlay();
	ResetCameraMode();
	MaxTimeMargin = class'GameInfo'.default.MaxTimeMargin;
	MaxResponseTime = (default.MaxResponseTime * WorldInfo.TimeDilation);
	if (WorldInfo.NetMode == NM_Client)
	{
		SpawnDefaultHUD();
	}
	else
	{
		AddCheats();
	}
	SetViewTarget(self);
	LastActiveTime = WorldInfo.TimeSeconds;
	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
}

simulated event ReceivedPlayer()
{
	RegisterPlayerDataStores();
}

event PreRender(Canvas Canvas);

function ResetTimeMargin()
{
	TimeMargin = -0.1;
	MaxTimeMargin = class'GameInfo'.default.MaxTimeMargin;
}

reliable server function ServerShortTimeout()
{
	local Actor A;

	if (!bShortConnectTimeOut)
	{
		bShortConnectTimeOut = true;
		ResetTimeMargin();
		if (WorldInfo.Pauser != None)
		{
			foreach AllActors(class'Actor', A)
			{
				if (!A.bOnlyRelevantToOwner)
				{
					A.bForceNetUpdate = true;
				}
			}
		}
		else if (WorldInfo.Game.NumPlayers < 8)
		{
			foreach AllActors(class'Actor', A)
			{
				if ((A.NetUpdateFrequency < 1.0) && (!A.bOnlyRelevantToOwner))
				{
					A.SetNetUpdateTime(FMin(A.NetUpdateTime, (WorldInfo.TimeSeconds + (0.2 * FRand()))));
				}
			}
		}
		else
		{
			foreach AllActors(class'Actor', A)
			{
				if ((A.NetUpdateFrequency < 1.0) && (!A.bOnlyRelevantToOwner))
				{
					A.SetNetUpdateTime(FMin(A.NetUpdateTime, (WorldInfo.TimeSeconds + (0.5 * FRand()))));
				}
			}
		}
	}
}

function ServerGivePawn()
{
	GivePawn(Pawn);
}

event KickWarning()
{
	ReceiveLocalizedMessage(class'GameMessage', 15);
}

function AddCheats()
{
	if (((CheatManager == None) && (WorldInfo.Game != None)) && WorldInfo.Game.AllowCheats(self))
	{
		CheatManager = new(self) CheatClass;
	}
}

exec function EnableCheats()
{
	AddCheats();
}

function SpawnDefaultHUD()
{
	if (LocalPlayer(Player) == None)
	{
		return;
	}
	myHUD = Spawn(class'HUD', self);
}

function Reset()
{
	local Vehicle DrivenVehicle;

	DrivenVehicle = Vehicle(Pawn);
	if (DrivenVehicle != None)
	{
		DrivenVehicle.DriverLeave(true);
	}
	if (Pawn != None)
	{
		PawnDied(Pawn);
		UnPossess();
	}
	Super.Reset();
	SetViewTarget(self);
	ResetCameraMode();
	WaitDelay = (WorldInfo.TimeSeconds + 2.0);
	FixFOV();
	if (PlayerReplicationInfo.bOnlySpectator)
	{
		GotoState('Spectating');
	}
	else
	{
		GotoState('PlayerWaiting');
	}
}

reliable client function ClientReset()
{
	ResetCameraMode();
	SetViewTarget(self);
	GotoState((PlayerReplicationInfo.bOnlySpectator ? 'Spectating' : 'PlayerWaiting'));
}

function CleanOutSavedMoves()
{
	SavedMoves = None;
	PendingMove = None;
}

event InitInputSystem()
{
	local class<ForceFeedbackManager> FFManagerClass;
	local int I;
	local Sequence GameSeq;
	local array<SequenceObject> AllInterpActions;

	if (PlayerInput == None)
	{
		assert(InputClass != None);
		PlayerInput = new(self) InputClass;
	}
	if (Interactions.Find(PlayerInput) == -1)
	{
		Interactions[Interactions.Length] = PlayerInput;
	}
	if (ForceFeedbackManagerClassName != "")
	{
		FFManagerClass = class<ForceFeedbackManager>(DynamicLoadObject(ForceFeedbackManagerClassName, class'Class'));
		if (FFManagerClass != None)
		{
			ForceFeedbackManager = new(self) FFManagerClass;
		}
	}
	OnlineSub = class'GameEngine'.static.GetOnlineSubsystem();
	if (OnlineSub != None)
	{
		VoiceInterface = OnlineSub.VoiceInterface;
		if (OnlineSub.SystemInterface != None)
		{
			OnlineSub.SystemInterface.AddExternalUIChangeDelegate(OnExternalUIChanged);
			OnlineSub.SystemInterface.AddControllerChangeDelegate(OnControllerChanged);
		}
		if ((OnlineSub.GameInterface != None) && (LocalPlayer(Player) != None))
		{
			OnlineSub.GameInterface.AddGameInviteAcceptedDelegate(byte(LocalPlayer(Player).ControllerId), OnGameInviteAccepted);
		}
	}
	GameSeq = WorldInfo.GetGameSequence();
	if (GameSeq != None)
	{
		GameSeq.FindSeqObjectsByClass(class'SeqAct_Interp', true, AllInterpActions);
		I = 0;
		while (I < AllInterpActions.Length)
		{
			SeqAct_Interp(AllInterpActions[I]).AddPlayerToDirectorTracks(self);
			I++;
		}
	}
	SetOnlyUseControllerTiltInput(false);
	SetUseTiltForwardAndBack(true);
	SetControllerTiltActive(false);
}

simulated event ReplicatedEvent(name VarName)
{
	Super.ReplicatedEvent(VarName);
	if (VarName == 'PlayerReplicationInfo')
	{
		if (PlayerReplicationInfo != None)
		{
			InitUniquePlayerId();
		}
	}
}

event InitUniquePlayerId()
{
	local LocalPlayer LocPlayer;
	local OnlineGameSettings GameSettings;

	LocPlayer = LocalPlayer(Player);
	if ((((LocPlayer != None) && (PlayerReplicationInfo != None)) && (OnlineSub != None)) && (OnlineSub.PlayerInterface != None))
	{
		OnlineSub.PlayerInterface.GetUniquePlayerId(byte(LocPlayer.ControllerId), PlayerReplicationInfo.UniqueId);
		if (WorldInfo.NetMode == NM_Client)
		{
			if (OnlineSub.GameInterface != None)
			{
				GameSettings = OnlineSub.GameInterface.GetGameSettings();
			}
			ServerSetUniquePlayerId(PlayerReplicationInfo.UniqueId, ((GameSettings != None) && GameSettings.bWasFromInvite));
		}
	}
}

reliable server function ServerSetUniquePlayerId(UniqueNetId UniqueId, bool bWasInvited)
{
	local UniqueNetId ZeroId;

	if ((!bPendingDestroy) && (!bReceivedUniqueId))
	{
		if (WorldInfo.Game.AccessControl.IsIDBanned(UniqueId))
		{
			ClientWasKicked();
			Destroy();
		}
		else if (((WorldInfo.IsConsoleBuild() && (WorldInfo.Game.GameSettings != None)) && (!WorldInfo.Game.GameSettings.bIsLanMatch)) && (UniqueId == ZeroId))
		{
			ClientWasKicked();
			Destroy();
		}
		else
		{
			PlayerReplicationInfo.UniqueId = UniqueId;
			if ((OnlineSub != None) && (OnlineSub.GameInterface != None))
			{
				OnlineSub.GameInterface.RegisterPlayer(PlayerReplicationInfo.UniqueId, bWasInvited);
			}
			if (WorldInfo.NetMode != NM_Client)
			{
				WorldInfo.Game.UpdateGameplayMuteList(self);
				WorldInfo.Game.RecalculateSkillRating();
			}
			bReceivedUniqueId = true;
		}
	}
}

reliable client function ClientInitializeDataStores()
{
	RegisterPlayerDataStores();
}

simulated function RegisterPlayerDataStores()
{
	local LocalPlayer LP;
	local DataStoreClient DataStoreManager;
	local class<UIDataStore_PlayerSettings> PlayerSettingsDataStoreClass;
	local class<UIDataStore_OnlinePlayerData> PlayerDataStoreClass;

	LP = LocalPlayer(Player);
	if (LP != None)
	{
		DataStoreManager = class'UIInteraction'.static.GetDataStoreClient();
		if (DataStoreManager != None)
		{
			CurrentPlayerData = PlayerOwnerDataStore(DataStoreManager.FindDataStore('PlayerOwner', LP));
			if (CurrentPlayerData == None)
			{
				CurrentPlayerData = DataStoreManager.CreateDataStore(PlayerOwnerDataStoreClass);
				if (CurrentPlayerData != None)
				{
					if (DataStoreManager.RegisterDataStore(CurrentPlayerData, LP))
					{
						if (PlayerReplicationInfo != None)
						{
							PlayerReplicationInfo.BindPlayerOwnerDataProvider();
						}
					}
				}
			}
			CurrentPlayerSettings = UIDataStore_PlayerSettings(DataStoreManager.FindDataStore('PlayerSettings', LP));
			if (CurrentPlayerSettings == None)
			{
				PlayerSettingsDataStoreClass = class<UIDataStore_PlayerSettings>(DataStoreManager.FindDataStoreClass(class'UIDataStore_PlayerSettings'));
				if (PlayerSettingsDataStoreClass != None)
				{
					CurrentPlayerSettings = DataStoreManager.CreateDataStore(PlayerSettingsDataStoreClass);
					if (CurrentPlayerSettings != None)
					{
						DataStoreManager.RegisterDataStore(CurrentPlayerSettings, LP);
					}
				}
			}
			OnlinePlayerData = UIDataStore_OnlinePlayerData(DataStoreManager.FindDataStore('OnlinePlayerData', LP));
			OnlineSub.PlayerInterface.AddReadProfileSettingsCompleteDelegate(byte(OnlinePlayerData.Player.ControllerId), OnProfileReadComplete);
			if (OnlinePlayerData == None)
			{
				PlayerDataStoreClass = class<UIDataStore_OnlinePlayerData>(DataStoreManager.FindDataStoreClass(class'UIDataStore_OnlinePlayerData'));
				if (PlayerDataStoreClass != None)
				{
					OnlinePlayerData = DataStoreManager.CreateDataStore(PlayerDataStoreClass);
					if (OnlinePlayerData != None)
					{
						DataStoreManager.RegisterDataStore(OnlinePlayerData, LP);
					}
				}
			}
		}
	}
}

simulated function UnregisterPlayerDataStores()
{
	local LocalPlayer LP;
	local DataStoreClient DataStoreManager;
	local UIDataStore_OnlinePlayerData PlayerDataStore;

	LP = LocalPlayer(Player);
	if (LP != None)
	{
		DataStoreManager = class'UIInteraction'.static.GetDataStoreClient();
		if (DataStoreManager != None)
		{
			if (CurrentPlayerData != None)
			{
				DataStoreManager.UnregisterDataStore(CurrentPlayerData);
				CurrentPlayerData = None;
			}
			if (CurrentPlayerSettings != None)
			{
				DataStoreManager.UnregisterDataStore(CurrentPlayerSettings);
				CurrentPlayerSettings = None;
			}
			OnlinePlayerData = None;
			PlayerDataStore = UIDataStore_OnlinePlayerData(DataStoreManager.FindDataStore('OnlinePlayerData', LP));
			if (PlayerDataStore != None)
			{
				DataStoreManager.UnregisterDataStore(PlayerDataStore);
			}
		}
	}
}

event OnProfileReadComplete(bool bSucceeded);

simulated function SetPlayerDataProvider(PlayerDataProvider DataProvider)
{
	if (CurrentPlayerData == None)
	{
		RegisterPlayerDataStores();
	}
	if (CurrentPlayerData != None)
	{
		if (DataProvider != None)
		{
			CurrentPlayerData.SetPlayerDataProvider(DataProvider);
		}
	}
}

final function SetRumbleScale(float ScaleBy)
{
	if (ForceFeedbackManager != None)
	{
		ForceFeedbackManager.ScaleAllWaveformsBy = ScaleBy;
	}
}

final function float GetRumbleScale()
{
	local float retval;

	retval = 1.0;
	if (ForceFeedbackManager != None)
	{
		retval = ForceFeedbackManager.ScaleAllWaveformsBy;
	}
	return retval;
}

native simulated function bool IsControllerTiltActive();

native simulated function SetControllerTiltDesiredIfAvailable(bool bActive);

native simulated function SetControllerTiltActive(bool bActive);

native simulated function SetOnlyUseControllerTiltInput(bool bActive);

native simulated function SetUseTiltForwardAndBack(bool bActive);

native simulated function bool IsKeyboardAvailable();

native simulated function bool IsMouseAvailable();

reliable client function ClientGotoState(name NewState, optional name NewLabel)
{
	if (((NewLabel == 'Begin') || (NewLabel == 'None')) && (!IsInState(NewState)))
	{
		GotoState(NewState);
	}
	else
	{
		GotoState(NewState, NewLabel);
	}
}

reliable server function AskForPawn()
{
	if (GamePlayEndedState())
	{
		ClientGotoState(GetStateName(), 'Begin');
	}
	else if (Pawn != None)
	{
		GivePawn(Pawn);
	}
	else
	{
		bFrozen = false;
		ServerRestartPlayer();
	}
}

reliable client function GivePawn(Pawn NewPawn)
{
	if (NewPawn == None)
	{
		return;
	}
	Pawn = NewPawn;
	NewPawn.Controller = self;
	ClientRestart(Pawn);
}

event Possess(Pawn aPawn, bool bVehicleTransition)
{
	local Actor A;
	local int I;
	local SeqEvent_Touch TouchEvent;

	if (!PlayerReplicationInfo.bOnlySpectator)
	{
		if (aPawn.Controller != None)
		{
			aPawn.Controller.UnPossess();
		}
		aPawn.PossessedBy(self, bVehicleTransition);
		Pawn = aPawn;
		Pawn.bStasis = false;
		ResetTimeMargin();
		UpdateSex();
		Restart(bVehicleTransition);
		foreach Pawn.TouchingActors(class'Actor', A)
		{
			I = 0;
			while (I < A.GeneratedEvents.Length)
			{
				TouchEvent = SeqEvent_Touch(A.GeneratedEvents[I]);
				if ((TouchEvent != None) && TouchEvent.bPlayerOnly)
				{
					TouchEvent.CheckTouchActivate(A, Pawn);
				}
				I++;
			}
		}
	}
}

function AcknowledgePossession(Pawn P)
{
	if (LocalPlayer(Player) != None)
	{
		AcknowledgedPawn = P;
		if (P != None)
		{
			P.SetBaseEyeheight();
			P.EyeHeight = P.BaseEyeHeight;
		}
		ServerAcknowledgePossession(P);
	}
}

reliable server function ServerAcknowledgePossession(Pawn P)
{
	ResetTimeMargin();
	AcknowledgedPawn = P;
}

event UnPossess()
{
	if (Pawn != None)
	{
		SetLocation(Pawn.Location);
		Pawn.RemoteRole = ROLE_SimulatedProxy;
		Pawn.UnPossessed();
		CleanOutSavedMoves();
		if (GetViewTarget() == Pawn)
		{
			SetViewTarget(self);
		}
	}
	Pawn = None;
}

function PawnDied(Pawn P)
{
	if (P != Pawn)
	{
		return;
	}
	if (Pawn != None)
	{
		Pawn.RemoteRole = ROLE_SimulatedProxy;
	}
	Super.PawnDied(P);
}

reliable client function ClientSetHUD(class<HUD> newHUDType, class<ScoreBoard> newScoringType)
{
	if (myHUD != None)
	{
		myHUD.Destroy();
	}
	if (newHUDType == None)
	{
		myHUD = None;
	}
	else
	{
		myHUD = Spawn(newHUDType, self);
		if (myHUD != None)
		{
			myHUD.SpawnScoreBoard(newScoringType);
		}
	}
}

function HandlePickup(Inventory Inv)
{
	ReceiveLocalizedMessage(Inv.MessageClass, , , , Inv.Class);
}

function CleanupPRI()
{
	WorldInfo.Game.AddInactivePRI(PlayerReplicationInfo, self);
	PlayerReplicationInfo = None;
}

reliable client event ReceiveLocalizedMessage(
	class<LocalMessage> Message,
	optional int Switch,
	optional PlayerReplicationInfo RelatedPRI_1,
	optional PlayerReplicationInfo RelatedPRI_2,
	optional Object OptionalObject
)
{
	if ((WorldInfo.NetMode == NM_DedicatedServer) || (WorldInfo.GRI == None))
	{
		return;
	}
	Message.static.ClientReceive(self, Switch, RelatedPRI_1, RelatedPRI_2, OptionalObject);
}

unreliable client event ClientPlaySound(SoundCue ASound)
{
	ClientHearSound(ASound, self, Location, false, false);
}

native final simulated function HearSoundFinished(AudioComponent AC);

native function AudioComponent GetPooledAudioComponent(
	SoundCue ASound,
	Actor SourceActor,
	bool bStopWhenOwnerDestroyed,
	optional bool bUseLocation,
	optional Vector SourceLocation
);

unreliable client event ClientHearSound(
	SoundCue ASound,
	Actor SourceActor,
	Vector SourceLocation,
	bool bStopWhenOwnerDestroyed,
	optional bool bIsOccluded
)
{
	local AudioComponent AC;

	if (SourceActor == None)
	{
		AC = GetPooledAudioComponent(ASound, SourceActor, bStopWhenOwnerDestroyed, true, SourceLocation);
		if (AC == None)
		{
			return;
		}
		AC.bUseOwnerLocation = false;
		AC.Location = SourceLocation;
	}
	else if ((SourceActor == GetViewTarget()) || (SourceActor == self))
	{
		AC = GetPooledAudioComponent(ASound, None, bStopWhenOwnerDestroyed);
		if (AC == None)
		{
			return;
		}
		AC.bAllowSpatialization = false;
	}
	else
	{
		AC = GetPooledAudioComponent(ASound, SourceActor, bStopWhenOwnerDestroyed);
		if (AC == None)
		{
			return;
		}
		if ((!IsZero(SourceLocation)) && (SourceLocation != SourceActor.Location))
		{
			AC.bUseOwnerLocation = false;
			AC.Location = SourceLocation;
		}
	}
	if (bIsOccluded)
	{
		AC.VolumeMultiplier *= 0.5;
	}
	AC.Play();
}

reliable client event Kismet_ClientPlaySound(
	SoundCue ASound,
	Actor SourceActor,
	float VolumeMultiplier,
	float PitchMultiplier,
	float FadeInTime,
	bool bSuppressSubtitles,
	bool bSuppressSpatialization
)
{
	local AudioComponent AC;

	if (SourceActor != None)
	{
		if (ASound.FaceFXAnimName == "" || !SourceActor.PlayActorFaceFXAnim(ASound.FaceFXAnimSetRef, ASound.FaceFXGroupName, ASound.FaceFXAnimName))
		{
			AC = SourceActor.CreateAudioComponent(ASound, false, true);
			if (AC != None)
			{
				AC.VolumeMultiplier = VolumeMultiplier;
				AC.PitchMultiplier = PitchMultiplier;
				AC.bAutoDestroy = true;
				AC.SubtitlePriority = 10000.0;
				AC.bSuppressSubtitles = bSuppressSubtitles;
				AC.FadeIn(FadeInTime, 1.0);
				if (bSuppressSpatialization)
				{
					AC.bAllowSpatialization = false;
				}
			}
		}
	}
}

reliable client event Kismet_ClientStopSound(SoundCue ASound, Actor SourceActor, float FadeOutTime)
{
	local AudioComponent AC;
	local AudioComponent CheckAC;

	if (SourceActor == None)
	{
		SourceActor = WorldInfo;
	}
	foreach SourceActor.AllOwnedComponents(class'AudioComponent', CheckAC)
	{
		if (CheckAC.SoundCue == ASound)
		{
			AC = CheckAC;
			break;
		}
	}
	if (AC != None)
	{
		AC.FadeOut(FadeOutTime, 0.0);
	}
}

reliable client function ClientPlayActorFaceFXAnim(Actor SourceActor, FaceFXAnimSet AnimSet, string GroupName, string SeqName)
{
	if (SourceActor != None)
	{
		SourceActor.PlayActorFaceFXAnim(AnimSet, GroupName, SeqName);
	}
}

reliable client event ClientMessage(coerce string S, optional name Type, optional float MsgLifeTime)
{
	if ((WorldInfo.NetMode == NM_DedicatedServer) || (WorldInfo.GRI == None))
	{
		return;
	}
	if (Type == 'None')
	{
		Type = 'Event';
	}
	TeamMessage(PlayerReplicationInfo, S, Type, MsgLifeTime);
}

reliable client event TeamMessage(PlayerReplicationInfo PRI, coerce string S, name Type, optional float MsgLifeTime)
{
	local bool bIsUserCreated;

	if (myHUD != None)
	{
		myHUD.Message(PRI, S, Type, MsgLifeTime);
	}
	if (((Type == 'Say') || (Type == 'TeamSay')) && (PRI != None))
	{
		S = ((PRI.PlayerName $ ": ") $ S);
		bIsUserCreated = true;
	}
	if (Player != None)
	{
		if ((!bIsUserCreated) || (bIsUserCreated && CanViewUserCreatedContent()))
		{
			LocalPlayer(Player).ViewportClient.ViewportConsole.OutputText(S);
		}
	}
}

function PlayBeepSound();

event ClearOnlineDelegates()
{
	local LocalPlayer LP;

	LP = LocalPlayer(Player);
	if ((Role < ROLE_Authority) || (LP != None))
	{
		if (OnlineSub != None)
		{
			if (OnlineSub.SystemInterface != None)
			{
				OnlineSub.SystemInterface.ClearExternalUIChangeDelegate(OnExternalUIChanged);
				OnlineSub.SystemInterface.ClearControllerChangeDelegate(OnControllerChanged);
			}
			if ((OnlineSub.GameInterface != None) && (LP != None))
			{
				OnlineSub.GameInterface.ClearGameInviteAcceptedDelegate(byte(LP.ControllerId), OnGameInviteAccepted);
			}
		}
	}
}

event Destroyed()
{
	local Vehicle DrivenVehicle;
	local Pawn Driver;

	ClientPlayForceFeedbackWaveform(None);
	if ((Role < ROLE_Authority) || (LocalPlayer(Player) != None))
	{
		ClearOnlineDelegates();
	}
	if (Pawn != None)
	{
		DrivenVehicle = Vehicle(Pawn);
		if (DrivenVehicle != None)
		{
			Driver = DrivenVehicle.Driver;
			DrivenVehicle.DriverLeave(true);
			if (Driver != None)
			{
				Driver.Health = 0;
				Driver.Died(self, class'DmgType_Suicided', Driver.Location);
			}
		}
		else
		{
			Pawn.Health = 0;
			Pawn.Died(self, class'DmgType_Suicided', Pawn.Location);
		}
	}
	if (myHUD != None)
	{
		myHUD.Destroy();
	}
	if (PlayerCamera != None)
	{
		PlayerCamera.Destroy();
		PlayerCamera = None;
	}
	UnregisterPlayerDataStores();
	Super.Destroyed();
}

function FixFOV()
{
	FOVAngle = default.DefaultFOV;
	DesiredFOV = default.DefaultFOV;
	DefaultFOV = default.DefaultFOV;
}

function SetFOV(float NewFOV)
{
	DesiredFOV = NewFOV;
	FOVAngle = NewFOV;
}

function ResetFOV()
{
	DesiredFOV = DefaultFOV;
	FOVAngle = DefaultFOV;
}

exec function FOV(float F)
{
	if (PlayerCamera != None)
	{
		PlayerCamera.SetFOV(F);
		return;
	}
	if (((F >= 80.0) || (WorldInfo.NetMode == NM_Standalone)) || PlayerReplicationInfo.bOnlySpectator)
	{
		DefaultFOV = FClamp(F, 80.0, 100.0);
		DesiredFOV = DefaultFOV;
	}
}

exec function Mutate(string MutateString)
{
	ServerMutate(MutateString);
}

reliable server function ServerMutate(string MutateString)
{
	if (WorldInfo.NetMode == NM_Client)
	{
		return;
	}
	WorldInfo.Game.Mutate(MutateString, self);
}

function bool AllowTextMessage(string msg)
{
	local int I;

	if ((WorldInfo.NetMode == NM_Standalone) || PlayerReplicationInfo.bAdmin)
	{
		return true;
	}
	if ((WorldInfo.Pauser == None) && ((WorldInfo.TimeSeconds - LastBroadcastTime) < 2.0))
	{
		return false;
	}
	if ((WorldInfo.TimeSeconds - LastBroadcastTime) < 5.0)
	{
		msg = Left(msg, Clamp((Len(msg) - 4), 8, 64));
		I = 0;
		while (I < 4)
		{
			if (LastBroadcastString[I] ~= msg)
			{
				return false;
			}
			I++;
		}
	}
	I = 3;
	while (I > 0)
	{
		LastBroadcastString[I] = LastBroadcastString[(I - 1)];
		I--;
	}
	LastBroadcastTime = WorldInfo.TimeSeconds;
	return true;
}

exec function Say(string msg)
{
	msg = Left(msg, 128);
	if (AllowTextMessage(msg))
	{
		ServerSay(msg);
	}
}

unreliable server function ServerSay(string msg)
{
	local PlayerController PC;

	if (PlayerReplicationInfo.bAdmin && (Left(msg, 1) == "#"))
	{
		msg = Right(msg, (Len(msg) - 1));
		foreach WorldInfo.AllControllers(class'PlayerController', PC)
		{
			PC.ClearProgressMessages();
			PC.SetProgressTime(6.0);
			PC.SetProgressMessage(2, msg);
		}
		return;
	}
	WorldInfo.Game.Broadcast(self, msg, 'Say');
}

exec function TeamSay(string msg)
{
	msg = Left(msg, 128);
	if (AllowTextMessage(msg))
	{
		ServerTeamSay(msg);
	}
}

unreliable server function ServerTeamSay(string msg)
{
	LastActiveTime = WorldInfo.TimeSeconds;
	if (!WorldInfo.GRI.GameClass.default.bTeamGame)
	{
		Say(msg);
		return;
	}
	WorldInfo.Game.BroadcastTeam(self, WorldInfo.Game.ParseMessageString(self, msg), 'TeamSay');
}

event PreClientTravel();

exec function Camera(name NewMode)
{
	ServerCamera(NewMode);
}

reliable server function ServerCamera(name NewMode)
{
	if (NewMode == '1st')
	{
		NewMode = 'FirstPerson';
	}
	else if (NewMode == '3rd')
	{
		NewMode = 'ThirdPerson';
	}
	SetCameraMode(NewMode);
}

reliable client function ClientSetCameraMode(name NewCamMode)
{
	if (PlayerCamera != None)
	{
		PlayerCamera.CameraStyle = NewCamMode;
	}
}

function SetCameraMode(name NewCamMode)
{
	if (PlayerCamera != None)
	{
		PlayerCamera.CameraStyle = NewCamMode;
		if (WorldInfo.NetMode == NM_DedicatedServer)
		{
			ClientSetCameraMode(NewCamMode);
		}
	}
}

event ResetCameraMode()
{
	if (Pawn != None)
	{
		SetCameraMode(Pawn.GetDefaultCameraMode(self));
	}
	else
	{
		SetCameraMode('FirstPerson');
	}
}

function bool UsingFirstPersonCamera()
{
	return ((PlayerCamera == None) || (PlayerCamera.CameraStyle == 'FirstPerson')) && (LocalPlayer(Player) != None);
}

function ClientVoiceMessage(
	PlayerReplicationInfo Sender,
	PlayerReplicationInfo Recipient,
	name MessageType,
	byte messageID
);

function ForceDeathUpdate()
{
	LastUpdateTime = (WorldInfo.TimeSeconds - 10.0);
}

unreliable server function DualServerMove(
	float TimeStamp0,
	Vector InAccel0,
	byte PendingFlags,
	int View0,
	float TimeStamp,
	Vector InAccel,
	Vector ClientLoc,
	byte NewFlags,
	byte ClientRoll,
	int View
)
{
	ServerMove(TimeStamp0, InAccel0, vect(1.0, 2.0, 3.0), PendingFlags, ClientRoll, View0);
	ServerMove(TimeStamp, InAccel, ClientLoc, NewFlags, ClientRoll, View);
}

unreliable server function OldServerMove(float OldTimeStamp, byte OldAccelX, byte OldAccelY, byte OldAccelZ, byte OldMoveFlags)
{
	local Vector Accel;

	if (AcknowledgedPawn != Pawn)
	{
		return;
	}
	if (CurrentTimeStamp < (OldTimeStamp - 0.001))
	{
		Accel.X = float(OldAccelX);
		if (Accel.X > 127.0)
		{
			Accel.X = (-1.0 * (Accel.X - 128.0));
		}
		Accel.Y = float(OldAccelY);
		if (Accel.Y > 127.0)
		{
			Accel.Y = (-1.0 * (Accel.Y - 128.0));
		}
		Accel.Z = float(OldAccelZ);
		if (Accel.Z > 127.0)
		{
			Accel.Z = (-1.0 * (Accel.Z - 128.0));
		}
		Accel *= 20.0;
		OldTimeStamp = FMin(OldTimeStamp, (CurrentTimeStamp + MaxResponseTime));
		MoveAutonomous((OldTimeStamp - CurrentTimeStamp), OldMoveFlags, Accel, rot(0, 0, 0));
		CurrentTimeStamp = OldTimeStamp;
	}
}

unreliable server function ServerMove(float TimeStamp, Vector InAccel, Vector ClientLoc, byte MoveFlags, byte ClientRoll, int View)
{
	local float DeltaTime;
	local float clientErr;
	local Rotator DeltaRot;
	local Rotator Rot;
	local Rotator ViewRot;
	local Vector Accel;
	local Vector LocDiff;
	local int maxPitch;
	local int ViewPitch;
	local int ViewYaw;

	if (CurrentTimeStamp >= TimeStamp)
	{
		return;
	}
	if (AcknowledgedPawn != Pawn)
	{
		InAccel = vect(0.0, 0.0, 0.0);
		GivePawn(Pawn);
	}
	ViewPitch = (View & 65535);
	ViewYaw = (View >> 16);
	Accel = (InAccel * 0.1);
	DeltaTime = FMin(MaxResponseTime, (TimeStamp - CurrentTimeStamp));
	if (Pawn == None)
	{
		bWasSpeedHack = false;
		ResetTimeMargin();
	}
	else if (!CheckSpeedHack(DeltaTime))
	{
		if (!bWasSpeedHack)
		{
			if ((WorldInfo.TimeSeconds - LastSpeedHackLog) > 20.0)
			{
				LastSpeedHackLog = WorldInfo.TimeSeconds;
			}
			ClientMessage("Speed Hack Detected!", 'CriticalEvent');
		}
		else
		{
			bWasSpeedHack = true;
		}
		DeltaTime = 0.0;
		Pawn.Velocity = vect(0.0, 0.0, 0.0);
	}
	else
	{
		DeltaTime *= Pawn.CustomTimeDilation;
		bWasSpeedHack = false;
	}
	CurrentTimeStamp = TimeStamp;
	ServerTimeStamp = WorldInfo.TimeSeconds;
	ViewRot.Pitch = ViewPitch;
	ViewRot.Yaw = ViewYaw;
	ViewRot.Roll = 0;
	if (InAccel != vect(0.0, 0.0, 0.0))
	{
		LastActiveTime = WorldInfo.TimeSeconds;
	}
	SetRotation(ViewRot);
	if (AcknowledgedPawn != Pawn)
	{
		return;
	}
	if (Pawn != None)
	{
		Rot.Roll = (256 * int(ClientRoll));
		Rot.Yaw = ViewYaw;
		if ((Pawn.Physics == PHYS_Swimming) || (Pawn.Physics == PHYS_Flying))
		{
			maxPitch = 2;
		}
		else
		{
			maxPitch = 0;
		}
		if ((ViewPitch > (maxPitch * Pawn.MaxPitchLimit)) && (ViewPitch < (65536 - (maxPitch * Pawn.MaxPitchLimit))))
		{
			if (ViewPitch < 32768)
			{
				Rot.Pitch = (maxPitch * Pawn.MaxPitchLimit);
			}
			else
			{
				Rot.Pitch = (65536 - (maxPitch * Pawn.MaxPitchLimit));
			}
		}
		else
		{
			Rot.Pitch = ViewPitch;
		}
		DeltaRot = (Rotation - Rot);
		Pawn.FaceRotation(Rot, DeltaTime);
	}
	if ((WorldInfo.Pauser == None) && (DeltaTime > 0.0))
	{
		MoveAutonomous(DeltaTime, MoveFlags, Accel, DeltaRot);
	}
	if (ClientLoc == vect(1.0, 2.0, 3.0))
	{
		return;
	}
	else if ((WorldInfo.TimeSeconds - LastUpdateTime) < (180.0 / float(Player.CurrentNetSpeed)))
	{
		return;
	}
	if (Pawn == None)
	{
		LocDiff = (Location - ClientLoc);
	}
	else if (Pawn.bForceRMVelocity)
	{
		LocDiff = vect(0.0, 0.0, 0.0);
	}
	else
	{
		LocDiff = (Pawn.Location - ClientLoc);
	}
	clientErr = (LocDiff dot LocDiff);
	if (clientErr > 3.0)
	{
		if (Pawn == None)
		{
			PendingAdjustment.newPhysics = Physics;
			PendingAdjustment.NewLoc = Location;
			PendingAdjustment.NewVel = Velocity;
		}
		else
		{
			PendingAdjustment.newPhysics = Pawn.Physics;
			PendingAdjustment.NewVel = Pawn.Velocity;
			PendingAdjustment.NewBase = Pawn.Base;
			if ((InterpActor(Pawn.Base) != None) || (Vehicle(Pawn.Base) != None))
			{
				PendingAdjustment.NewLoc = (Pawn.Location - Pawn.Base.Location);
			}
			else
			{
				PendingAdjustment.NewLoc = Pawn.Location;
			}
			PendingAdjustment.NewFloor = Pawn.Floor;
		}
		LastUpdateTime = WorldInfo.TimeSeconds;
		PendingAdjustment.TimeStamp = TimeStamp;
		PendingAdjustment.bAckGoodMove = 0;
	}
	else
	{
		PendingAdjustment.TimeStamp = TimeStamp;
		PendingAdjustment.bAckGoodMove = 1;
	}
}

event SendClientAdjustment()
{
	if (AcknowledgedPawn != Pawn)
	{
		PendingAdjustment.TimeStamp = 0.0;
		return;
	}
	if (int(PendingAdjustment.bAckGoodMove) == 1)
	{
		ClientAckGoodMove(PendingAdjustment.TimeStamp);
	}
	else if ((Pawn == None) || (Pawn.Physics != PHYS_Spider))
	{
		if (PendingAdjustment.NewVel == vect(0.0, 0.0, 0.0))
		{
			if (((GetStateName() == 'PlayerWalking') && (Pawn != None)) && (Pawn.Physics == PHYS_Walking))
			{
				VeryShortClientAdjustPosition(PendingAdjustment.TimeStamp, PendingAdjustment.NewLoc.X, PendingAdjustment.NewLoc.Y, PendingAdjustment.NewLoc.Z, PendingAdjustment.NewBase);
			}
			else
			{
				ShortClientAdjustPosition(PendingAdjustment.TimeStamp, GetStateName(), PendingAdjustment.newPhysics, PendingAdjustment.NewLoc.X, PendingAdjustment.NewLoc.Y, PendingAdjustment.NewLoc.Z, PendingAdjustment.NewBase);
			}
		}
		else
		{
			ClientAdjustPosition(PendingAdjustment.TimeStamp, GetStateName(), PendingAdjustment.newPhysics, PendingAdjustment.NewLoc.X, PendingAdjustment.NewLoc.Y, PendingAdjustment.NewLoc.Z, PendingAdjustment.NewVel.X, PendingAdjustment.NewVel.Y, PendingAdjustment.NewVel.Z, PendingAdjustment.NewBase);
		}
	}
	else
	{
		LongClientAdjustPosition(PendingAdjustment.TimeStamp, GetStateName(), PendingAdjustment.newPhysics, PendingAdjustment.NewLoc.X, PendingAdjustment.NewLoc.Y, PendingAdjustment.NewLoc.Z, PendingAdjustment.NewVel.X, PendingAdjustment.NewVel.Y, PendingAdjustment.NewVel.Z, PendingAdjustment.NewBase, PendingAdjustment.NewFloor.X, PendingAdjustment.NewFloor.Y, PendingAdjustment.NewFloor.Z);
	}
	PendingAdjustment.TimeStamp = 0.0;
	PendingAdjustment.bAckGoodMove = 0;
}

unreliable server function ServerDrive(float InForward, float InStrafe, float aUp, bool InJump, int View)
{
	local Rotator ViewRotation;

	ViewRotation.Pitch = (View & 65535);
	ViewRotation.Yaw = (View >> 16);
	ViewRotation.Roll = 0;
	SetRotation(ViewRotation);
	ProcessDrive(InForward, InStrafe, aUp, InJump);
}

function ProcessDrive(float InForward, float InStrafe, float InUp, bool InJump)
{
	ClientGotoState(GetStateName(), 'Begin');
}

function ProcessMove(float DeltaTime, Vector newAccel, EDoubleClickDir DoubleClickMove, Rotator DeltaRot)
{
	if ((Pawn != None) && (Pawn.Acceleration != newAccel))
	{
		Pawn.Acceleration = newAccel;
	}
}

function MoveAutonomous(float DeltaTime, byte CompressedFlags, Vector newAccel, Rotator DeltaRot)
{
	local EDoubleClickDir DoubleClickMove;

	if ((Pawn != None) && Pawn.bHardAttach)
	{
		return;
	}
	DoubleClickMove = SavedMoveClass.static.SetFlags(CompressedFlags, self);
	HandleWalking();
	ProcessMove(DeltaTime, newAccel, DoubleClickMove, DeltaRot);
	if (Pawn != None)
	{
		Pawn.AutonomousPhysics(DeltaTime);
	}
	else
	{
		AutonomousPhysics(DeltaTime);
	}
	bDoubleJump = false;
}

unreliable client function VeryShortClientAdjustPosition(
	float TimeStamp,
	float NewLocX,
	float NewLocY,
	float NewLocZ,
	Actor NewBase
)
{
	local Vector Floor;

	if (Pawn != None)
	{
		Floor = Pawn.Floor;
	}
	LongClientAdjustPosition(TimeStamp, 'PlayerWalking', 1, NewLocX, NewLocY, NewLocZ, 0.0, 0.0, 0.0, NewBase, Floor.X, Floor.Y, Floor.Z);
}

unreliable client function ShortClientAdjustPosition(
	float TimeStamp,
	name NewState,
	EPhysics newPhysics,
	float NewLocX,
	float NewLocY,
	float NewLocZ,
	Actor NewBase
)
{
	local Vector Floor;

	if (Pawn != None)
	{
		Floor = Pawn.Floor;
	}
	LongClientAdjustPosition(TimeStamp, NewState, newPhysics, NewLocX, NewLocY, NewLocZ, 0.0, 0.0, 0.0, NewBase, Floor.X, Floor.Y, Floor.Z);
}

reliable client function ClientCapBandwidth(int Cap)
{
	ClientCap = Cap;
	if ((Player != None) && (Player.CurrentNetSpeed > Cap))
	{
		SetNetSpeed(Cap);
	}
}

unreliable client function ClientAckGoodMove(float TimeStamp)
{
	UpdatePing(TimeStamp);
	CurrentTimeStamp = TimeStamp;
	ClearAckedMoves();
}

unreliable client function ClientAdjustPosition(
	float TimeStamp,
	name NewState,
	EPhysics newPhysics,
	float NewLocX,
	float NewLocY,
	float NewLocZ,
	float NewVelX,
	float NewVelY,
	float NewVelZ,
	Actor NewBase
)
{
	local Vector Floor;

	if (Pawn != None)
	{
		Floor = Pawn.Floor;
	}
	LongClientAdjustPosition(TimeStamp, NewState, newPhysics, NewLocX, NewLocY, NewLocZ, NewVelX, NewVelY, NewVelZ, NewBase, Floor.X, Floor.Y, Floor.Z);
}

reliable server function ServerSetNetSpeed(int NewSpeed)
{
	SetNetSpeed(NewSpeed);
}

final function UpdatePing(float TimeStamp)
{
	if (PlayerReplicationInfo != None)
	{
		PlayerReplicationInfo.UpdatePing(TimeStamp);
		if ((WorldInfo.TimeSeconds - LastPingUpdate) > 4.0)
		{
			if ((bDynamicNetSpeed && (OldPing > (DynamicPingThreshold * 0.001))) && (PlayerReplicationInfo.ExactPing > (DynamicPingThreshold * 0.001)))
			{
				if (WorldInfo.MoveRepSize < 64.0)
				{
					WorldInfo.MoveRepSize += 8.0;
				}
				else if (Player.CurrentNetSpeed >= 6000)
				{
					SetNetSpeed((Player.CurrentNetSpeed - 1000));
					ServerSetNetSpeed(Player.CurrentNetSpeed);
				}
				OldPing = 0.0;
			}
			else
			{
				OldPing = PlayerReplicationInfo.ExactPing;
			}
			LastPingUpdate = WorldInfo.TimeSeconds;
			ServerUpdatePing(int((1000.0 * PlayerReplicationInfo.ExactPing)));
		}
	}
}

unreliable client function LongClientAdjustPosition(
	float TimeStamp,
	name NewState,
	EPhysics newPhysics,
	float NewLocX,
	float NewLocY,
	float NewLocZ,
	float NewVelX,
	float NewVelY,
	float NewVelZ,
	Actor NewBase,
	float NewFloorX,
	float NewFloorY,
	float NewFloorZ
)
{
	local Vector NewLocation;
	local Vector NewVelocity;
	local Vector NewFloor;
	local Actor MoveActor;
	local SavedMove CurrentMove;
	local Actor TheViewTarget;

	UpdatePing(TimeStamp);
	if (Pawn != None)
	{
		if (Pawn.bTearOff)
		{
			return;
		}
		MoveActor = Pawn;
		TheViewTarget = GetViewTarget();
		if ((TheViewTarget != Pawn) && ((TheViewTarget == self) || ((Pawn(TheViewTarget) != None) && (Pawn(TheViewTarget).Health <= 0))))
		{
			ResetCameraMode();
			SetViewTarget(Pawn);
		}
	}
	else
	{
		MoveActor = self;
		if (GetStateName() != NewState)
		{
			if (NewState == 'RoundEnded')
			{
				GotoState(NewState);
			}
			else if (IsInState('Dead'))
			{
				if ((NewState != 'PlayerWalking') && (NewState != 'PlayerSwimming'))
				{
					GotoState(NewState);
				}
				return;
			}
			else if (NewState == 'Dead')
			{
				GotoState(NewState);
			}
		}
	}
	if (CurrentTimeStamp >= TimeStamp)
	{
		return;
	}
	CurrentTimeStamp = TimeStamp;
	NewLocation.X = NewLocX;
	NewLocation.Y = NewLocY;
	NewLocation.Z = NewLocZ;
	NewVelocity.X = NewVelX;
	NewVelocity.Y = NewVelY;
	NewVelocity.Z = NewVelZ;
	CurrentMove = SavedMoves;
	while (CurrentMove != None)
	{
		if (CurrentMove.TimeStamp <= CurrentTimeStamp)
		{
			SavedMoves = CurrentMove.NextMove;
			CurrentMove.NextMove = FreeMoves;
			FreeMoves = CurrentMove;
			if (CurrentMove.TimeStamp == CurrentTimeStamp)
			{
				LastAckedAccel = CurrentMove.Acceleration;
				FreeMoves.Clear();
				if (((InterpActor(NewBase) != None) || (Vehicle(NewBase) != None)) && (NewBase == CurrentMove.EndBase))
				{
					if (((GetStateName() == NewState) && IsInState('PlayerWalking')) && ((MoveActor.Physics == PHYS_Walking) || (MoveActor.Physics == PHYS_Falling)))
					{
						if (VSizeSq((CurrentMove.SavedRelativeLocation - NewLocation)) < 3.0)
						{
							CurrentMove = None;
							return;
						}
						else if ((((Vehicle(NewBase) != None) && (VSizeSq(Velocity) < 9.0)) && (VSizeSq(NewVelocity) < 9.0)) && (VSizeSq((CurrentMove.SavedRelativeLocation - NewLocation)) < 900.0))
						{
							CurrentMove = None;
							return;
						}
					}
				}
				else if (((((VSizeSq((CurrentMove.SavedLocation - NewLocation)) < 3.0) && (VSizeSq((CurrentMove.SavedVelocity - NewVelocity)) < 9.0)) && (GetStateName() == NewState)) && IsInState('PlayerWalking')) && ((MoveActor.Physics == PHYS_Walking) || (MoveActor.Physics == PHYS_Falling)))
				{
					CurrentMove = None;
					return;
				}
				CurrentMove = None;
			}
			else
			{
				FreeMoves.Clear();
				CurrentMove = SavedMoves;
			}
		}
		else
		{
			CurrentMove = None;
		}
	}
	if (MoveActor.bHardAttach)
	{
		if (MoveActor.Base == None)
		{
			if (NewBase != None)
			{
				MoveActor.SetBase(NewBase);
			}
			if (MoveActor.Base == None)
			{
				MoveActor.SetHardAttach(false);
			}
			else
			{
				return;
			}
		}
		else
		{
			return;
		}
	}
	NewFloor.X = NewFloorX;
	NewFloor.Y = NewFloorY;
	NewFloor.Z = NewFloorZ;
	if ((((Pawn != None) && (Pawn.Physics != PHYS_Falling)) && (Pawn.Mesh != None)) && (int(Pawn.Mesh.RootMotionMode) != 2))
	{
		return;
	}
	CurrentMove = SavedMoves;
	while (CurrentMove != None)
	{
		if (CurrentMove.bForceRMVelocity)
		{
			return;
		}
		CurrentMove = CurrentMove.NextMove;
	}
	if ((InterpActor(NewBase) != None) || (Vehicle(NewBase) != None))
	{
		NewLocation += NewBase.Location;
	}
	MoveActor.bCanTeleport = false;
	if ((((((!MoveActor.SetLocation(NewLocation)) && (Pawn(MoveActor) != None)) && (Pawn(MoveActor).CylinderComponent.CollisionHeight > Pawn(MoveActor).CrouchHeight)) && (!Pawn(MoveActor).bIsCrouched)) && (int(newPhysics) == 1)) && (MoveActor.Physics != PHYS_RigidBody))
	{
		MoveActor.SetPhysics(newPhysics);
		if (!MoveActor.SetLocation((NewLocation + (vect(0.0, 0.0, 1.0) * Pawn(MoveActor).MaxStepHeight))))
		{
			Pawn(MoveActor).ForceCrouch();
			MoveActor.SetLocation(NewLocation);
		}
		else
		{
			MoveActor.MoveSmooth((vect(0.0, 0.0, -1.0) * Pawn(MoveActor).MaxStepHeight));
		}
	}
	MoveActor.bCanTeleport = true;
	if ((MoveActor.Physics != PHYS_RigidBody) && (int(newPhysics) != 10))
	{
		MoveActor.SetPhysics(newPhysics);
	}
	if (MoveActor != self)
	{
		MoveActor.SetBase(NewBase, NewFloor);
	}
	MoveActor.Velocity = NewVelocity;
	UpdateStateFromAdjustment(NewState);
	bUpdatePosition = true;
}

function UpdateStateFromAdjustment(name NewState)
{
	if (GetStateName() != NewState)
	{
		GotoState(NewState);
	}
}

unreliable server function ServerUpdatePing(int NewPing)
{
	PlayerReplicationInfo.Ping = byte(Min(int((0.25 * float(NewPing))), 250));
}

function ClearAckedMoves()
{
	local SavedMove CurrentMove;

	CurrentMove = SavedMoves;
	while (CurrentMove != None)
	{
		if (CurrentMove.TimeStamp <= CurrentTimeStamp)
		{
			if (CurrentMove.TimeStamp == CurrentTimeStamp)
			{
				LastAckedAccel = CurrentMove.Acceleration;
			}
			SavedMoves = CurrentMove.NextMove;
			CurrentMove.NextMove = FreeMoves;
			FreeMoves = CurrentMove;
			FreeMoves.Clear();
			CurrentMove = SavedMoves;
		}
		else
		{
			break;
		}
	}
}

function ClientUpdatePosition()
{
	local SavedMove CurrentMove;
	local int realbRun;
	local int realbDuck;
	local bool bRealJump;
	local bool bRealPreciseDestination;

	bUpdatePosition = false;
	if ((Pawn != None) && (Pawn.Physics == PHYS_RigidBody))
	{
		return;
	}
	realbRun = int(bRun);
	realbDuck = int(bDuck);
	bRealJump = bPressedJump;
	bUpdating = true;
	bRealPreciseDestination = bPreciseDestination;
	ClearAckedMoves();
	CurrentMove = SavedMoves;
	while (CurrentMove != None)
	{
		if ((PendingMove == CurrentMove) && (Pawn != None))
		{
			PendingMove.SetInitialPosition(Pawn);
		}
		if (Pawn != None)
		{
			Pawn.bForceRMVelocity = CurrentMove.bForceRMVelocity;
		}
		MoveAutonomous(CurrentMove.Delta, CurrentMove.CompressedFlags(), CurrentMove.Acceleration, rot(0, 0, 0));
		if (Pawn != None)
		{
			Pawn.bForceRMVelocity = false;
			CurrentMove.SavedLocation = Pawn.Location;
			CurrentMove.SavedVelocity = Pawn.Velocity;
			CurrentMove.EndBase = Pawn.Base;
			if ((CurrentMove.EndBase != None) && (!CurrentMove.EndBase.bWorldGeometry))
			{
				CurrentMove.SavedRelativeLocation = (Pawn.Location - CurrentMove.EndBase.Location);
			}
		}
		CurrentMove = CurrentMove.NextMove;
	}
	bUpdating = false;
	bDuck = byte(realbDuck);
	bRun = byte(realbRun);
	bPressedJump = bRealJump;
	bPreciseDestination = bRealPreciseDestination;
}

final function SavedMove GetFreeMove()
{
	local SavedMove S;
	local SavedMove first;
	local int I;

	if (FreeMoves == None)
	{
		S = SavedMoves;
		while (S != None)
		{
			I++;
			if (I > 100)
			{
				first = SavedMoves;
				SavedMoves = SavedMoves.NextMove;
				first.Clear();
				first.NextMove = None;
				while (SavedMoves != None)
				{
					S = SavedMoves;
					SavedMoves = SavedMoves.NextMove;
					S.Clear();
					S.NextMove = FreeMoves;
					FreeMoves = S;
				}
				PendingMove = None;
				return first;
			}
			S = S.NextMove;
		}
		return new(self) SavedMoveClass;
	}
	else
	{
		S = FreeMoves;
		FreeMoves = FreeMoves.NextMove;
		S.NextMove = None;
		return S;
	}
}

function int CompressAccel(int C)
{
	if (C >= 0)
	{
		C = Min(C, 127);
	}
	else
	{
		C = (Min(int(Abs(float(C))), 127) + 128);
	}
	return C;
}

function ReplicateMove(float DeltaTime, Vector newAccel, EDoubleClickDir DoubleClickMove, Rotator DeltaRot)
{
	local SavedMove NewMove;
	local SavedMove OldMove;
	local SavedMove AlmostLastMove;
	local SavedMove LastMove;
	local byte ClientRoll;
	local float NetMoveDelta;

	if (Player == None)
	{
		return;
	}
	MaxResponseTime = (default.MaxResponseTime * WorldInfo.TimeDilation);
	DeltaTime = (((Pawn != None) ? Pawn.CustomTimeDilation : CustomTimeDilation) * FMin(DeltaTime, MaxResponseTime));
	if (SavedMoves != None)
	{
		LastMove = SavedMoves;
		AlmostLastMove = LastMove;
		OldMove = None;
		while (LastMove.NextMove != None)
		{
			if (((OldMove == None) && (Pawn != None)) && LastMove.IsImportantMove(LastAckedAccel))
			{
				OldMove = LastMove;
			}
			AlmostLastMove = LastMove;
			LastMove = LastMove.NextMove;
		}
	}
	NewMove = GetFreeMove();
	if (NewMove == None)
	{
		return;
	}
	NewMove.SetMoveFor(self, DeltaTime, newAccel, DoubleClickMove);
	bDoubleJump = false;
	ProcessMove(NewMove.Delta, NewMove.Acceleration, NewMove.DoubleClickMove, DeltaRot);
	if ((PendingMove != None) && PendingMove.CanCombineWith(NewMove, Pawn, MaxResponseTime))
	{
		Pawn.SetLocation(PendingMove.GetStartLocation());
		Pawn.Velocity = PendingMove.StartVelocity;
		if (PendingMove.StartBase != Pawn.Base)
		{
			Pawn.SetBase(PendingMove.StartBase);
		}
		Pawn.Floor = PendingMove.StartFloor;
		NewMove.Delta += PendingMove.Delta;
		NewMove.SetInitialPosition(Pawn);
		if (LastMove == PendingMove)
		{
			if (SavedMoves == PendingMove)
			{
				SavedMoves.NextMove = FreeMoves;
				FreeMoves = SavedMoves;
				SavedMoves = None;
			}
			else
			{
				PendingMove.NextMove = FreeMoves;
				FreeMoves = PendingMove;
				if (AlmostLastMove != None)
				{
					AlmostLastMove.NextMove = None;
					LastMove = AlmostLastMove;
				}
			}
			FreeMoves.Clear();
		}
		PendingMove = None;
	}
	if (Pawn != None)
	{
		Pawn.AutonomousPhysics(NewMove.Delta);
	}
	else
	{
		AutonomousPhysics(DeltaTime);
	}
	NewMove.PostUpdate(self);
	if (SavedMoves == None)
	{
		SavedMoves = NewMove;
	}
	else
	{
		LastMove.NextMove = NewMove;
	}
	if (PendingMove == None)
	{
		if (((Player.CurrentNetSpeed > 10000) && (WorldInfo.GRI != None)) && (WorldInfo.GRI.PRIArray.Length <= 10))
		{
			NetMoveDelta = 0.011;
		}
		else
		{
			NetMoveDelta = FMax(0.0222, ((2.0 * WorldInfo.MoveRepSize) / float(Player.CurrentNetSpeed)));
		}
		if (((WorldInfo.TimeSeconds - ClientUpdateTime) * WorldInfo.TimeDilation) < NetMoveDelta)
		{
			PendingMove = NewMove;
			return;
		}
	}
	ClientUpdateTime = WorldInfo.TimeSeconds;
	ClientRoll = byte(((Rotation.Roll >> 8) & 255));
	CallServerMove(NewMove, ((Pawn == None) ? Location : Pawn.Location), ClientRoll, (((Rotation.Yaw & 65535) << 16) + (Rotation.Pitch & 65535)), OldMove);
	PendingMove = None;
}

function CallServerMove(SavedMove NewMove, Vector ClientLoc, byte ClientRoll, int View, SavedMove OldMove)
{
	local Vector BuildAccel;
	local byte OldAccelX;
	local byte OldAccelY;
	local byte OldAccelZ;

	if (OldMove != None)
	{
		BuildAccel = ((0.05 * OldMove.Acceleration) + vect(0.5, 0.5, 0.5));
		OldAccelX = byte(CompressAccel(int(BuildAccel.X)));
		OldAccelY = byte(CompressAccel(int(BuildAccel.Y)));
		OldAccelZ = byte(CompressAccel(int(BuildAccel.Z)));
		OldServerMove(OldMove.TimeStamp, OldAccelX, OldAccelY, OldAccelZ, OldMove.CompressedFlags());
	}
	if (PendingMove != None)
	{
		DualServerMove(PendingMove.TimeStamp, (PendingMove.Acceleration * 10.0), PendingMove.CompressedFlags(), (((PendingMove.Rotation.Yaw & 65535) << 16) + (PendingMove.Rotation.Pitch & 65535)), NewMove.TimeStamp, (NewMove.Acceleration * 10.0), ClientLoc, NewMove.CompressedFlags(), ClientRoll, View);
	}
	else
	{
		ServerMove(NewMove.TimeStamp, (NewMove.Acceleration * 10.0), ClientLoc, NewMove.CompressedFlags(), ClientRoll, View);
	}
}

function HandleWalking()
{
	if (Pawn != None)
	{
		Pawn.SetWalking((int(bRun) != 0));
	}
}

reliable server function ServerRestartGame();

exec function Speech(name Type, int Index, string Callsign)
{
	ServerSpeech(Type, Index, Callsign);
}

reliable server function ServerSpeech(name Type, int Index, string Callsign);

exec function RestartLevel()
{
	if (WorldInfo.NetMode == NM_Standalone)
	{
		ClientTravel("?restart", 2);
	}
}

exec function LocalTravel(string URL)
{
	if (WorldInfo.NetMode == NM_Standalone)
	{
		ClientTravel(URL, 2);
	}
}

exec function QuickSave()
{
	if (((Pawn != None) && (Pawn.Health > 0)) && (WorldInfo.NetMode == NM_Standalone))
	{
		ClientMessage(QuickSaveString);
		ConsoleCommand("DEFER SAVEGAME QUICKSAVE.SAV");
	}
}

exec function QuickLoad()
{
	if (WorldInfo.NetMode == NM_Standalone)
	{
		ConsoleCommand("DEFER LOADGAME QUICKSAVE.SAV");
	}
}

delegate bool CanUnpause()
{
	local Object ControllerObject;

	ControllerObject = self;
	return WorldInfo.Pauser == ControllerObject;
}

function bool SetPause(bool bPause, optional delegate<CanUnpause> CanUnpauseDelegate)
{
	local bool bResult;

	if (WorldInfo.NetMode != NM_Client)
	{
		if (bPause == true)
		{
			bFire = 0;
			bResult = WorldInfo.Game.SetPause(self, CanUnpauseDelegate);
			if (bResult)
			{
				if (ForceFeedbackManager != None)
				{
					ForceFeedbackManager.PauseWaveform(true);
				}
			}
		}
		else
		{
			WorldInfo.Game.ClearPause();
			if ((ForceFeedbackManager != None) && (WorldInfo.Pauser == None))
			{
				ForceFeedbackManager.PauseWaveform(false);
			}
		}
	}
	return bResult;
}

exec function DebugPause()
{
	WorldInfo.Game.DebugPause();
}

final simulated function bool IsPaused()
{
	return WorldInfo.Pauser != None;
}

exec function Pause()
{
	ServerPause();
}

reliable server function ServerPause()
{
	if (!IsPaused())
	{
		SetPause(true);
	}
	else
	{
		SetPause(false);
	}
}

exec function ShowMenu()
{
	if (!IsPaused())
	{
		SetPause(true);
	}
}

event ConditionalPause(bool bDesiredPauseState)
{
	if (bDesiredPauseState != IsPaused())
	{
		SetPause(bDesiredPauseState);
	}
}

reliable server function ServerUTrace()
{
	if ((WorldInfo.NetMode != NM_Standalone) && ((PlayerReplicationInfo == None) || (!PlayerReplicationInfo.bAdmin)))
	{
		return;
	}
	UTrace();
}

exec function UTrace()
{
	ConsoleCommand("hidelog");
	if (Role != ROLE_Authority)
	{
		ServerUTrace();
	}
	SetUTracing((!IsUTracing()));
}

exec function ThrowWeapon()
{
	if ((Pawn == None) || (Pawn.Weapon == None))
	{
		return;
	}
	ServerThrowWeapon();
}

reliable server function ServerThrowWeapon()
{
	if (Pawn.CanThrowWeapon())
	{
		Pawn.ThrowActiveWeapon();
	}
}

exec function PrevWeapon()
{
	if (WorldInfo.Pauser != None)
	{
		return;
	}
	if (Pawn.Weapon == None)
	{
		SwitchToBestWeapon();
		return;
	}
	if (Pawn.InvManager != None)
	{
		Pawn.InvManager.PrevWeapon();
	}
}

exec function NextWeapon()
{
	if (WorldInfo.Pauser != None)
	{
		return;
	}
	if (Pawn.Weapon == None)
	{
		SwitchToBestWeapon();
		return;
	}
	if (Pawn.InvManager != None)
	{
		Pawn.InvManager.NextWeapon();
	}
}

exec function StartFire(optional byte FireModeNum)
{
	if (WorldInfo.Pauser == PlayerReplicationInfo)
	{
		SetPause(false);
		return;
	}
	if ((Pawn != None) && (!bCinematicMode))
	{
		Pawn.StartFire(FireModeNum);
	}
}

exec function StopFire(optional byte FireModeNum)
{
	if (Pawn != None)
	{
		Pawn.StopFire(FireModeNum);
	}
}

exec function StartAltFire(optional byte FireModeNum)
{
	StartFire(1);
}

exec function StopAltFire(optional byte FireModeNum)
{
	StopFire(1);
}

function GetTriggerUseList(
	float interactDistanceToCheck,
	float crosshairDist,
	float minDot,
	bool bUsuableOnly,
	out array<Trigger> out_useList
)
{
	local int Idx;
	local Vector cameraLoc;
	local Rotator cameraRot;
	local Trigger checkTrigger;
	local SeqEvent_Used UseSeq;

	if (Pawn != None)
	{
		GetPlayerViewPoint(cameraLoc, cameraRot);
		foreach Pawn.CollidingActors(class'Trigger', checkTrigger, interactDistanceToCheck)
		{
			Idx = 0;
			while (Idx < checkTrigger.GeneratedEvents.Length)
			{
				UseSeq = SeqEvent_Used(checkTrigger.GeneratedEvents[Idx]);
				if ((((UseSeq != None) && ((!bUsuableOnly) || checkTrigger.GeneratedEvents[Idx].CheckActivate(checkTrigger, Pawn, true))) && ((Normal((checkTrigger.Location - cameraLoc)) dot vector(cameraRot)) >= minDot)) && (((UseSeq.bAimToInteract && IsAimingAt(checkTrigger, 0.98)) && (VSize((Pawn.Location - checkTrigger.Location)) <= UseSeq.InteractDistance)) || ((!UseSeq.bAimToInteract) && (VSize((Pawn.Location - checkTrigger.Location)) <= UseSeq.InteractDistance))))
				{
					out_useList[out_useList.Length] = checkTrigger;
					Idx = checkTrigger.GeneratedEvents.Length;
				}
				Idx++;
			}
		}
	}
}

exec function Use()
{
	if (Role < ROLE_Authority)
	{
		PerformedUseAction();
	}
	ServerUse();
}

unreliable server function ServerUse()
{
	PerformedUseAction();
}

function bool PerformedUseAction()
{
	if (WorldInfo.Pauser == PlayerReplicationInfo)
	{
		if (Role == ROLE_Authority)
		{
			SetPause(false);
		}
		return true;
	}
	if ((Pawn == None) || (!Pawn.bCanUse))
	{
		return true;
	}
	if (Role < ROLE_Authority)
	{
		return false;
	}
	if (Vehicle(Pawn) != None)
	{
		return Vehicle(Pawn).DriverLeave(false);
	}
	if (FindVehicleToDrive())
	{
		return true;
	}
	return TriggerInteracted();
}

function bool FindVehicleToDrive()
{
	local Vehicle V;
	local Vehicle Best;
	local Vector ViewDir;
	local Vector PawnLoc2D;
	local Vector VLoc2D;
	local float NewDot;
	local float BestDot;

	if ((Vehicle(Pawn.Base) != None) && Vehicle(Pawn.Base).TryToDrive(Pawn))
	{
		return true;
	}
	PawnLoc2D = Pawn.Location;
	PawnLoc2D.Z = 0.0;
	ViewDir = vector(Pawn.Rotation);
	foreach Pawn.OverlappingActors(class'Vehicle', V, Pawn.VehicleCheckRadius)
	{
		VLoc2D = V.Location;
		VLoc2D.Z = 0.0;
		NewDot = (Normal((VLoc2D - PawnLoc2D)) dot ViewDir);
		if ((Best == None) || (NewDot > BestDot))
		{
			if (FastTrace(V.Location, Pawn.Location))
			{
				Best = V;
				BestDot = NewDot;
			}
		}
	}
	return (Best != None) && Best.TryToDrive(Pawn);
}

function bool TriggerInteracted()
{
	local Actor A;
	local int Idx;
	local float Weight;
	local bool bInserted;
	local Vector cameraLoc;
	local Rotator cameraRot;
	local array<Trigger> useList;
	local array<Actor> sortedList;
	local array<float> weightList;

	if (Pawn != None)
	{
		GetTriggerUseList(InteractDistance, 60.0, 0.0, true, useList);
		if (useList.Length > 0)
		{
			GetPlayerViewPoint(cameraLoc, cameraRot);
			while (useList.Length > 0)
			{
				A = useList[(useList.Length - 1)];
				useList.Length = (useList.Length - 1);
				Weight = (Normal((A.Location - cameraLoc)) dot vector(cameraRot));
				Weight += (1.0 - (VSize((A.Location - Pawn.Location)) / InteractDistance));
				bInserted = false;
				Idx = 0;
				while ((Idx < sortedList.Length) && (!bInserted))
				{
					if (weightList[Idx] < Weight)
					{
						sortedList.Insert(Idx, 1);
						weightList.Insert(Idx, 1);
						sortedList[Idx] = A;
						weightList[Idx] = Weight;
						bInserted = true;
					}
					Idx++;
				}
				if (!bInserted)
				{
					Idx = sortedList.Length;
					sortedList[Idx] = A;
					weightList[Idx] = Weight;
				}
			}
			Idx = 0;
			while (Idx < sortedList.Length)
			{
				if (sortedList[Idx].UsedBy(Pawn))
				{
					return true;
				}
				Idx++;
			}
		}
	}
	return false;
}

exec function Suicide()
{
	ServerSuicide();
}

reliable server function ServerSuicide()
{
	if ((Pawn != None) && (((WorldInfo.TimeSeconds - Pawn.LastStartTime) > 10.0) || (WorldInfo.NetMode == NM_Standalone)))
	{
		Pawn.Suicide();
	}
}

exec function SetName(coerce string S)
{
	local string NewName;
	local LocalPlayer LocPlayer;

	if (S != "")
	{
		LocPlayer = LocalPlayer(Player);
		if (((LocPlayer != None) && (OnlineSub.GameInterface != None)) && (OnlineSub.PlayerInterface != None))
		{
			if ((int(OnlineSub.PlayerInterface.GetLoginStatus(byte(LocPlayer.ControllerId))) == 2) && (OnlineSub.GameInterface.GetGameSettings() != None))
			{
				S = OnlineSub.PlayerInterface.GetPlayerNickname(byte(LocPlayer.ControllerId));
			}
		}
		NewName = S;
		ServerChangeName(NewName);
		UpdateURL("Name", NewName, true);
		SaveConfig();
	}
}

reliable server function ServerChangeName(coerce string S)
{
	if (S != "")
	{
		WorldInfo.Game.ChangeName(self, S, true);
	}
}

exec function SwitchTeam()
{
	if ((PlayerReplicationInfo.Team == None) || (PlayerReplicationInfo.Team.TeamIndex == 1))
	{
		ServerChangeTeam(0);
	}
	else
	{
		ServerChangeTeam(1);
	}
}

exec function ChangeTeam(optional string TeamName)
{
	local int N;

	if (TeamName ~= "blue")
	{
		N = 1;
	}
	else if ((((TeamName ~= "red") || (PlayerReplicationInfo == None)) || (PlayerReplicationInfo.Team == None)) || (PlayerReplicationInfo.Team.TeamIndex > 1))
	{
		N = 0;
	}
	else
	{
		N = (1 - PlayerReplicationInfo.Team.TeamIndex);
	}
	ServerChangeTeam(N);
}

reliable server function ServerChangeTeam(int N)
{
	local TeamInfo OldTeam;

	OldTeam = PlayerReplicationInfo.Team;
	WorldInfo.Game.ChangeTeam(self, N, true);
	if (WorldInfo.Game.bTeamGame && (PlayerReplicationInfo.Team != OldTeam))
	{
		if (Pawn != None)
		{
			Pawn.PlayerChangedTeam();
		}
	}
}

exec function SwitchLevel(string URL)
{
	if ((WorldInfo.NetMode == NM_Standalone) || (WorldInfo.NetMode == NM_ListenServer))
	{
		WorldInfo.ServerTravel(URL);
	}
}

exec function ClearProgressMessages()
{
	ClientClearProgressMessages();
}

reliable client function ClientClearProgressMessages()
{
	local int I;

	I = 0;
	while (I < 2)
	{
		ProgressMessage[I] = "";
		I++;
	}
}

exec event SetProgressMessage(EProgressMessageType MessageType, string Message, optional string Title)
{
	ClientSetProgressMessage(MessageType, Message, Title);
}

reliable client function ClientSetProgressMessage(EProgressMessageType MessageType, string Message, optional string Title)
{
	if (int(MessageType) == 0)
	{
		ClientClearProgressMessages();
	}
	else if (int(MessageType) == 5)
	{
		NotifyConnectionError(Message, Title);
	}
	else if (Title != "")
	{
		ProgressMessage[0] = Title;
		ProgressMessage[1] = Message;
	}
	else
	{
		ProgressMessage[1] = "";
		ProgressMessage[0] = Message;
	}
}

exec event SetProgressTime(float T)
{
	ClientSetProgressTime(T);
}

reliable client function ClientSetProgressTime(float T)
{
	ProgressTimeOut = (T + WorldInfo.TimeSeconds);
}

function Restart(bool bVehicleTransition)
{
	Super.Restart(bVehicleTransition);
	ServerTimeStamp = 0.0;
	ResetTimeMargin();
	EnterStartState();
	ClientRestart(Pawn);
	SetViewTarget(Pawn);
	ResetCameraMode();
}

reliable server native final event ServerNotifyLoadedWorld(name WorldPackageName);

event NotifyLoadedWorld(name WorldPackageName, bool bFinalDest)
{
	local PlayerStart P;
	local Rotator SpawnRotation;

	SetViewTarget(self);
	foreach WorldInfo.AllNavigationPoints(class'PlayerStart', P)
	{
		SetLocation(P.Location);
		SpawnRotation.Yaw = P.Rotation.Yaw;
		SetRotation(SpawnRotation);
		break;
	}
}

native final function bool HasClientLoadedCurrentWorld();

function EnterStartState()
{
	local name NewState;

	if (Pawn.PhysicsVolume.bWaterVolume)
	{
		if (Pawn.HeadVolume.bWaterVolume)
		{
			Pawn.BreathTime = Pawn.UnderWaterTime;
		}
		NewState = Pawn.WaterMovementState;
	}
	else
	{
		NewState = Pawn.LandMovementState;
	}
	if (IsInState(NewState))
	{
		BeginState(NewState);
	}
	else
	{
		GotoState(NewState);
	}
}

reliable client function ClientRestart(Pawn NewPawn)
{
	ResetPlayerMovementInput();
	CleanOutSavedMoves();
	Pawn = NewPawn;
	if ((Pawn != None) && Pawn.bTearOff)
	{
		UnPossess();
		Pawn = None;
	}
	AcknowledgePossession(Pawn);
	if (Pawn == None)
	{
		GotoState('WaitingForPawn');
		return;
	}
	Pawn.ClientRestart();
	if (Role < ROLE_Authority)
	{
		SetViewTarget(Pawn);
		ResetCameraMode();
		EnterStartState();
	}
	CleanOutSavedMoves();
}

function GameHasEnded(optional Actor EndGameFocus, optional bool bIsWinner)
{
	SetViewTarget(EndGameFocus);
	GotoState('RoundEnded');
	ClientGameEnded(EndGameFocus, bIsWinner);
}

reliable client function ClientGameEnded(Actor EndGameFocus, bool bIsWinner)
{
	SetViewTarget(EndGameFocus);
	GotoState('RoundEnded');
}

function NotifyChangedWeapon(Weapon PreviousWeapon, Weapon NewWeapon);

event PlayerTick(float DeltaTime)
{
	if (!bShortConnectTimeOut)
	{
		bShortConnectTimeOut = true;
		ServerShortTimeout();
	}
	if (Pawn != AcknowledgedPawn)
	{
		if (Role < ROLE_Authority)
		{
			if ((AcknowledgedPawn != None) && (AcknowledgedPawn.Controller == self))
			{
				AcknowledgedPawn.Controller = None;
			}
		}
		AcknowledgePossession(Pawn);
	}
	PlayerInput.PlayerInput(DeltaTime);
	if (bUpdatePosition)
	{
		ClientUpdatePosition();
	}
	PlayerMove(DeltaTime);
	AdjustFOV(DeltaTime);
}

function PlayerMove(float DeltaTime);

function bool AimingHelp(bool bInstantHit)
{
	return (WorldInfo.NetMode == NM_Standalone) && bAimingHelp;
}

event CameraLookAtFinished(SeqAct_CameraLookAt Action);

function Rotator GetAdjustedAimFor(Weapon W, Vector StartFireLoc)
{
	local Vector FireDir;
	local Vector AimSpot;
	local Vector HitLocation;
	local Vector HitNormal;
	local Vector OldAim;
	local Vector AimOffset;
	local Actor BestTarget;
	local Actor HitActor;
	local float bestAim;
	local float bestDist;
	local bool bNoZAdjust;
	local bool bInstantHit;
	local Rotator BaseAimRot;
	local Rotator AimRot;

	bInstantHit = ((W == None) || W.bInstantHit);
	BaseAimRot = ((Pawn != None) ? Pawn.GetBaseAimRotation() : Rotation);
	FireDir = vector(BaseAimRot);
	HitActor = Trace(HitLocation, HitNormal, (StartFireLoc + (W.GetTraceRange() * FireDir)), StartFireLoc, true);
	if ((HitActor != None) && HitActor.bProjTarget)
	{
		BestTarget = HitActor;
		bNoZAdjust = true;
		OldAim = HitLocation;
		bestDist = VSize((BestTarget.Location - Pawn.Location));
	}
	else
	{
		bestAim = 0.9;
		if (AimingHelp(bInstantHit))
		{
			bestAim = AimHelpDot(bInstantHit);
		}
		else if (bInstantHit)
		{
			bestAim = 1.0;
		}
		BestTarget = PickTarget(class'Pawn', bestAim, bestDist, FireDir, StartFireLoc, W.WeaponRange);
		if (BestTarget == None)
		{
			return BaseAimRot;
		}
		OldAim = (StartFireLoc + (FireDir * bestDist));
	}
	ShotTarget = Pawn(BestTarget);
	if (!AimingHelp(bInstantHit))
	{
		return BaseAimRot;
	}
	FireDir = (BestTarget.Location - StartFireLoc);
	AimSpot = (StartFireLoc + (bestDist * Normal(FireDir)));
	AimOffset = (AimSpot - OldAim);
	if (ShotTarget != None)
	{
		if (bNoZAdjust)
		{
			AimSpot.Z = OldAim.Z;
		}
		else if (AimOffset.Z < 0.0)
		{
			AimSpot.Z = (ShotTarget.Location.Z + (0.4 * ShotTarget.CylinderComponent.CollisionHeight));
		}
		else
		{
			AimSpot.Z = (ShotTarget.Location.Z - (0.7 * ShotTarget.CylinderComponent.CollisionHeight));
		}
	}
	else
	{
		AimSpot.Z = OldAim.Z;
	}
	if (!bNoZAdjust)
	{
		AimRot = rotator((AimSpot - StartFireLoc));
		if (FOVAngle < (DefaultFOV - 8.0))
		{
			AimRot.Yaw = ((AimRot.Yaw + 200) - Rand(400));
		}
		else
		{
			AimRot.Yaw = ((AimRot.Yaw + 375) - Rand(750));
		}
		return AimRot;
	}
	return rotator((AimSpot - StartFireLoc));
}

function float AimHelpDot(bool bInstantHit)
{
	if (FOVAngle < (DefaultFOV - 8.0))
	{
		return 0.99;
	}
	if (bInstantHit)
	{
		return 0.97;
	}
	return 0.93;
}

event bool NotifyLanded(Vector HitNormal, Actor FloorActor)
{
	return bUpdating;
}

function AdjustFOV(float DeltaTime)
{
	if (FOVAngle != DesiredFOV)
	{
		if (FOVAngle > DesiredFOV)
		{
			FOVAngle = (FOVAngle - FMax(7.0, ((0.9 * DeltaTime) * (FOVAngle - DesiredFOV))));
		}
		else
		{
			FOVAngle = (FOVAngle - FMin(-7.0, ((0.9 * DeltaTime) * (FOVAngle - DesiredFOV))));
		}
		if (Abs((FOVAngle - DesiredFOV)) <= 10.0)
		{
			FOVAngle = DesiredFOV;
		}
	}
}

event float GetFOVAngle()
{
	return (PlayerCamera != None) ? PlayerCamera.GetFOVAngle() : FOVAngle;
}

native function bool IsLocalPlayerController();

native function SetViewTarget(Actor NewViewTarget, optional Camera.ViewTargetTransitionParams TransitionParams);

reliable client event ClientSetViewTarget(Actor A, optional Camera.ViewTargetTransitionParams TransitionParams)
{
	if (A == None)
	{
		ServerVerifyViewTarget();
	}
	SetViewTarget(A, TransitionParams);
}

native function Actor GetViewTarget();

reliable server function ServerVerifyViewTarget()
{
	local Actor TheViewTarget;

	TheViewTarget = GetViewTarget();
	if (TheViewTarget == self)
	{
		return;
	}
	ClientSetViewTarget(TheViewTarget);
}

event SpawnPlayerCamera()
{
	if ((CameraClass != None) && IsLocalPlayerController())
	{
		PlayerCamera = Spawn(CameraClass, self);
		if (PlayerCamera != None)
		{
			PlayerCamera.InitializeFor(self);
		}
	}
}

simulated event GetPlayerViewPoint(out Vector out_Location, out Rotator out_Rotation)
{
	local Actor TheViewTarget;

	if (PlayerCamera == None)
	{
		if (CameraClass != None)
		{
			PlayerCamera = Spawn(CameraClass, self);
			if (PlayerCamera != None)
			{
				PlayerCamera.InitializeFor(self);
			}
		}
	}
	if (PlayerCamera != None)
	{
		PlayerCamera.GetCameraViewPoint(out_Location, out_Rotation);
	}
	else
	{
		TheViewTarget = GetViewTarget();
		if (TheViewTarget != None)
		{
			out_Location = TheViewTarget.Location;
			out_Rotation = TheViewTarget.Rotation;
		}
		else
		{
			Super.GetPlayerViewPoint(out_Location, out_Rotation);
		}
	}
}

function ViewShake(float DeltaTime);

function UpdateRotation(float DeltaTime)
{
	local Rotator DeltaRot;
	local Rotator NewRotation;
	local Rotator ViewRotation;

	ViewRotation = Rotation;
	DesiredRotation = ViewRotation;
	DeltaRot.Yaw = int(PlayerInput.aTurn);
	DeltaRot.Pitch = int(PlayerInput.aLookUp);
	ProcessViewRotation(DeltaTime, ViewRotation, DeltaRot);
	SetRotation(ViewRotation);
	ViewShake(DeltaTime);
	NewRotation = ViewRotation;
	NewRotation.Roll = Rotation.Roll;
	if (Pawn != None)
	{
		Pawn.FaceRotation(NewRotation, DeltaTime);
	}
}

function ProcessViewRotation(float DeltaTime, out Rotator out_ViewRotation, Rotator DeltaRot)
{
	if (PlayerCamera != None)
	{
		PlayerCamera.ProcessViewRotation(DeltaTime, out_ViewRotation, DeltaRot);
	}
	if (Pawn != None)
	{
		Pawn.ProcessViewRotation(DeltaTime, out_ViewRotation, DeltaRot);
	}
	else
	{
		out_ViewRotation += DeltaRot;
		out_ViewRotation = LimitViewRotation(out_ViewRotation, -16384.0, 16383.0);
	}
}

event Rotator LimitViewRotation(Rotator ViewRotation, float ViewPitchMin, float ViewPitchMax)
{
	ViewRotation.Pitch = (ViewRotation.Pitch & 65535);
	if ((float(ViewRotation.Pitch) > ViewPitchMax) && (float(ViewRotation.Pitch) < (65535.0 + ViewPitchMin)))
	{
		if (ViewRotation.Pitch < 32768)
		{
			ViewRotation.Pitch = int(ViewPitchMax);
		}
		else
		{
			ViewRotation.Pitch = int((65535.0 + ViewPitchMin));
		}
	}
	return ViewRotation;
}

function ClearDoubleClick()
{
	if (PlayerInput != None)
	{
		PlayerInput.DoubleClickTimer = 0.0;
	}
}

function CheckJumpOrDuck()
{
	if (bPressedJump && (Pawn != None))
	{
		Pawn.DoJump(bUpdating);
	}
}

state PlayerWalking
{
	ignores Bump, SeePlayer, HearNoise;

	event NotifyPhysicsVolumeChange(PhysicsVolume NewVolume)
	{
		if (NewVolume.bWaterVolume && Pawn.bCollideWorld)
		{
			GotoState(Pawn.WaterMovementState);
		}
	}

	function ProcessMove(float DeltaTime, Vector newAccel, EDoubleClickDir DoubleClickMove, Rotator DeltaRot)
	{
		if (Pawn == None)
		{
			return;
		}
		if (Role == ROLE_Authority)
		{
			Pawn.SetRemoteViewPitch(Rotation.Pitch);
		}
		Pawn.Acceleration = newAccel;
		CheckJumpOrDuck();
	}

	function PlayerMove(float DeltaTime)
	{
		local Vector X;
		local Vector Y;
		local Vector Z;
		local Vector newAccel;
		local EDoubleClickDir DoubleClickMove;
		local Rotator OldRotation;
		local bool bSaveJump;

		if (Pawn == None)
		{
			GotoState('Dead');
		}
		else
		{
			GetAxes(Pawn.Rotation, X, Y, Z);
			newAccel = ((PlayerInput.aForward * X) + (PlayerInput.aStrafe * Y));
			newAccel.Z = 0.0;
			newAccel = (Pawn.AccelRate * Normal(newAccel));
			DoubleClickMove = PlayerInput.CheckForDoubleClickMove((DeltaTime / WorldInfo.TimeDilation));
			OldRotation = Rotation;
			UpdateRotation(DeltaTime);
			bDoubleJump = false;
			if (bPressedJump && Pawn.CannotJumpNow())
			{
				bSaveJump = true;
				bPressedJump = false;
			}
			else
			{
				bSaveJump = false;
			}
			if (Role < ROLE_Authority)
			{
				ReplicateMove(DeltaTime, newAccel, DoubleClickMove, (OldRotation - Rotation));
			}
			else
			{
				ProcessMove(DeltaTime, newAccel, DoubleClickMove, (OldRotation - Rotation));
			}
			bPressedJump = bSaveJump;
		}
	}

	event BeginState(name PreviousStateName)
	{
		DoubleClickDir = 0;
		bPressedJump = false;
		GroundPitch = 0;
		if (Pawn != None)
		{
			Pawn.ShouldCrouch(false);
			if ((Pawn.Physics != PHYS_Falling) && (Pawn.Physics != PHYS_RigidBody))
			{
				Pawn.SetPhysics(PHYS_Walking);
			}
		}
	}

	event EndState(name NextStateName)
	{
		GroundPitch = 0;
		if (Pawn != None)
		{
			Pawn.SetRemoteViewPitch(0);
			if (int(bDuck) == 0)
			{
				Pawn.ShouldCrouch(false);
			}
		}
	}

	Begin:
		stop;
}

state PlayerClimbing
{
	ignores Bump, SeePlayer, HearNoise;

	event NotifyPhysicsVolumeChange(PhysicsVolume NewVolume)
	{
		if (NewVolume.bWaterVolume)
		{
			GotoState(Pawn.WaterMovementState);
		}
		else
		{
			GotoState(Pawn.LandMovementState);
		}
	}

	function ProcessMove(float DeltaTime, Vector newAccel, EDoubleClickDir DoubleClickMove, Rotator DeltaRot)
	{
		if (Pawn == None)
		{
			return;
		}
		if (Role == ROLE_Authority)
		{
			Pawn.SetRemoteViewPitch(Rotation.Pitch);
		}
		Pawn.Acceleration = newAccel;
		if (bPressedJump)
		{
			Pawn.DoJump(bUpdating);
			if (Pawn.Physics == PHYS_Falling)
			{
				GotoState(Pawn.LandMovementState);
			}
		}
	}

	function PlayerMove(float DeltaTime)
	{
		local Vector X;
		local Vector Y;
		local Vector Z;
		local Vector newAccel;
		local Rotator OldRotation;
		local Rotator ViewRotation;

		GetAxes(Rotation, X, Y, Z);
		if (Pawn.OnLadder != None)
		{
			newAccel = (PlayerInput.aForward * Pawn.OnLadder.ClimbDir);
			if (Pawn.OnLadder.bAllowLadderStrafing)
			{
				newAccel += (PlayerInput.aStrafe * Y);
			}
		}
		else
		{
			newAccel = ((PlayerInput.aForward * X) + (PlayerInput.aStrafe * Y));
		}
		newAccel = (Pawn.AccelRate * Normal(newAccel));
		ViewRotation = Rotation;
		SetRotation(ViewRotation);
		OldRotation = Rotation;
		UpdateRotation(DeltaTime);
		if (Role < ROLE_Authority)
		{
			ReplicateMove(DeltaTime, newAccel, 0, (OldRotation - Rotation));
		}
		else
		{
			ProcessMove(DeltaTime, newAccel, 0, (OldRotation - Rotation));
		}
		bPressedJump = false;
	}

	event BeginState(name PreviousStateName)
	{
		Pawn.ShouldCrouch(false);
		bPressedJump = false;
	}

	event EndState(name NextStateName)
	{
		if (Pawn != None)
		{
			Pawn.SetRemoteViewPitch(0);
			Pawn.ShouldCrouch(false);
		}
	}
}

state PlayerDriving
{
	ignores Bump, SeePlayer, HearNoise, ProcessMove;

	function ProcessDrive(float InForward, float InStrafe, float InUp, bool InJump)
	{
		local Vehicle CurrentVehicle;

		CurrentVehicle = Vehicle(Pawn);
		if (CurrentVehicle != None)
		{
			bPressedJump = InJump;
			CurrentVehicle.SetInputs(InForward, (-InStrafe), InUp);
			CheckJumpOrDuck();
		}
	}

	function PlayerMove(float DeltaTime)
	{
		UpdateRotation(DeltaTime);
		ProcessDrive(PlayerInput.RawJoyUp, PlayerInput.RawJoyRight, PlayerInput.aUp, bPressedJump);
		if (Role < ROLE_Authority)
		{
			ServerDrive(PlayerInput.RawJoyUp, PlayerInput.RawJoyRight, PlayerInput.aUp, bPressedJump, (((Rotation.Yaw & 65535) << 16) + (Rotation.Pitch & 65535)));
		}
		bPressedJump = false;
	}

	unreliable server function ServerUse()
	{
		local Vehicle CurrentVehicle;

		CurrentVehicle = Vehicle(Pawn);
		CurrentVehicle.DriverLeave(false);
	}

	event BeginState(name PreviousStateName)
	{
		CleanOutSavedMoves();
	}

	event EndState(name NextStateName)
	{
		CleanOutSavedMoves();
	}
}

state PlayerSwimming
{
	ignores Bump, SeePlayer, HearNoise;

	event bool NotifyLanded(Vector HitNormal, Actor FloorActor)
	{
		if (Pawn.PhysicsVolume.bWaterVolume)
		{
			Pawn.SetPhysics(PHYS_Swimming);
		}
		else
		{
			GotoState(Pawn.LandMovementState);
		}
		return bUpdating;
	}

	event NotifyPhysicsVolumeChange(PhysicsVolume NewVolume)
	{
		local Actor HitActor;
		local Vector HitLocation;
		local Vector HitNormal;
		local Vector Checkpoint;
		local Vector X;
		local Vector Y;
		local Vector Z;

		if (!Pawn.bCollideActors)
		{
			GotoState(Pawn.LandMovementState);
		}
		if (Pawn.Physics != PHYS_RigidBody)
		{
			if (!NewVolume.bWaterVolume)
			{
				Pawn.SetPhysics(PHYS_Falling);
				if (Pawn.Velocity.Z > 0.0)
				{
					GetAxes(Rotation, X, Y, Z);
					Pawn.bUpAndOut = (((X dot Pawn.Acceleration) > 0.0) && ((Pawn.Acceleration.Z > 0.0) || (Rotation.Pitch > 2048)));
					if (Pawn.bUpAndOut && Pawn.CheckWaterJump(HitNormal))
					{
						Pawn.Velocity.Z = Pawn.OutofWaterZ;
						GotoState(Pawn.LandMovementState);
					}
					else if ((Pawn.Velocity.Z > 160.0) || (!Pawn.TouchingWaterVolume()))
					{
						GotoState(Pawn.LandMovementState);
					}
					else
					{
						Checkpoint = Pawn.Location;
						Checkpoint.Z -= (Pawn.CylinderComponent.CollisionHeight + 6.0);
						HitActor = Trace(HitLocation, HitNormal, Checkpoint, Pawn.Location, false);
						if (HitActor != None)
						{
							GotoState(Pawn.LandMovementState);
						}
						else
						{
							SetTimer(0.7, false);
						}
					}
				}
			}
			else
			{
				ClearTimer();
				Pawn.SetPhysics(PHYS_Swimming);
			}
		}
		else if (!NewVolume.bWaterVolume)
		{
			GotoState(Pawn.LandMovementState);
		}
	}

	function ProcessMove(float DeltaTime, Vector newAccel, EDoubleClickDir DoubleClickMove, Rotator DeltaRot)
	{
		Pawn.Acceleration = newAccel;
	}

	function PlayerMove(float DeltaTime)
	{
		local Rotator OldRotation;
		local Vector X;
		local Vector Y;
		local Vector Z;
		local Vector newAccel;

		if (Pawn == None)
		{
			GotoState('Dead');
		}
		else
		{
			GetAxes(Rotation, X, Y, Z);
			newAccel = (((PlayerInput.aForward * X) + (PlayerInput.aStrafe * Y)) + (PlayerInput.aUp * vect(0.0, 0.0, 1.0)));
			newAccel = (Pawn.AccelRate * Normal(newAccel));
			OldRotation = Rotation;
			UpdateRotation(DeltaTime);
			if (Role < ROLE_Authority)
			{
				ReplicateMove(DeltaTime, newAccel, 0, (OldRotation - Rotation));
			}
			else
			{
				ProcessMove(DeltaTime, newAccel, 0, (OldRotation - Rotation));
			}
			bPressedJump = false;
		}
	}

	event Timer()
	{
		if ((!Pawn.PhysicsVolume.bWaterVolume) && (Role == ROLE_Authority))
		{
			GotoState(Pawn.LandMovementState);
		}
		ClearTimer();
	}

	event BeginState(name PreviousStateName)
	{
		ClearTimer();
		if (Pawn.Physics != PHYS_RigidBody)
		{
			Pawn.SetPhysics(PHYS_Swimming);
		}
	}

	Begin:
		stop;
}

state PlayerFlying
{
	ignores Bump, SeePlayer, HearNoise;

	function PlayerMove(float DeltaTime)
	{
		local Vector X;
		local Vector Y;
		local Vector Z;

		GetAxes(Rotation, X, Y, Z);
		Pawn.Acceleration = (((PlayerInput.aForward * X) + (PlayerInput.aStrafe * Y)) + (PlayerInput.aUp * vect(0.0, 0.0, 1.0)));
		Pawn.Acceleration = (Pawn.AccelRate * Normal(Pawn.Acceleration));
		if (bCheatFlying && (Pawn.Acceleration == vect(0.0, 0.0, 0.0)))
		{
			Pawn.Velocity = vect(0.0, 0.0, 0.0);
		}
		UpdateRotation(DeltaTime);
		if (Role < ROLE_Authority)
		{
			ReplicateMove(DeltaTime, Pawn.Acceleration, 0, rot(0, 0, 0));
		}
		else
		{
			ProcessMove(DeltaTime, Pawn.Acceleration, 0, rot(0, 0, 0));
		}
	}

	event BeginState(name PreviousStateName)
	{
		Pawn.SetPhysics(PHYS_Flying);
	}
}

function bool IsSpectating()
{
	return false;
}

unreliable server function ServerSetSpectatorLocation(Vector NewLoc)
{
	ClientGotoState(GetStateName());
}

state BaseSpectating
{
	function bool IsSpectating()
	{
		return true;
	}

	function bool LimitSpectatorVelocity()
	{
		if (Location.Z > WorldInfo.StallZ)
		{
			Velocity.Z = FMin(SpectatorCameraSpeed, ((WorldInfo.StallZ - Location.Z) - 2.0));
			return true;
		}
		else if (Location.Z < WorldInfo.KillZ)
		{
			Velocity.Z = FMin(SpectatorCameraSpeed, ((WorldInfo.KillZ - Location.Z) + 2.0));
			return true;
		}
		return false;
	}

	function ProcessMove(float DeltaTime, Vector newAccel, EDoubleClickDir DoubleClickMove, Rotator DeltaRot)
	{
		local float VelSize;

		Acceleration = (Normal(newAccel) * SpectatorCameraSpeed);
		VelSize = VSize(Velocity);
		if (VelSize > 0.0)
		{
			Velocity = (Velocity - ((Velocity - (Normal(Acceleration) * VelSize)) * FMin((DeltaTime * 8.0), 1.0)));
		}
		Velocity = (Velocity + (Acceleration * DeltaTime));
		if (VSize(Velocity) > SpectatorCameraSpeed)
		{
			Velocity = (Normal(Velocity) * SpectatorCameraSpeed);
		}
		LimitSpectatorVelocity();
		if (VSize(Velocity) > 0.0)
		{
			MoveSmooth(((float((1 + int(bRun))) * Velocity) * DeltaTime));
			if (LimitSpectatorVelocity())
			{
				MoveSmooth(((Velocity.Z * vect(0.0, 0.0, 1.0)) * DeltaTime));
			}
		}
	}

	function PlayerMove(float DeltaTime)
	{
		local Vector X;
		local Vector Y;
		local Vector Z;

		GetAxes(Rotation, X, Y, Z);
		Acceleration = (((PlayerInput.aForward * X) + (PlayerInput.aStrafe * Y)) + (PlayerInput.aUp * vect(0.0, 0.0, 1.0)));
		UpdateRotation(DeltaTime);
		if (Role < ROLE_Authority)
		{
			ReplicateMove(DeltaTime, Acceleration, 0, rot(0, 0, 0));
		}
		else
		{
			ProcessMove(DeltaTime, Acceleration, 0, rot(0, 0, 0));
		}
	}

	unreliable server function ServerSetSpectatorLocation(Vector NewLoc)
	{
		SetLocation(NewLoc);
	}

	function ReplicateMove(float DeltaTime, Vector newAccel, EDoubleClickDir DoubleClickMove, Rotator DeltaRot)
	{
		ProcessMove(DeltaTime, newAccel, DoubleClickMove, DeltaRot);
		ServerSetSpectatorLocation(Location);
	}

	event BeginState(name PreviousStateName)
	{
		bCollideWorld = true;
	}

	event EndState(name NextStateName)
	{
		bCollideWorld = false;
	}
}

unreliable server function ServerViewNextPlayer()
{
	if (IsSpectating())
	{
		ViewAPlayer(1);
	}
}

unreliable server function ServerViewPrevPlayer()
{
	if (IsSpectating())
	{
		ViewAPlayer(-1);
	}
}

function bool ViewAPlayer(int Dir)
{
	local int I;
	local int CurrentIndex;
	local int NewIndex;
	local PlayerReplicationInfo PRI;
	local bool bSuccess;

	CurrentIndex = -1;
	if (RealViewTarget != None)
	{
		I = 0;
		while (I < WorldInfo.GRI.PRIArray.Length)
		{
			if (RealViewTarget == WorldInfo.GRI.PRIArray[I])
			{
				CurrentIndex = I;
				break;
			}
			I++;
		}
	}
	NewIndex = (CurrentIndex + Dir);
	while ((NewIndex >= 0) && (NewIndex < WorldInfo.GRI.PRIArray.Length))
	{
		PRI = WorldInfo.GRI.PRIArray[NewIndex];
		if ((((PRI != None) && (Controller(PRI.Owner) != None)) && (Controller(PRI.Owner).Pawn != None)) && WorldInfo.Game.CanSpectate(self, PRI))
		{
			bSuccess = true;
			break;
		}
		NewIndex = (NewIndex + Dir);
	}
	if (!bSuccess)
	{
		CurrentIndex = ((NewIndex < 0) ? WorldInfo.GRI.PRIArray.Length : -1);
		NewIndex = (CurrentIndex + Dir);
		while ((NewIndex >= 0) && (NewIndex < WorldInfo.GRI.PRIArray.Length))
		{
			PRI = WorldInfo.GRI.PRIArray[NewIndex];
			if ((((PRI != None) && (Controller(PRI.Owner) != None)) && (Controller(PRI.Owner).Pawn != None)) && WorldInfo.Game.CanSpectate(self, PRI))
			{
				bSuccess = true;
				break;
			}
			NewIndex = (NewIndex + Dir);
		}
	}
	if (bSuccess)
	{
		SetViewTarget(PRI);
	}
	return bSuccess;
}

unreliable server function ServerViewSelf()
{
	if (IsSpectating())
	{
		ResetCameraMode();
		SetViewTarget(self);
		ClientSetViewTarget(self);
		ClientMessage(OwnCamera, 'Event');
	}
}

state Spectating extends BaseSpectating
{
	ignores NotifyPhysicsVolumeChange, NotifyHeadVolumeChange, RestartLevel, ClientRestart, Suicide, ThrowWeapon;

	exec function StartFire(optional byte FireModeNum)
	{
		ServerViewNextPlayer();
	}

	exec function StartAltFire(optional byte FireModeNum)
	{
		ResetCameraMode();
		ServerViewSelf();
	}

	event BeginState(name PreviousStateName)
	{
		if (Pawn != None)
		{
			SetLocation(Pawn.Location);
			UnPossess();
		}
		bCollideWorld = true;
	}

	event EndState(name NextStateName)
	{
		PlayerReplicationInfo.bIsSpectator = false;
		bCollideWorld = false;
	}
}

auto state PlayerWaiting extends BaseSpectating
{
	ignores PhysicsVolumeChange, SeePlayer, HearNoise, NotifyBump, TakeDamage, NextWeapon, PrevWeapon, SwitchToBestWeapon, Suicide, ServerSuicide;

	exec function Jump();

	reliable server function ServerChangeTeam(int N)
	{
		WorldInfo.Game.ChangeTeam(self, N, true);
	}

	reliable server function ServerRestartPlayer()
	{
		if (WorldInfo.TimeSeconds < WaitDelay)
		{
			return;
		}
		if (WorldInfo.NetMode == NM_Client)
		{
			return;
		}
		if (WorldInfo.Game.bWaitingToStartMatch)
		{
			PlayerReplicationInfo.bReadyToPlay = true;
		}
		else
		{
			WorldInfo.Game.RestartPlayer(self);
		}
	}

	exec function StartFire(optional byte FireModeNum)
	{
		ServerRestartPlayer();
	}

	event EndState(name NextStateName)
	{
		if (PlayerReplicationInfo != None)
		{
			PlayerReplicationInfo.SetWaitingPlayer(false);
		}
		bCollideWorld = false;
	}

	simulated event BeginState(name PreviousStateName)
	{
		if (PlayerReplicationInfo != None)
		{
			PlayerReplicationInfo.SetWaitingPlayer(true);
		}
		bCollideWorld = true;
	}
}

state WaitingForPawn extends BaseSpectating
{
	ignores SeePlayer, HearNoise, KilledBy;

	exec function StartFire(optional byte FireModeNum)
	{
		AskForPawn();
	}

	reliable client function ClientGotoState(name NewState, optional name NewLabel)
	{
		if (NewState == 'RoundEnded')
		{
			global.ClientGotoState(NewState, NewLabel);
		}
	}

	unreliable client function LongClientAdjustPosition(
		float TimeStamp,
		name NewState,
		EPhysics newPhysics,
		float NewLocX,
		float NewLocY,
		float NewLocZ,
		float NewVelX,
		float NewVelY,
		float NewVelZ,
		Actor NewBase,
		float NewFloorX,
		float NewFloorY,
		float NewFloorZ
	)
	{
		if (NewState == 'RoundEnded')
		{
			GotoState(NewState);
		}
	}

	event PlayerTick(float DeltaTime)
	{
		global.PlayerTick(DeltaTime);
		if (Pawn != None)
		{
			Pawn.Controller = self;
			Pawn.BecomeViewTarget(self);
			ClientRestart(Pawn);
		}
		else if ((!IsTimerActive()) || (GetTimerCount() > 1.0))
		{
			SetTimer(0.2, true);
			AskForPawn();
		}
	}

	function ReplicateMove(float DeltaTime, Vector newAccel, EDoubleClickDir DoubleClickMove, Rotator DeltaRot)
	{
		ProcessMove(DeltaTime, newAccel, DoubleClickMove, DeltaRot);
	}

	event Timer()
	{
		AskForPawn();
	}

	event BeginState(name PreviousStateName)
	{
		SetTimer(0.2, true);
		AskForPawn();
	}

	event EndState(name NextStateName)
	{
		ResetCameraMode();
		SetTimer(0.0, false);
	}
}

state RoundEnded
{
	ignores HitWall, Falling, SeePlayer, HearNoise, NotifyBump, NotifyPhysicsVolumeChange, NotifyHeadVolumeChange, KilledBy, TakeDamage, Suicide, ServerRestartPlayer, ThrowWeapon, Use, LongClientAdjustPosition;

	function bool IsSpectating()
	{
		return true;
	}

	event Possess(Pawn aPawn, bool bVehicleTransition)
	{
		global.Possess(aPawn, bVehicleTransition);
		if (Pawn != None)
		{
			Pawn.TurnOff();
		}
	}

	reliable server function ServerRestartGame()
	{
		if (WorldInfo.Game.PlayerCanRestartGame(self))
		{
			WorldInfo.Game.ResetLevel();
		}
	}

	exec function StartFire(optional byte FireModeNum)
	{
		if (Role < ROLE_Authority)
		{
			return;
		}
		if (!bFrozen)
		{
			ServerRestartGame();
		}
		else if (!IsTimerActive())
		{
			SetTimer(1.5, false);
		}
	}

	function PlayerMove(float DeltaTime)
	{
		local Vector X;
		local Vector Y;
		local Vector Z;
		local Rotator DeltaRot;
		local Rotator ViewRotation;

		GetAxes(Rotation, X, Y, Z);
		ViewRotation = Rotation;
		DeltaRot.Yaw = int(PlayerInput.aTurn);
		DeltaRot.Pitch = int(PlayerInput.aLookUp);
		ProcessViewRotation(DeltaTime, ViewRotation, DeltaRot);
		SetRotation(ViewRotation);
		ViewShake(DeltaTime);
		if (Role < ROLE_Authority)
		{
			ReplicateMove(DeltaTime, vect(0.0, 0.0, 0.0), 0, rot(0, 0, 0));
		}
		else
		{
			ProcessMove(DeltaTime, vect(0.0, 0.0, 0.0), 0, rot(0, 0, 0));
		}
		bPressedJump = false;
	}

	unreliable server function ServerMove(float TimeStamp, Vector InAccel, Vector ClientLoc, byte NewFlags, byte ClientRoll, int View)
	{
		global.ServerMove(TimeStamp, InAccel, ClientLoc, NewFlags, ClientRoll, (((Rotation.Yaw & 65535) << 16) + (Rotation.Pitch & 65535)));
	}

	function FindGoodView()
	{
		local Rotator GoodRotation;

		GoodRotation = Rotation;
		GetViewTarget().FindGoodEndView(self, GoodRotation);
		SetRotation(GoodRotation);
	}

	event Timer()
	{
		bFrozen = false;
	}

	event BeginState(name PreviousStateName)
	{
		local Pawn P;

		FOVAngle = DesiredFOV;
		bFire = 0;
		if (Pawn != None)
		{
			Pawn.TurnOff();
			Pawn.bSpecialHUD = false;
			StopFiring();
		}
		if (myHUD != None)
		{
			myHUD.SetShowScores(true);
		}
		bFrozen = true;
		FindGoodView();
		SetTimer(5.0, false);
		foreach DynamicActors(class'Pawn', P)
		{
			P.TurnOff();
		}
	}

	event EndState(name NextStateName)
	{
		if (myHUD != None)
		{
			myHUD.SetShowScores(false);
		}
	}

	Begin:
		stop;
}

state Dead
{
	ignores SeePlayer, HearNoise, KilledBy, NextWeapon, PrevWeapon, ThrowWeapon;

	function bool IsDead()
	{
		return true;
	}

	reliable server function ServerRestartPlayer()
	{
		if (!WorldInfo.Game.PlayerCanRestart(self))
		{
			return;
		}
		Super.ServerRestartPlayer();
	}

	exec function StartFire(optional byte FireModeNum)
	{
		if (bFrozen)
		{
			if ((!IsTimerActive()) || (GetTimerCount() > MinRespawnDelay))
			{
				bFrozen = false;
			}
			return;
		}
		ServerRestartPlayer();
	}

	exec function Use()
	{
		StartFire(0);
	}

	exec function Jump()
	{
		StartFire(0);
	}

	unreliable server function ServerMove(float TimeStamp, Vector Accel, Vector ClientLoc, byte NewFlags, byte ClientRoll, int View)
	{
		global.ServerMove(TimeStamp, Accel, ClientLoc, 0, ClientRoll, View);
	}

	function PlayerMove(float DeltaTime)
	{
		local Vector X;
		local Vector Y;
		local Vector Z;
		local Rotator DeltaRot;
		local Rotator ViewRotation;

		if (!bFrozen)
		{
			if (bPressedJump)
			{
				StartFire(0);
				bPressedJump = false;
			}
			GetAxes(Rotation, X, Y, Z);
			ViewRotation = Rotation;
			DeltaRot.Yaw = int(PlayerInput.aTurn);
			DeltaRot.Pitch = int(PlayerInput.aLookUp);
			ProcessViewRotation(DeltaTime, ViewRotation, DeltaRot);
			SetRotation(ViewRotation);
			if (Role < ROLE_Authority)
			{
				ReplicateMove(DeltaTime, vect(0.0, 0.0, 0.0), 0, rot(0, 0, 0));
			}
		}
		else if ((!IsTimerActive()) || (GetTimerCount() > MinRespawnDelay))
		{
			bFrozen = false;
		}
		ViewShake(DeltaTime);
	}

	function FindGoodView()
	{
		local Vector cameraLoc;
		local Rotator cameraRot;
		local Rotator ViewRotation;
		local int tries;
		local int besttry;
		local float bestDist;
		local float newdist;
		local int startYaw;
		local Actor TheViewTarget;

		ViewRotation = Rotation;
		ViewRotation.Pitch = 56000;
		tries = 0;
		besttry = 0;
		bestDist = 0.0;
		startYaw = ViewRotation.Yaw;
		TheViewTarget = GetViewTarget();
		tries = 0;
		while (tries < 16)
		{
			cameraLoc = TheViewTarget.Location;
			SetRotation(ViewRotation);
			GetPlayerViewPoint(cameraLoc, cameraRot);
			newdist = VSize((cameraLoc - TheViewTarget.Location));
			if (newdist > bestDist)
			{
				bestDist = newdist;
				besttry = tries;
			}
			ViewRotation.Yaw += 4096;
			tries++;
		}
		ViewRotation.Yaw = (startYaw + (besttry * 4096));
		SetRotation(ViewRotation);
	}

	event Timer()
	{
		if (!bFrozen)
		{
			return;
		}
		bFrozen = false;
		bPressedJump = false;
	}

	event BeginState(name PreviousStateName)
	{
		if ((Pawn != None) && (Pawn.Controller == self))
		{
			Pawn.Controller = None;
		}
		Pawn = None;
		FOVAngle = DesiredFOV;
		Enemy = None;
		bFrozen = true;
		bPressedJump = false;
		FindGoodView();
		SetTimer(MinRespawnDelay, false);
		CleanOutSavedMoves();
	}

	event EndState(name NextStateName)
	{
		CleanOutSavedMoves();
		Velocity = vect(0.0, 0.0, 0.0);
		Acceleration = vect(0.0, 0.0, 0.0);
		if (!PlayerReplicationInfo.bOutOfLives)
		{
			ResetCameraMode();
		}
		bPressedJump = false;
		if (myHUD != None)
		{
			myHUD.SetShowScores(false);
		}
	}

	Begin:
		if (LocalPlayer(Player) != None && myHUD != None)
		{
			myHUD.PlayerOwnerDied();
		}
		stop;
}

function bool CanRestartPlayer()
{
	return ((PlayerReplicationInfo != None) && (!PlayerReplicationInfo.bOnlySpectator)) && HasClientLoadedCurrentWorld();
}

function DrawHUD(HUD H)
{
	if (Pawn != None)
	{
		Pawn.DrawHUD(H);
	}
	PlayerInput.DrawHUD(H);
}

function OnToggleInput(SeqAct_ToggleInput inAction)
{
	local bool bNewValue;

	if (Role < ROLE_Authority)
	{
		return;
	}
	if (inAction.InputLinks[0].bHasImpulse)
	{
		if (inAction.bToggleMovement)
		{
			IgnoreMoveInput(false);
			ClientIgnoreMoveInput(false);
		}
		if (inAction.bToggleTurning)
		{
			IgnoreLookInput(false);
			ClientIgnoreLookInput(false);
		}
	}
	else if (inAction.InputLinks[1].bHasImpulse)
	{
		if (inAction.bToggleMovement)
		{
			IgnoreMoveInput(true);
			ClientIgnoreMoveInput(true);
		}
		if (inAction.bToggleTurning)
		{
			IgnoreLookInput(true);
			ClientIgnoreLookInput(true);
		}
	}
	else if (inAction.InputLinks[2].bHasImpulse)
	{
		if (inAction.bToggleMovement)
		{
			bNewValue = (!IsMoveInputIgnored());
			IgnoreMoveInput(bNewValue);
			ClientIgnoreMoveInput(bNewValue);
		}
		if (inAction.bToggleTurning)
		{
			bNewValue = (!IsLookInputIgnored());
			IgnoreLookInput(bNewValue);
			ClientIgnoreLookInput(bNewValue);
		}
	}
}

reliable client function ClientIgnoreMoveInput(bool bIgnore)
{
	IgnoreMoveInput(bIgnore);
}

reliable client function ClientIgnoreLookInput(bool bIgnore)
{
	IgnoreLookInput(bIgnore);
}

simulated function DisplayDebug(HUD HUD, out float out_YL, out float out_YPos)
{
	Super.DisplayDebug(HUD, out_YL, out_YPos);
	if (HUD.ShouldDisplayDebug('Camera'))
	{
		if (PlayerCamera != None)
		{
			PlayerCamera.DisplayDebug(HUD, out_YL, out_YPos);
		}
		else
		{
			HUD.Canvas.SetDrawColor(255, 0, 0);
			HUD.Canvas.DrawText("NO CAMERA");
			out_YPos += out_YL;
			HUD.Canvas.SetPos(4.0, out_YPos);
		}
	}
	if (HUD.ShouldDisplayDebug('Input'))
	{
		HUD.Canvas.SetDrawColor(255, 0, 0);
		HUD.Canvas.DrawText(((((("Input ignoremove " $ string(bIgnoreMoveInput)) $ " ignore look ") $ string(bIgnoreLookInput)) $ " aForward ") $ string(PlayerInput.aForward)));
		out_YPos += out_YL;
		HUD.Canvas.SetPos(4.0, out_YPos);
	}
}

simulated function OnSetCameraTarget(SeqAct_SetCameraTarget inAction)
{
	local Actor RealCameraTarget;

	RealCameraTarget = inAction.CameraTarget;
	if (Controller(RealCameraTarget) != None)
	{
		RealCameraTarget = Controller(RealCameraTarget).Pawn;
	}
	SetViewTarget(RealCameraTarget, inAction.TransitionParams);
}

simulated function OnToggleHUD(SeqAct_ToggleHUD inAction)
{
	if (myHUD != None)
	{
		if (inAction.InputLinks[0].bHasImpulse)
		{
			myHUD.bShowHUD = true;
		}
		else if (inAction.InputLinks[1].bHasImpulse)
		{
			myHUD.bShowHUD = false;
		}
		else if (inAction.InputLinks[2].bHasImpulse)
		{
			myHUD.bShowHUD = (!myHUD.bShowHUD);
		}
	}
}

unreliable server function ServerCauseEvent(name EventName)
{
	local array<SequenceObject> AllConsoleEvents;
	local SeqEvent_Console ConsoleEvt;
	local Sequence GameSeq;
	local int Idx;
	local bool bFoundEvt;

	GameSeq = WorldInfo.GetGameSequence();
	if (GameSeq != None)
	{
		GameSeq.FindSeqObjectsByClass(class'SeqEvent_Console', true, AllConsoleEvents);
		Idx = 0;
		while (Idx < AllConsoleEvents.Length)
		{
			ConsoleEvt = SeqEvent_Console(AllConsoleEvents[Idx]);
			if ((ConsoleEvt != None) && (EventName == ConsoleEvt.ConsoleEventName))
			{
				bFoundEvt = true;
				ConsoleEvt.CheckActivate(self, Pawn);
			}
			Idx++;
		}
	}
	if (!bFoundEvt)
	{
		ListConsoleEvents();
	}
}

exec function CauseEvent(name EventName)
{
	ServerCauseEvent(EventName);
}

exec function CE(name EventName)
{
	ServerCauseEvent(EventName);
}

exec function ListConsoleEvents()
{
	local array<SequenceObject> ConsoleEvents;
	local SeqEvent_Console ConsoleEvt;
	local Sequence GameSeq;
	local int Idx;

	GameSeq = WorldInfo.GetGameSequence();
	if (GameSeq != None)
	{
		ClientMessage("Console events:", , 15.0);
		GameSeq.FindSeqObjectsByClass(class'SeqEvent_Console', true, ConsoleEvents);
		Idx = 0;
		while (Idx < ConsoleEvents.Length)
		{
			ConsoleEvt = SeqEvent_Console(ConsoleEvents[Idx]);
			if ((ConsoleEvt != None) && ConsoleEvt.bEnabled)
			{
				ClientMessage((("-" @ string(ConsoleEvt.ConsoleEventName)) @ ConsoleEvt.EventDesc), , 15.0);
			}
			Idx++;
		}
	}
}

exec function ListCE()
{
	ListConsoleEvents();
}

function NotifyTakeHit(
	Controller InstigatedBy,
	Vector HitLocation,
	int Damage,
	class<DamageType> DamageType,
	Vector Momentum
)
{
	Super.NotifyTakeHit(InstigatedBy, HitLocation, Damage, DamageType, Momentum);
	ClientPlayForceFeedbackWaveform(DamageType.default.DamagedFFWaveform);
}

function OnForceFeedback(SeqAct_ForceFeedback Action)
{
	if (Action.InputLinks[0].bHasImpulse)
	{
		ClientPlayForceFeedbackWaveform(Action.FFWaveform);
	}
	else if (Action.InputLinks[1].bHasImpulse)
	{
		ClientStopForceFeedbackWaveform(Action.FFWaveform);
	}
}

reliable client final function ClientPlayForceFeedbackWaveform(ForceFeedbackWaveform FFWaveform)
{
	if ((PlayerInput != None) && (!PlayerInput.bUsingGamepad))
	{
		return;
	}
	if (((ForceFeedbackManager != None) && (PlayerReplicationInfo != None)) && PlayerReplicationInfo.bControllerVibrationAllowed)
	{
		ForceFeedbackManager.PlayForceFeedbackWaveform(FFWaveform);
	}
}

reliable client final function ClientStopForceFeedbackWaveform(optional ForceFeedbackWaveform FFWaveform)
{
	if (ForceFeedbackManager != None)
	{
		ForceFeedbackManager.StopForceFeedbackWaveform(FFWaveform);
	}
}

function CameraShake(
	float Duration,
	Vector newRotAmplitude,
	Vector newRotFrequency,
	Vector newLocAmplitude,
	Vector newLocFrequency,
	float newFOVAmplitude,
	float newFOVFrequency
);

function OnToggleCinematicMode(SeqAct_ToggleCinematicMode Action)
{
	local bool bNewCinematicMode;

	if (Role < ROLE_Authority)
	{
		return;
	}
	if (Action.InputLinks[0].bHasImpulse)
	{
		bNewCinematicMode = true;
	}
	else if (Action.InputLinks[1].bHasImpulse)
	{
		bNewCinematicMode = false;
	}
	else if (Action.InputLinks[2].bHasImpulse)
	{
		bNewCinematicMode = (!bCinematicMode);
	}
	SetCinematicMode(bNewCinematicMode, Action.bHidePlayer, Action.bHideHUD, Action.bDisableMovement, Action.bDisableTurning, Action.bDisableInput, Action.bSwitchSoundMode);
}

function SetCinematicMode(
	bool bInCinematicMode,
	bool bHidePlayer,
	bool bAffectsHUD,
	bool bAffectsMovement,
	bool bAffectsTurning,
	bool bAffectsButtons,
	bool bSwitchSoundMode
)
{
	local bool bAdjustMoveInput;
	local bool bAdjustLookInput;

	bCinematicMode = bInCinematicMode;
	if (bCinematicMode)
	{
		if ((Pawn != None) && bHidePlayer)
		{
			Pawn.SetHidden(true);
		}
	}
	else if (Pawn != None)
	{
		Pawn.SetHidden(false);
	}
	bAdjustMoveInput = (bAffectsMovement && (bCinematicMode != bCinemaDisableInputMove));
	bAdjustLookInput = (bAffectsTurning && (bCinematicMode != bCinemaDisableInputLook));
	if (bAdjustMoveInput)
	{
		IgnoreMoveInput(bCinematicMode);
		bCinemaDisableInputMove = bCinematicMode;
	}
	if (bAdjustLookInput)
	{
		IgnoreLookInput(bCinematicMode);
		bCinemaDisableInputLook = bCinematicMode;
	}
	ClientSetCinematicMode(bCinematicMode, bAdjustMoveInput, bAdjustLookInput, bAffectsHUD);
}

reliable client function ClientSetCinematicMode(
	bool bInCinematicMode,
	bool bAffectsMovement,
	bool bAffectsTurning,
	bool bAffectsHUD
)
{
	bCinematicMode = bInCinematicMode;
	if ((myHUD != None) && bAffectsHUD)
	{
		myHUD.bShowHUD = (!bCinematicMode);
	}
	if (bAffectsMovement)
	{
		IgnoreMoveInput(bCinematicMode);
	}
	if (bAffectsTurning)
	{
		IgnoreLookInput(bCinematicMode);
	}
}

function IgnoreMoveInput(bool bNewMoveInput)
{
	bIgnoreMoveInput = byte(Max((int(bIgnoreMoveInput) + (bNewMoveInput ? 1 : -1)), 0));
}

function bool IsMoveInputIgnored()
{
	return int(bIgnoreMoveInput) > 0;
}

function IgnoreLookInput(bool bNewLookInput)
{
	bIgnoreLookInput = byte(Max((int(bIgnoreLookInput) + (bNewLookInput ? 1 : -1)), 0));
}

function bool IsLookInputIgnored()
{
	return int(bIgnoreLookInput) > 0;
}

function ResetPlayerMovementInput()
{
	bIgnoreMoveInput = default.bIgnoreMoveInput;
	bIgnoreLookInput = default.bIgnoreLookInput;
}

function OnConsoleCommand(SeqAct_ConsoleCommand inAction)
{
	ConsoleCommand(inAction.Command);
}

reliable client event ClientForceGarbageCollection()
{
	WorldInfo.ForceGarbageCollection();
}

event LevelStreamingStatusChanged(
	LevelStreaming LevelObject,
	bool bNewShouldBeLoaded,
	bool bNewShouldBeVisible,
	bool bNewShouldBlockOnLoad
)
{
	ClientUpdateLevelStreamingStatus(LevelObject.PackageName, bNewShouldBeLoaded, bNewShouldBeVisible, bNewShouldBlockOnLoad);
}

reliable client native final function ClientUpdateLevelStreamingStatus(
	name PackageName,
	bool bNewShouldBeLoaded,
	bool bNewShouldBeVisible,
	bool bNewShouldBlockOnLoad
);

reliable server native final event ServerUpdateLevelVisibility(name PackageName, bool bIsVisible);

reliable client event ClientPrepareMapChange(name LevelName, bool bFirst, bool bLast)
{
	local PlayerController PC;

	foreach LocalPlayerControllers(class'PlayerController', PC)
	{
		if (PC != self)
		{
			return;
		}
		else
		{
			break;
		}
	}
	if (bFirst)
	{
		PendingMapChangeLevelNames.Length = 0;
		ClearTimer('DelayedPrepareMapChange');
	}
	PendingMapChangeLevelNames[PendingMapChangeLevelNames.Length] = LevelName;
	if (bLast)
	{
		DelayedPrepareMapChange();
	}
}

function DelayedPrepareMapChange()
{
	if (WorldInfo.IsPreparingMapChange())
	{
		SetTimer(0.01, false, 'DelayedPrepareMapChange');
	}
	else
	{
		WorldInfo.PrepareMapChange(PendingMapChangeLevelNames);
	}
}

reliable client event ClientCommitMapChange(
	optional bool bShouldSkipLevelStartupEvent,
	optional bool bShouldSkipLevelBeginningEvent
)
{
	if (Pawn != None)
	{
		SetViewTarget(Pawn);
	}
	else
	{
		SetViewTarget(self);
	}
	WorldInfo.CommitMapChange(bShouldSkipLevelStartupEvent, bShouldSkipLevelBeginningEvent);
}

reliable client native final event ClientFlushLevelStreaming();

reliable client event ClientSetBlockOnAsyncLoading()
{
	WorldInfo.bRequestedBlockOnAsyncLoading = true;
}

exec function SaveClassConfig(coerce string ClassName)
{
	local class<Object> saveClass;

	saveClass = class<Object>(DynamicLoadObject(ClassName, class'Class'));
	if (saveClass != None)
	{
		saveClass.static.StaticSaveConfig();
	}
}

exec function SaveActorConfig(coerce name actorName)
{
	local Actor chkActor;

	foreach AllActors(class'Actor', chkActor)
	{
		if ((chkActor != None) && (chkActor.Name == actorName))
		{
			chkActor.SaveConfig();
		}
	}
}

final function UIInteraction GetUIController()
{
	local LocalPlayer LP;
	local UIInteraction Result;

	LP = LocalPlayer(Player);
	if ((LP != None) && (LP.Outer.GameViewport != None))
	{
		Result = LP.Outer.GameViewport.UIController;
	}
	return Result;
}

native final function bool IsPlayerMuted(const out UniqueNetId Sender);

event GetSeamlessTravelActorList(bool bToEntry, out array<Actor> ActorList)
{
	HearSoundActiveComponents.Length = 0;
	HearSoundPoolComponents.Length = 0;
	if (myHUD != None)
	{
		ActorList[ActorList.Length] = myHUD;
		if (myHUD.ScoreBoard != None)
		{
			ActorList[ActorList.Length] = myHUD.ScoreBoard;
		}
	}
}

function SeamlessTravelTo(PlayerController NewPC);

function SeamlessTravelFrom(PlayerController OldPC)
{
	OldPC.PlayerReplicationInfo.Reset();
	OldPC.PlayerReplicationInfo.SeamlessTravelTo(PlayerReplicationInfo);
	OldPC.bIsPlayer = false;
	OldPC.PlayerReplicationInfo.Destroy();
	OldPC.PlayerReplicationInfo = None;
}

reliable client function ClientSetOnlineStatus();

native static function PlayerController GetPlayerControllerFromNetId(UniqueNetId PlayerNetId);

reliable client event ClientMutePlayer(UniqueNetId PlayerNetId)
{
	local LocalPlayer LocPlayer;

	if (VoiceInterface != None)
	{
		LocPlayer = LocalPlayer(Player);
		if (LocPlayer != None)
		{
			VoiceInterface.MuteRemoteTalker(byte(LocPlayer.ControllerId), PlayerNetId);
		}
	}
}

reliable client event ClientUnmutePlayer(UniqueNetId PlayerNetId)
{
	local LocalPlayer LocPlayer;

	if (VoiceInterface != None)
	{
		LocPlayer = LocalPlayer(Player);
		if (LocPlayer != None)
		{
			VoiceInterface.UnmuteRemoteTalker(byte(LocPlayer.ControllerId), PlayerNetId);
		}
	}
}

function GameplayMutePlayer(UniqueNetId PlayerNetId)
{
	if (GameplayVoiceMuteList.Find('Uid', PlayerNetId.Uid) == -1)
	{
		GameplayVoiceMuteList[GameplayVoiceMuteList.Length] = PlayerNetId;
	}
	if (VoicePacketFilter.Find('Uid', PlayerNetId.Uid) == -1)
	{
		VoicePacketFilter[VoicePacketFilter.Length] = PlayerNetId;
	}
	ClientMutePlayer(PlayerNetId);
}

function GameplayUnmutePlayer(UniqueNetId PlayerNetId)
{
	local int RemoveIndex;
	local PlayerController Other;

	RemoveIndex = GameplayVoiceMuteList.Find('Uid', PlayerNetId.Uid);
	if (RemoveIndex != -1)
	{
		GameplayVoiceMuteList.Remove(RemoveIndex, 1);
	}
	Other = GetPlayerControllerFromNetId(PlayerNetId);
	if (Other != None)
	{
		if ((VoiceMuteList.Find('Uid', PlayerNetId.Uid) == -1) && (Other.VoiceMuteList.Find('Uid', PlayerReplicationInfo.UniqueId.Uid) == -1))
		{
			RemoveIndex = VoicePacketFilter.Find('Uid', PlayerNetId.Uid);
			if (RemoveIndex != -1)
			{
				VoicePacketFilter.Remove(RemoveIndex, 1);
			}
		}
		ClientUnmutePlayer(PlayerNetId);
	}
}

reliable server event ServerMutePlayer(UniqueNetId PlayerNetId)
{
	local PlayerController Other;

	if (VoiceMuteList.Find('Uid', PlayerNetId.Uid) == -1)
	{
		VoiceMuteList[VoiceMuteList.Length] = PlayerNetId;
	}
	if (VoicePacketFilter.Find('Uid', PlayerNetId.Uid) == -1)
	{
		VoicePacketFilter[VoicePacketFilter.Length] = PlayerNetId;
	}
	ClientMutePlayer(PlayerNetId);
	Other = GetPlayerControllerFromNetId(PlayerNetId);
	if (Other != None)
	{
		if (Other.VoicePacketFilter.Find('Uid', PlayerReplicationInfo.UniqueId.Uid) == -1)
		{
			Other.VoicePacketFilter[Other.VoicePacketFilter.Length] = PlayerReplicationInfo.UniqueId;
		}
		Other.ClientMutePlayer(PlayerReplicationInfo.UniqueId);
	}
}

reliable server event ServerUnmutePlayer(UniqueNetId PlayerNetId)
{
	local PlayerController Other;
	local int RemoveIndex;

	RemoveIndex = VoiceMuteList.Find('Uid', PlayerNetId.Uid);
	if (RemoveIndex != -1)
	{
		VoiceMuteList.Remove(RemoveIndex, 1);
	}
	if (GameplayVoiceMuteList.Find('Uid', PlayerNetId.Uid) == -1)
	{
		ClientUnmutePlayer(PlayerNetId);
	}
	Other = GetPlayerControllerFromNetId(PlayerNetId);
	if (Other != None)
	{
		if ((Other.VoiceMuteList.Find('Uid', PlayerReplicationInfo.UniqueId.Uid) == -1) && (Other.GameplayVoiceMuteList.Find('Uid', PlayerReplicationInfo.UniqueId.Uid) == -1))
		{
			RemoveIndex = VoicePacketFilter.Find('Uid', PlayerNetId.Uid);
			if (RemoveIndex != -1)
			{
				VoicePacketFilter.Remove(RemoveIndex, 1);
			}
			RemoveIndex = Other.VoicePacketFilter.Find('Uid', PlayerReplicationInfo.UniqueId.Uid);
			if (RemoveIndex != -1)
			{
				Other.VoicePacketFilter.Remove(RemoveIndex, 1);
			}
		}
		Other.ClientUnmutePlayer(PlayerReplicationInfo.UniqueId);
	}
}

event NotifyDirectorControl(bool bNowControlling);

native simulated function SetShowSubtitles(bool bValue);

native simulated function bool IsShowingSubtitles();

function NotifyConnectionError(string Message, optional string Title)
{
	if (WorldInfo.Game != None)
	{
		WorldInfo.Game.bHasNetworkError = true;
	}
	ClientTravel("?failed", 0);
}

reliable client event ClientWasKicked();

reliable client function ClientRegisterForArbitration()
{
	if ((OnlineSub != None) && (OnlineSub.GameInterface != None))
	{
		OnlineSub.GameInterface.AddArbitrationRegistrationCompleteDelegate(OnArbitrationRegisterComplete);
		OnlineSub.GameInterface.RegisterForArbitration();
	}
	else
	{
		ServerRegisteredForArbitration(true);
	}
}

function OnArbitrationRegisterComplete(bool bWasSuccessful)
{
	OnlineSub.GameInterface.ClearArbitrationRegistrationCompleteDelegate(OnArbitrationRegisterComplete);
	ServerRegisteredForArbitration(bWasSuccessful);
}

reliable server function ServerRegisteredForArbitration(bool bWasSuccessful)
{
	WorldInfo.Game.ProcessClientRegistrationCompletion(self, bWasSuccessful);
}

reliable client function ClientWriteArbitrationEndGameData(class<OnlineStatsWrite> OnlineStatsWriteClass)
{
	if ((OnlineSub != None) && (OnlineSub.GameInterface != None))
	{
		ClientWriteOnlinePlayerScores();
		OnlineSub.GameInterface.EndOnlineGame();
	}
	ServerWritenArbitrationEndGameData();
}

reliable server function ServerWritenArbitrationEndGameData()
{
	WorldInfo.Game.ProcessClientDataWriteCompletion(self);
}

function OnGameInviteAccepted(OnlineGameSettings GameInviteSettings)
{
	if ((OnlineSub != None) && (OnlineSub.GameInterface != None))
	{
		if (GameInviteSettings != None)
		{
			if (InviteHasEnoughSpace(GameInviteSettings))
			{
				if (CanAllPlayersPlayOnline())
				{
					if (WorldInfo.NetMode != NM_Standalone)
					{
						WorldInfo.GRI.bNeedsOnlineCleanup = false;
						if (OnlineSub.GameInterface.GetGameSettings().bUsesArbitration)
						{
							ClientWriteOnlinePlayerScores();
						}
						OnlineSub.GameInterface.AddEndOnlineGameCompleteDelegate(OnEndForInviteComplete);
						OnlineSub.GameInterface.EndOnlineGame();
					}
					else
					{
						OnlineSub.GameInterface.AddJoinOnlineGameCompleteDelegate(OnInviteJoinComplete);
						if (!OnlineSub.GameInterface.AcceptGameInvite(byte(LocalPlayer(Player).ControllerId)))
						{
							OnlineSub.GameInterface.ClearJoinOnlineGameCompleteDelegate(OnInviteJoinComplete);
						}
					}
				}
				else
				{
					NotifyNotAllPlayersCanJoinInvite();
				}
			}
			else
			{
				NotifyNotEnoughSpaceInInvite();
			}
		}
		else
		{
			NotifyInviteFailed();
		}
	}
}

function bool InviteHasEnoughSpace(OnlineGameSettings InviteSettings)
{
	local int NumLocalPlayers;
	local PlayerController PC;

	foreach LocalPlayerControllers(class'PlayerController', PC)
	{
		NumLocalPlayers++;
	}
	return (InviteSettings.NumOpenPrivateConnections + InviteSettings.NumOpenPublicConnections) >= NumLocalPlayers;
}

function bool CanAllPlayersPlayOnline()
{
	local PlayerController PC;
	local LocalPlayer LocPlayer;

	foreach LocalPlayerControllers(class'PlayerController', PC)
	{
		LocPlayer = LocalPlayer(PC.Player);
		if (LocPlayer != None)
		{
			if ((int(OnlineSub.PlayerInterface.GetLoginStatus(byte(LocPlayer.ControllerId))) != 2) || (int(OnlineSub.PlayerInterface.CanPlayOnline(byte(LocPlayer.ControllerId))) == 0))
			{
				return false;
			}
		}
		else
		{
			return false;
		}
	}
	return true;
}

function ClearInviteDelegates()
{
	OnlineSub.GameInterface.ClearEndOnlineGameCompleteDelegate(OnEndForInviteComplete);
	OnlineSub.GameInterface.ClearDestroyOnlineGameCompleteDelegate(OnDestroyForInviteComplete);
	OnlineSub.GameInterface.ClearJoinOnlineGameCompleteDelegate(OnInviteJoinComplete);
}

function OnEndForInviteComplete(bool bWasSuccessful)
{
	OnlineSub.GameInterface.AddDestroyOnlineGameCompleteDelegate(OnDestroyForInviteComplete);
	OnlineSub.GameInterface.DestroyOnlineGame();
}

function OnDestroyForInviteComplete(bool bWasSuccessful)
{
	if (bWasSuccessful)
	{
		OnlineSub.GameInterface.AddJoinOnlineGameCompleteDelegate(OnInviteJoinComplete);
		if (!OnlineSub.GameInterface.AcceptGameInvite(byte(LocalPlayer(Player).ControllerId)))
		{
			OnlineSub.GameInterface.ClearJoinOnlineGameCompleteDelegate(OnInviteJoinComplete);
		}
	}
	else
	{
		NotifyInviteFailed();
	}
}

function OnInviteJoinComplete(bool bWasSuccessful)
{
	local string URL;
	local string ConnectPassword;

	if (bWasSuccessful)
	{
		if ((OnlineSub != None) && (OnlineSub.GameInterface != None))
		{
			if (OnlineSub.GameInterface.GetResolvedConnectString(URL))
			{
				if (class'UIRoot'.static.GetDataStoreStringValue("<Registry:ConnectPassword>", ConnectPassword) && (ConnectPassword != ""))
				{
					URL $= ("?Password=" $ ConnectPassword);
				}
				ConsoleCommand(("open " $ URL));
			}
		}
	}
	else
	{
		NotifyInviteFailed();
	}
	ClearInviteDelegates();
	class'UIRoot'.static.SetDataStoreStringValue("<Registry:ConnectPassword>", "");
}

function NotifyInviteFailed()
{
	ClearInviteDelegates();
}

function NotifyNotAllPlayersCanJoinInvite()
{

}

function NotifyNotEnoughSpaceInInvite()
{

}

reliable client function ClientArbitratedMatchEnded()
{
	ConsoleCommand("Disconnect");
}

reliable client function ClientWriteOnlinePlayerScores()
{
	local GameReplicationInfo GRI;
	local int Index;
	local array<OnlinePlayerScore> PlayerScores;
	local UniqueNetId ZeroUniqueId;
	local bool bIsTeamGame;
	local int ScoreIndex;

	GRI = WorldInfo.GRI;
	if (((GRI != None) && (OnlineSub != None)) && (OnlineSub.StatsInterface != None))
	{
		bIsTeamGame = ((GRI.GameClass != None) ? GRI.GameClass.default.bTeamGame : false);
		Index = 0;
		while (Index < GRI.PRIArray.Length)
		{
			if (GRI.PRIArray[Index].UniqueId != ZeroUniqueId)
			{
				ScoreIndex = PlayerScores.Length;
				PlayerScores[ScoreIndex].PlayerId = GRI.PRIArray[Index].UniqueId;
				if (bIsTeamGame)
				{
					PlayerScores[ScoreIndex].TeamId = GRI.PRIArray[Index].Team.TeamIndex;
					PlayerScores[ScoreIndex].Score = int(GRI.PRIArray[Index].Team.Score);
				}
				else
				{
					PlayerScores[ScoreIndex].TeamId = Index;
					PlayerScores[ScoreIndex].Score = int(GRI.PRIArray[Index].Score);
				}
			}
			Index++;
		}
		OnlineSub.StatsInterface.WriteOnlinePlayerScores(PlayerScores);
	}
}

reliable client function ClientSetHostUniqueId(UniqueNetId InHostId);

reliable client function ClientStopNetworkedVoice()
{
	local LocalPlayer LocPlayer;

	LocPlayer = LocalPlayer(Player);
	if (((LocPlayer != None) && (OnlineSub != None)) && (OnlineSub.VoiceInterface != None))
	{
		OnlineSub.VoiceInterface.StopNetworkedVoice(byte(LocPlayer.ControllerId));
	}
}

reliable client function ClientStartNetworkedVoice()
{
	local LocalPlayer LocPlayer;

	LocPlayer = LocalPlayer(Player);
	if (((LocPlayer != None) && (OnlineSub != None)) && (OnlineSub.VoiceInterface != None))
	{
		OnlineSub.VoiceInterface.StartNetworkedVoice(byte(LocPlayer.ControllerId));
	}
}

reliable server function ServerSendMusicInfo()
{
	if ((((WorldInfo.LastMusicAction != None) && (WorldInfo.LastMusicAction.CurrPlayingTrack != None)) && (WorldInfo.LastMusicAction.CurrPlayingTrack.FadeOutStopTime < 0.0)) && (WorldInfo.LastMusicTrack.TheSoundCue != None))
	{
		ClientCrossFadeMusicTrack_PlayTrack(WorldInfo.LastMusicAction, WorldInfo.LastMusicTrack);
	}
}

reliable client event ClientCrossFadeMusicTrack_PlayTrack(
	SeqAct_CrossFadeMusicTracks MusicAction,
	MusicTrackDataStructures.MusicTrackStruct MusicTrack
)
{
	if (MusicAction != None)
	{
		MusicAction.ClientSideCrossFadeTrackImmediately(MusicTrack);
	}
	else if (Role < ROLE_Authority)
	{
		ServerSendMusicInfo();
	}
}

reliable client event ClientFadeOutMusicTrack(
	SeqAct_CrossFadeMusicTracks MusicAction,
	float FadeOutTime,
	float FadeOutVolumeLevel
)
{
	if ((MusicAction != None) && (MusicAction.CurrPlayingTrack != None))
	{
		MusicAction.CurrPlayingTrack.FadeOut(FadeOutTime, FadeOutVolumeLevel);
		MusicAction.CurrTrackType = 'None';
	}
}

reliable client event ClientAdjustMusicTrackVolume(
	SeqAct_CrossFadeMusicTracks MusicAction,
	float AdjustVolumeDuration,
	float AdjustVolumeLevel
)
{
	if ((MusicAction != None) && (MusicAction.CurrPlayingTrack != None))
	{
		MusicAction.CurrPlayingTrack.AdjustVolume(AdjustVolumeDuration, AdjustVolumeLevel);
	}
}

simulated function OnDestroy(SeqAct_Destroy Action)
{
	Action.ScriptLog("Cannot use Destroy action on players");
}

exec function ConsoleKey(name Key)
{
	if (LocalPlayer(Player) != None)
	{
		LocalPlayer(Player).ViewportClient.ViewportConsole.InputKey(0, Key, 0);
	}
}

exec function SendToConsole(string Command)
{
	if (LocalPlayer(Player) != None)
	{
		LocalPlayer(Player).ViewportClient.ViewportConsole.ConsoleCommand(Command);
	}
}

final simulated function DrawDebugTextList(Canvas Canvas, float RenderDelta)
{
	local Vector cameraLoc;
	local Vector ScreenLoc;
	local Vector Offset;
	local Rotator cameraRot;
	local int Idx;

	if (DebugTextList.Length == 0)
	{
		return;
	}

	GetPlayerViewPoint(cameraLoc, cameraRot);
	Canvas.SetDrawColor(255, 255, 255);
	Canvas.Font = class'Engine'.static.GetSmallFont();

	for (Idx = 0; Idx < DebugTextList.Length; Idx++)
	{
		if (DebugTextList[Idx].SrcActor == None)
		{
			DebugTextList.Remove(Idx--, 1);
			continue;
		}
		if (DebugTextList[Idx].TimeRemaining != -1.0)
		{
			DebugTextList[Idx].TimeRemaining -= RenderDelta;
			if (DebugTextList[Idx].TimeRemaining <= 0.0)
			{
				DebugTextList.Remove(Idx--, 1);
				continue;
			}
		}
		Offset = VLerp(DebugTextList[Idx].SrcActorOffset, DebugTextList[Idx].SrcActorDesiredOffset,
			1.0 - DebugTextList[Idx].TimeRemaining / DebugTextList[Idx].Duration);
		ScreenLoc = Canvas.Project(DebugTextList[Idx].SrcActor.Location + (Offset >> cameraRot));
		Canvas.SetPos(ScreenLoc.X, ScreenLoc.Y);
		Canvas.DrawColor = DebugTextList[Idx].TextColor;
		Canvas.DrawText(DebugTextList[Idx].DebugText);
	}
}

reliable client final event AddDebugText(
	string DebugText,
	optional Actor SrcActor,
	optional float Duration = -1.0,
	optional Vector Offset,
	optional Vector DesiredOffset,
	optional Color TextColor,
	optional bool bSkipOverwriteCheck
)
{
	local int Idx;

	if ((((int(TextColor.R) == 0) && (int(TextColor.G) == 0)) && (int(TextColor.B) == 0)) && (int(TextColor.A) == 0))
	{
		TextColor.R = 255;
		TextColor.G = 255;
		TextColor.B = 255;
		TextColor.A = 255;
	}
	if (SrcActor == None)
	{
		SrcActor = Pawn;
	}
	if (SrcActor != None)
	{
		if (Len(DebugText) == 0)
		{
			RemoveDebugText(SrcActor);
		}
		else
		{
			if (!bSkipOverwriteCheck)
			{
				Idx = DebugTextList.Find('SrcActor', SrcActor);
				if (Idx == -1)
				{
					Idx = DebugTextList.Length;
					DebugTextList.Length = (Idx + 1);
				}
			}
			else
			{
				Idx = DebugTextList.Length;
				DebugTextList.Length = (Idx + 1);
			}
			DebugTextList[Idx].SrcActor = SrcActor;
			DebugTextList[Idx].SrcActorOffset = Offset;
			DebugTextList[Idx].SrcActorDesiredOffset = DesiredOffset;
			DebugTextList[Idx].DebugText = DebugText;
			DebugTextList[Idx].TimeRemaining = Duration;
			DebugTextList[Idx].Duration = Duration;
			DebugTextList[Idx].TextColor = TextColor;
		}
	}
}

reliable client final event RemoveDebugText(Actor SrcActor)
{
	local int Idx;

	Idx = DebugTextList.Find('SrcActor', SrcActor);
	if (Idx != -1)
	{
		DebugTextList.Remove(Idx, 1);
	}
}

function EnableDebugCamera()
{
	local Player P;
	local Vector eyeLoc;
	local Rotator eyeRot;

	P = self.Player;
	if (((P != None) && (Pawn != None)) && self.IsLocalPlayerController())
	{
		if (DebugCameraControllerRef == None)
		{
			DebugCameraControllerRef = Spawn(DebugCameraControllerClass);
		}
		DebugCameraControllerRef.OryginalPlayer = P;
		DebugCameraControllerRef.OryginalControllerRef = self;
		GetPlayerViewPoint(eyeLoc, eyeRot);
		DebugCameraControllerRef.SetLocation(eyeLoc);
		DebugCameraControllerRef.SetRotation(eyeRot);
		DebugCameraControllerRef.PlayerCamera.SetFOV(GetFOVAngle());
		DebugCameraControllerRef.PlayerCamera.UpdateCamera(0.0);
		P.SwitchController(DebugCameraControllerRef);
		DebugCameraControllerRef.OnActivate(self);
	}
}

reliable client function ClientRegisterHostStatGuid(string StatGuid)
{
	if ((OnlineSub != None) && (OnlineSub.StatsInterface != None))
	{
		OnlineSub.StatsInterface.AddRegisterHostStatGuidCompleteDelegate(OnRegisterHostStatGuidComplete);
		if (OnlineSub.StatsInterface.RegisterHostStatGuid(StatGuid) == false)
		{
			OnRegisterHostStatGuidComplete(false);
		}
	}
}

function OnRegisterHostStatGuidComplete(bool bWasSuccessful)
{
	local string StatGuid;

	OnlineSub.StatsInterface.ClearRegisterHostStatGuidCompleteDelegateDelegate(OnRegisterHostStatGuidComplete);
	if (bWasSuccessful)
	{
		StatGuid = OnlineSub.StatsInterface.GetClientStatGuid();
		ServerRegisterClientStatGuid(StatGuid);
	}
}

reliable server function ServerRegisterClientStatGuid(string StatGuid)
{
	if ((OnlineSub != None) && (OnlineSub.StatsInterface != None))
	{
		OnlineSub.StatsInterface.RegisterStatGuid(PlayerReplicationInfo.UniqueId, StatGuid);
	}
}

function bool CanViewUserCreatedContent()
{
	local LocalPlayer LocPlayer;

	LocPlayer = LocalPlayer(Player);
	if (((LocPlayer != None) && (OnlineSub != None)) && (OnlineSub.PlayerInterface != None))
	{
		return int(OnlineSub.PlayerInterface.CanDownloadUserContent(byte(LocPlayer.ControllerId))) == 2;
	}
	return true;
}

function IncrementNumberOfMatchesPlayed()
{
	PlayerReplicationInfo.AutomatedTestingData.NumberOfMatchesPlayed++;
}

event SoakPause(Pawn P)
{
	SetViewTarget(P);
	SetPause(true);
	myHUD.bShowDebugInfo = true;
}

exec function PathStep(optional int Cnt)
{
	Pawn.IncrementPathStep(Max(1, Cnt), myHUD.Canvas);
}

exec function PathChild(optional int Cnt)
{
	Pawn.IncrementPathChild(Max(1, Cnt), myHUD.Canvas);
}

exec function PathClear()
{
	Pawn.ClearPathStep();
}

defaultproperties
{
	Begin Object Name=Sprite
	End Object

	Begin Object Class=CylinderComponent Name=CollisionCylinder
	End Object

	CameraClass=class'Camera'
	DebugCameraControllerClass=class'DebugCameraController'
	PlayerOwnerDataStoreClass=class'PlayerOwnerDataStore'
	bDynamicNetSpeed=True
	bIsUsingStreamingVolumes=True
	bLogHearSoundOverflow=True
	bCheckRelevancyThroughPortals=True
	MaxResponseTime=0.125
	FOVAngle=85
	DesiredFOV=85
	DefaultFOV=85
	LODDistanceFactor=1
	SavedMoveClass=class'SavedMove'
	DynamicPingThreshold=400
	LastSpeedHackLog=-100
	ProgressTimeOut=8
	QuickSaveString="Quick Saving"
	NoPauseMessage="Game is not pauseable"
	ViewingFrom="Now viewing from"
	OwnCamera="Now viewing from own camera"
	CheatClass=class'CheatManager'
	InputClass=class'PlayerInput'
	CylinderComponent=CollisionCylinder
	ForceFeedbackManagerClassName="WinDrv.XnaForceFeedbackManager"
	InteractDistance=512
	SpectatorCameraSpeed=600
	MinRespawnDelay=1
	MaxConcurrentHearSounds=64
	bIsPlayer=True
	bCanDoSpecial=True
	Components(0)=Sprite
	Components(1)=CollisionCylinder
	NetPriority=3
	CollisionComponent=CollisionCylinder
}
