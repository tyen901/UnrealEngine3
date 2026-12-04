class WorldInfo extends ZoneInfo
	native(GameEngine)
	config(Game)
	nativereplication
	notplaceable
	hidecategories(Actor, Advanced, Display, Events, Object, Attachment)
	dependson(PostProcessVolume, ReverbVolume, MusicTrackDataStructures, Scene);

cpptext
{
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent);
	virtual void PostLoad();
	void LoadSecondaryLevels();
	INT* GetOptimizedRepList(BYTE* InDefault, FPropertyRetirement* Retire, INT* Ptr, UPackageMap* Map, UActorChannel* Channel);
#if WITH_EDITOR
	virtual void CheckForErrors();
#endif
	void SetZone(UBOOL bTest, UBOOL bForceRefresh);
	void SetVolumes();
	virtual void SetVolumes(const TArray<class AVolume*>& Volumes);
	APhysicsVolume* GetDefaultPhysicsVolume();
	APhysicsVolume* GetPhysicsVolume(const FVector& Loc, AActor* A, UBOOL bUseTouch);
	FLOAT GetRBGravityZ();
	APostProcessVolume* GetPostProcessSettings(const FVector& ViewLocation, UBOOL bUseVolumes, FPostProcessSettings& OutPostProcessSettings);
	AReverbVolume* GetReverbSettings(const FVector& ViewLocation, UBOOL bUseVolumes, FReverbSettings* OutSettings);
	APortalVolume* GetPortalVolume(const FVector& Location);
	FVector RemapLocationThroughPortals(const FVector& SourceLocation, const FVector& ListenerLocation);
	void SetMapNeedsLightingFullyRebuilt(UBOOL bInMapNeedsLightingFullyRebuild);
	UBOOL IsMenuLevel(FString MapName=TEXT(""));
}

enum ENetMode
{
	NM_Standalone,
	NM_DedicatedServer,
	NM_ListenServer,
	NM_Client
};

struct native NetViewer
{
	var PlayerController InViewer;
	var Actor Viewer;
	var vector ViewLocation;
	var vector ViewDir;

	cppstruct
	{
		FNetViewer(UNetConnection* InConnection, FLOAT DeltaSeconds);
	}
};

struct native CompartmentRunList
{
	var() editconst bool RigidBody;
	var() editconst bool Fluid;
	var() editconst bool Cloth;
	var() editconst bool SoftBody;

	structdefaultproperties
	{
		RigidBody=True
		Fluid=True
		Cloth=True
		SoftBody=True
	}
};

struct native PhysXTiming
{
	var() bool bFixedTimeStep;
	var() float TimeStep;
	var() int MaxSubSteps;

	structdefaultproperties
	{
		bFixedTimeStep=False
		TimeStep=0.02
		MaxSubSteps=5
	}
};

struct native PhysXSceneTimings
{
	var() editinline PhysXTiming PrimarySceneTiming;
	var() editinline PhysXTiming CompartmentTimingRigidBody;
	var() editinline PhysXTiming CompartmentTimingFluid;
	var() editinline PhysXTiming CompartmentTimingCloth;
	var() editinline PhysXTiming CompartmentTimingSoftBody;

	structdefaultproperties
	{
		CompartmentTimingRigidBody=(MaxSubSteps=2)
		CompartmentTimingFluid=(MaxSubSteps=1)
		CompartmentTimingCloth=(bFixedTimeStep=True,MaxSubSteps=2)
		CompartmentTimingSoftBody=(bFixedTimeStep=True,MaxSubSteps=2)
	}
};

struct native PhysXEmitterVerticalProperties
{
	var() bool bDisableLod;
	var() int ParticlesLodMin;
	var() int ParticlesLodMax;
	var() int PacketsPerPhysXParticleSystemMax;
	var() bool bApplyCylindricalPacketCulling;
	var() float SpawnLodVsFifoBias;

	structdefaultproperties
	{
		bDisableLod=True
		ParticlesLodMin=0
		ParticlesLodMax=15000
		PacketsPerPhysXParticleSystemMax=500
		bApplyCylindricalPacketCulling=True
		SpawnLodVsFifoBias=1.0
	}
};

struct native PhysXVerticalProperties
{
	var() editinline PhysXEmitterVerticalProperties Emitters;
};

enum EConsoleType
{
	CONSOLE_Any,
	CONSOLE_Xbox360,
	CONSOLE_PS3
};

var(Baker) bool UsePhotonMap;
var(Baker) bool UseIBL;
var transient bool bReloadScriptLevels;
var transient bool bReloadScriptLevelsDone;
var bool bRemoveRebuildLighting;
var bool bEnableUIPostProcessing;
var bool bMapNeedsLightingFullyRebuilt;
var bool bMapHasPathingErrors;
var bool bRequestedBlockOnAsyncLoading;
var bool bBegunPlay;
var bool bPlayersOnly;
var transient bool bDropDetail;
var transient bool bAggressiveLOD;
var bool bStartup;
var bool bPathsRebuilt;
var bool bHasPathNodes;
var transient bool bUseConsoleInput;
var() bool bNoDefaultInventoryForPlayer;
var() bool bNoPathWarnings;
var bool bHighPriorityLoading;
var bool bHighPriorityLoadingLocal;
var(Physics) editconst bool bPrimarySceneHW;
var(Physics) bool bSupportDoubleBufferedPhysics;
var(Baker) vector SkyColor;
var(Baker) string IBLFileName;
var(Baker) float IBLIntensity;
var(Baker) Vector2D CameraResolution;
var() config PostProcessVolume.PostProcessSettings DefaultPostProcessSettings;
var() PostProcessVolume.TdPostProcessModifier DefaultPostProcessSettingsModifierXbox360;
var() PostProcessVolume.TdPostProcessModifier DefaultPostProcessSettingsModifierPS3;
var() PostProcessVolume.TdPostProcessModifier DefaultPostProcessSettingsModifierPC;
var() config float SquintModeKernelSize;
var const transient noimport PostProcessVolume HighestPriorityPostProcessVolume;
var() config ReverbVolume.ReverbSettings DefaultReverbSettings;
var const transient noimport ReverbVolume HighestPriorityReverbVolume;
var const transient noimport array<PortalVolume> PortalVolumes;
var() const editconst editinline array<LevelStreaming> StreamingLevels;
var(Editor) BookMark BookMarks[10];
var(Editor) editinline array<ClipPadEntry> ClipPadEntries;
var float TimeDilation;
var float DemoPlayTimeDilation;
var float TimeSeconds;
var float RealTimeSeconds;
var float AudioTimeSeconds;
var const transient float DeltaSeconds;
var float TdTimeDilation;
var const transient float SavedDeltaSeconds;
var float PauseDelay;
var float RealTimeToUnPause;
var PlayerReplicationInfo Pauser;
var string VisibleGroups;
var transient string SelectedGroups;
var Texture2D DefaultTexture;
var Texture2D WireframeTexture;
var Texture2D WhiteSquareTexture;
var Texture2D LargeVertex;
var Texture2D BSPVertex;
var() TextureCube CubeMapOverride;
var() float PointLightRadiusGlobalModifyer;
var array<string> DeferredExecs;
var transient GameReplicationInfo GRI;
var ENetMode NetMode;
var string ComputerName;
var string EngineVersion;
var string MinNetVersion;
var GameInfo Game;
var() float StallZ;
var transient float WorldGravityZ;
var globalconfig const float DefaultGravityZ;
var() float GlobalGravityZ;
var globalconfig float RBPhysicsGravityScaling;
var const transient NavigationPoint NavigationPointList;
var const Controller ControllerList;
var const Pawn PawnList;
var const transient CoverLink CoverList;
var float MoveRepSize;
var const array<NetViewer> ReplicationViewers;
var string NextURL;
var float NextSwitchCountdown;
var() int PackedLightAndShadowMapTextureSize;
var() vector DefaultColorScale;
var() array<class<GameInfo>> GameTypesSupportedOnThisMap;
var const transient array<name> PreparingLevelNames;
var const transient array<name> CommittedLevelNames;
var SeqAct_CrossFadeMusicTracks LastMusicAction;
var MusicTrackDataStructures.MusicTrackStruct LastMusicTrack;
var() const localized string Title;
var() string Author;
var() editinline export MapInfo MyMapInfo;
var globalconfig string EmitterPoolClassPath;
var EmitterPool MyEmitterPool;
var globalconfig string DecalManagerClassPath;
var DecalManager MyDecalManager;
var(Physics) float MaxPhysicsDeltaTime;
var(Physics) editinline PhysXSceneTimings PhysicsTimings;
var(Physics) editconst array<CompartmentRunList> CompartmentRunFrames;
var PhysicsLODVerticalEmitter EmitterVertical;
var(Physics) editinline PhysXVerticalProperties VerticalProperties;

replication
{
	if (bNetDirty && Role == ROLE_Authority)
		Pauser, TimeDilation, WorldGravityZ, bHighPriorityLoading;
}

native virtual function PostProcessVolume.PostProcessSettings GetModifiedPostProcessSettings();
final function SetSceneExposureReset(bool B)
{
	DefaultPostProcessSettings.Scene_ExposureReset = B;
}

final function bool IsServer()
{
	return NetMode == NM_DedicatedServer || NetMode == NM_ListenServer;
}

native virtual function float GetGravityZ();
final native function Sequence GetGameSequence() const;
final native function SetLevelRBGravity(vector NewGrav);
simulated native virtual function string GetLocalURL() const;
final simulated native static function bool IsDemoBuild() const;
final simulated native static function bool IsConsoleBuild(optional EConsoleType ConsoleType) const;
final simulated native static function bool IsPlayInEditor() const;
final simulated native function ForceGarbageCollection(optional bool bFullPurge);
final simulated native function VerifyNavList();
simulated native virtual function string GetAddressURL() const;
simulated function class<GameInfo> GetGameClass()
{
	if (WorldInfo.Game != None)
	{
		return WorldInfo.Game.Class;
	}

	if (GRI != None && GRI.GameClass != None)
	{
		return GRI.GameClass;
	}

	return None;
}

simulated function bool IsLOIEnabled()
{
	local class<GameInfo> GameClass;

	GameClass = GetGameClass();
	if (GameClass != None)
	{
		return GameClass.default.bEnableLOI;
	}

	return true;
}

event ServerTravel(string URL, optional bool bAbsolute)
{
	if (InStr(URL, "%") >= 0)
	{
		return;
	}

	if (InStr(URL, ":") >= 0 || InStr(URL, "/") >= 0 || InStr(URL, "\\") >= 0)
	{
		return;
	}

	if (Game != None && Game.bHasNetworkError)
	{
		return;
	}

	if (NextURL == "" && !IsInSeamlessTravel())
	{
		NextURL = URL;
		if (Game != None)
		{
			Game.ProcessServerTravel(URL, bAbsolute);
		}
		else
		{
			NextSwitchCountdown = 0.0;
		}
	}
}

function ThisIsNeverExecuted(DefaultPhysicsVolume P)
{
	P = None;
}

simulated function PreBeginPlay()
{
	local class<EmitterPool> PoolClass;
	local class<DecalManager> DecalManagerClass;

	Super.PreBeginPlay();

	if (WorldInfo.NetMode != NM_DedicatedServer)
	{
		if (EmitterPoolClassPath != "")
		{
			PoolClass = class<EmitterPool>(DynamicLoadObject(EmitterPoolClassPath, class'Class'));
			if (PoolClass != None)
			{
				MyEmitterPool = Spawn(PoolClass, self,, vect(0,0,0), rot(0,0,0));
			}
		}

		if (DecalManagerClassPath != "")
		{
			DecalManagerClass = class<DecalManager>(DynamicLoadObject(DecalManagerClassPath, class'Class'));
			if (DecalManagerClass != None)
			{
				MyDecalManager = Spawn(DecalManagerClass, self,, vect(0,0,0), rot(0,0,0));
			}
		}
	}
}

simulated function PostBeginPlay()
{
	Super.PostBeginPlay();

	if (IsConsoleBuild())
	{
		bUseConsoleInput = true;
	}
}

function Reset()
{
	Super.Reset();
}

final iterator native function AllNavigationPoints(class<NavigationPoint> BaseClass, out NavigationPoint N);
final iterator native function RadiusNavigationPoints(class<NavigationPoint> BaseClass, out NavigationPoint N, vector Point, float Radius);
final native noexport function NavigationPointCheck(vector Point, vector Extent, optional out array<NavigationPoint> Navs, optional out array<ReachSpec> Specs);
final iterator native function AllControllers(class<Controller> BaseClass, out Controller C);
final iterator native function AllPawns(class<Pawn> BaseClass, out Pawn P, optional Vector TestLocation, optional float TestRadius);
final native function NotifyMatchStarted(optional bool bShouldActivateLevelStartupEvents, optional bool bShouldActivateLevelBeginningEvents, optional bool bShouldActivateLevelLoadedEvents);
final native function PrepareMapChange(const out array<name> LevelNames);
final native function bool IsPreparingMapChange();
final native function bool IsMapChangeReady();
final native function CommitMapChange(optional bool bShouldSkipLevelStartupEvent, optional bool bShouldSkipLevelBeginningEvent);
final native function SeamlessTravel(string URL, optional bool bAbsolute, optional init Guid MapPackageGuid);
final native function bool IsInSeamlessTravel();
final native function SetSeamlessTravelMidpointPause(bool bNowPaused);
final native function MapInfo GetMapInfo();
final native function SetMapInfo(MapInfo NewMapInfo);
final native function string GetMapName(optional bool bIncludePrefix);
final native function Scene.EDetailMode GetDetailMode();
final native function bool IsRecordingDemo();
final native function bool IsPlayingDemo();
native virtual function DoMemoryTracking();

`define NeutralWorldPostProcessModifier (Curves=(\
	Ms[0]=(X=1,Y=1,Z=1),Ms[1]=(X=1,Y=1,Z=1),Ms[2]=(X=1,Y=1,Z=1),Ms[3]=(X=1,Y=1,Z=1),\
	Ms[4]=(X=1,Y=1,Z=1),Ms[5]=(X=1,Y=1,Z=1),Ms[6]=(X=1,Y=1,Z=1),Ms[7]=(X=1,Y=1,Z=1),\
	Ms[8]=(X=1,Y=1,Z=1),Ms[9]=(X=1,Y=1,Z=1),Ms[10]=(X=1,Y=1,Z=1),Ms[11]=(X=1,Y=1,Z=1),\
	Ms[12]=(X=1,Y=1,Z=1),Ms[13]=(X=1,Y=1,Z=1),Ms[14]=(X=1,Y=1,Z=1),Ms[15]=(X=1,Y=1,Z=1)))

defaultproperties
{
	IBLIntensity=1
	CameraResolution=(X=320,Y=240)
	DefaultPostProcessSettingsModifierXbox360=`NeutralWorldPostProcessModifier
	DefaultPostProcessSettingsModifierPS3=`NeutralWorldPostProcessModifier
	DefaultPostProcessSettingsModifierPC=`NeutralWorldPostProcessModifier
	SquintModeKernelSize=128
	TimeDilation=1
	DemoPlayTimeDilation=1
	TdTimeDilation=1
	VisibleGroups="None"
	DefaultTexture=Texture2D'EngineResources.DefaultTexture'
	WhiteSquareTexture=Texture2D'EngineResources.WhiteSquareTexture'
	LargeVertex=Texture2D'EngineResources.LargeVertex'
	BSPVertex=Texture2D'EngineResources.BSPVertex'
	PointLightRadiusGlobalModifyer=1
	StallZ=1000000
	DefaultGravityZ=-800
	RBPhysicsGravityScaling=1
	MoveRepSize=42
	PackedLightAndShadowMapTextureSize=1024
	DefaultColorScale=(X=1,Y=1,Z=1)
	EmitterPoolClassPath="TdGame.TdEmitterPool"
	DecalManagerClassPath="Engine.DecalManager"
	MaxPhysicsDeltaTime=0.333333343
	Begin Object Class=PhysicsLODVerticalEmitter Name=PhysicsLODVerticalEmitter0
	End Object
	EmitterVertical=PhysicsLODVerticalEmitter0
	bWorldGeometry=True
	bAlwaysRelevant=True
	bBlockActors=True
	bHiddenEd=True
	Components.Remove(Sprite)
	RemoteRole=ROLE_SimulatedProxy
}
