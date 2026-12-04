// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class Controller extends Actor
	native(Controller)
	nativereplication
	abstract
	hidecategories(Navigation);

const LATENT_MOVETOWARD = 503;

struct native VisiblePortalInfo
{
	var Actor Source;
	var Actor Destination;

	structcpptext
	{
		FVisiblePortalInfo()
		{}
		FVisiblePortalInfo(EEventParm)
		{
			appMemzero(this, sizeof(FVisiblePortalInfo));
		}
		FVisiblePortalInfo(AActor* InSource, AActor* InDest)
		: Source(InSource), Destination(InDest)
		{}

		UBOOL operator==(const FVisiblePortalInfo& Other)
		{
			return Other.Source == Source && Other.Destination == Destination;
		}
	}
};

var Pawn Pawn;
var repnotify PlayerReplicationInfo PlayerReplicationInfo;
var const int PlayerNum;
var const Controller NextController;
var bool bIsPlayer, bGodMode, bAffectedByHitEffects, bSoaking;
var bool bSlowerZAcquire, bForceStrafe, bNotifyPostLanded, bNotifyApex;
var bool bAdvancedTactics, bCanDoSpecial, bAdjusting, bPreparingMove, bIgnoreMovementFocus;
var const bool bLOSflag;
var bool bUsePlayerHearing, bNotifyFallingHitWall, bForceDesiredRotation, bPreciseDestination, bSeeFriendly, bUsingPathLanes;
var input byte bFire;
var float MinHitWall, MoveTimer;
var Actor MoveTarget;
var Vector Destination, FocalPoint;
var Actor Focus, GoalList[4];
var Vector AdjustLoc;
var NavigationPoint StartSpot;
var array<NavigationPoint> RouteCache;
var ReachSpec CurrentPath, NextRoutePath;
var Vector CurrentPathDir;
var Actor RouteGoal;
var float RouteDist, LastRouteFind;
var InterpActor PendingMover;
var float GroundPitchTime;
var Vector ViewX, ViewY, ViewZ;
var Pawn ShotTarget;
var const Actor LastFailedReach;
var const float FailedReachTime;
var const Vector FailedReachLocation;
var float SightCounter, RespawnPredictionTime, InUseNodeCostMultiplier;
var int HighJumpNodeCostModifier;
var Pawn Enemy;
var deprecated Actor Target;
var array<VisiblePortalInfo> VisiblePortals;
var float LaneOffset;
var const Rotator OldBasedRotation;
var int currentLaneSlot, pathMatesCount;

replication
{
	if (bNetDirty && Role == ROLE_Authority)
		PlayerReplicationInfo, Pawn;
}

native function bool IsLocalPlayerController();

native function RouteCache_Empty();

native function RouteCache_AddItem(NavigationPoint Nav);

native function RouteCache_InsertItem(NavigationPoint Nav, optional int Idx);

native function RouteCache_RemoveItem(NavigationPoint Nav);

native function RouteCache_RemoveIndex(int InIndex, optional int Count);

event PostBeginPlay()
{
	Super.PostBeginPlay();
	if (!bDeleteMe && bIsPlayer && WorldInfo.NetMode != NM_Client)
	{
		InitPlayerReplicationInfo();
	}
	SightCounter = 0.2 * FRand();
}

function Reset()
{
	Super.Reset();
	Enemy = None;
	StartSpot = None;
	bAdjusting = false;
	bPreparingMove = false;
	MoveTimer = -1.0;
	MoveTarget = None;
	CurrentPath = None;
	RouteGoal = None;
}

reliable client function ClientSetLocation(Vector NewLocation, Rotator NewRotation)
{
	SetRotation(NewRotation);
	if (Pawn != None)
	{
		if (Rotation.Pitch > Pawn.MaxPitchLimit && Rotation.Pitch < 65536 - Pawn.MaxPitchLimit)
		{
			if (Rotation.Pitch < 32768)
			{
				NewRotation.Pitch = Pawn.MaxPitchLimit;
			}
			else
			{
				NewRotation.Pitch = 65536 - Pawn.MaxPitchLimit;
			}
		}
		NewRotation.Roll = 0;
		Pawn.SetRotation(NewRotation);
		Pawn.SetLocation(NewLocation);
	}
}

reliable client function ClientSetRotation(Rotator NewRotation, optional bool bResetCamera)
{
	SetRotation(NewRotation);
	if (Pawn != None)
	{
		NewRotation.Pitch = 0;
		NewRotation.Roll = 0;
		Pawn.SetRotation(NewRotation);
	}
}

simulated event ReplicatedEvent(name VarName)
{
	if (VarName == 'PlayerReplicationInfo')
	{
		if (PlayerReplicationInfo != None)
		{
			PlayerReplicationInfo.ClientInitialize(self);
		}
	}
	else
	{
		Super.ReplicatedEvent(VarName);
	}
}

function OnPossess(SeqAct_Possess inAction)
{
	local Pawn OldPawn;
	local Vehicle V;

	V = Vehicle(Pawn);
	if (inAction.bTryToLeaveVehicle && (V != None))
	{
		V.DriverLeave(true);
	}
	if (inAction.PawnToPossess != None)
	{
		V = Vehicle(inAction.PawnToPossess);
		if (Pawn != None && V != None)
		{
			V.TryToDrive(Pawn);
		}
		else
		{
			OldPawn = Pawn;
			UnPossess();
			Possess(inAction.PawnToPossess, false);
			if (inAction.bKillOldPawn && (OldPawn != None))
			{
				OldPawn.Destroy();
			}
		}
	}
}

event Possess(Pawn inPawn, bool bVehicleTransition)
{
	if (inPawn.Controller != None)
	{
		inPawn.Controller.UnPossess();
	}
	inPawn.PossessedBy(self, bVehicleTransition);
	Pawn = inPawn;
	if (PlayerReplicationInfo != None)
	{
		UpdateSex();
	}
	FocalPoint = Pawn.Location + 512 * vector(Pawn.Rotation);
	Restart(bVehicleTransition);
	if (Pawn.Weapon == None)
	{
		ClientSwitchToBestWeapon();
	}
}

function UpdateSex()
{
	if ((Vehicle(Pawn) != None) && (Vehicle(Pawn).Driver != None))
	{
		PlayerReplicationInfo.bIsFemale = Vehicle(Pawn).Driver.bIsFemale;
	}
	else
	{
		PlayerReplicationInfo.bIsFemale = Pawn.bIsFemale;
	}
}

event UnPossess()
{
	if (Pawn != None)
	{
		Pawn.UnPossessed();
		Pawn = None;
	}
}

function PawnDied(Pawn inPawn)
{
	local int Idx;

	if (inPawn != Pawn)
	{
		return;
	}
	TriggerEventClass(class'SeqEvent_Death', self);
	for (Idx = 0; Idx < LatentActions.Length; Idx++)
	{
		if (LatentActions[Idx] != None)
		{
			LatentActions[Idx].AbortFor(self);
		}
	}
	LatentActions.Length = 0;
	if (Pawn != None)
	{
		SetLocation(Pawn.Location);
		Pawn.UnPossessed();
	}
	Pawn = None;
	if (bIsPlayer)
	{
		if (!GamePlayEndedState())
		{
			GotoState('Dead');
		}
	}
	else
	{
		Destroy();
	}
}

function bool GamePlayEndedState()
{
	return false;
}

event NotifyPostLanded();

event Destroyed()
{
	if (Role == ROLE_Authority)
	{
		if (bIsPlayer && (WorldInfo.Game != None))
		{
			WorldInfo.Game.Logout(self);
		}
		if (PlayerReplicationInfo != None)
		{
			if (!PlayerReplicationInfo.bOnlySpectator && PlayerReplicationInfo.Team != None)
			{
				PlayerReplicationInfo.Team.RemoveFromTeam(self);
			}
			CleanupPRI();
		}
	}
	Super.Destroyed();
}

function CleanupPRI()
{
	PlayerReplicationInfo.Destroy();
	PlayerReplicationInfo = None;
}

function Restart(bool bVehicleTransition)
{
	Pawn.Restart();
	if (!bVehicleTransition)
	{
		Enemy = None;
	}
}

native final function bool BeyondFogDistance(Vector ViewPoint, Vector OtherPoint);

function EnemyJustTeleported()
{
	LineOfSightTo(Enemy);
}

function NotifyTakeHit(
	Controller InstigatedBy,
	Vector HitLocation,
	int Damage,
	class<DamageType> DamageType,
	Vector Momentum
);

function InitPlayerReplicationInfo()
{
	PlayerReplicationInfo = Spawn(WorldInfo.Game.PlayerReplicationInfoClass, self,, vect(0,0,0), rot(0,0,0));
	if (PlayerReplicationInfo.PlayerName == "")
	{
		PlayerReplicationInfo.SetPlayerName(class'GameInfo'.default.DefaultPlayerName);
	}
}

native simulated function byte GetTeamNum();

reliable server function ServerRestartPlayer()
{
	if (WorldInfo.NetMode != NM_Client && Pawn != None)
	{
		ServerGivePawn();
	}
}

function ServerGivePawn();

function SetCharacter(string inCharacter);

function GameHasEnded(optional Actor EndGameFocus, optional bool bIsWinner)
{
	GotoState('RoundEnded');
}

function NotifyKilled(Controller Killer, Controller Killed, Pawn KilledPawn)
{
	if (Pawn != None)
	{
		Pawn.TriggerEventClass(class'SeqEvent_SeeDeath', KilledPawn);
	}
	if (Enemy == KilledPawn)
	{
		Enemy = None;
	}
}

function NotifyProjLanded(Projectile Proj)
{
	if (Proj != None && Pawn != None)
	{
		Pawn.TriggerEventClass(class'SeqEvent_ProjectileLanded', Proj);
	}
}

function WarnProjExplode(Projectile Proj);

event float RatePickup(Actor PickupHolder, class<Inventory> inPickup);

function bool FireWeaponAt(Actor inActor);

event StopFiring()
{
	bFire = 0;
	if (Pawn != None)
	{
		Pawn.StopFiring();
	}
}

function RoundHasEnded(optional Actor EndRoundFocus)
{
	GotoState('RoundEnded');
}

function HandlePickup(Inventory Inv);

function Rotator GetAdjustedAimFor(Weapon W, Vector StartFireLoc)
{
	if (Pawn != None)
	{
		return Pawn.GetBaseAimRotation();
	}
	return Rotation;
}

function InstantWarnTarget(Actor InTarget, Weapon FiredWeapon, Vector FireDir)
{
	local Pawn P;

	P = Pawn(InTarget);
	if (P != None && P.Controller != None)
	{
		P.Controller.ReceiveWarning(Pawn, -1.0, FireDir);
	}
}

function CheckNearMiss(Pawn Shooter, Weapon W, Vector WeapLoc, Vector LineDir, Vector HitLocation);

function ReceiveWarning(Pawn Shooter, float projSpeed, Vector FireDir);

function ReceiveProjectileWarning(Projectile Proj);

exec function SwitchToBestWeapon(optional bool bForceNewWeapon)
{
	if (Pawn == None || Pawn.InvManager == None)
	{
		return;
	}
	Pawn.InvManager.SwitchToBestWeapon(bForceNewWeapon);
}

reliable client function ClientSwitchToBestWeapon(optional bool bForceNewWeapon)
{
	SwitchToBestWeapon(bForceNewWeapon);
}

reliable client function ClientSetWeapon(class<Weapon> WeaponClass)
{
	local Inventory Inv;

	if (Pawn == None)
	{
		return;
	}
	Inv = Pawn.FindInventoryType(WeaponClass);
	if (Weapon(Inv) != None)
	{
		Pawn.SetActiveWeapon(Weapon(Inv));
	}
}

function NotifyChangedWeapon(Weapon PrevWeapon, Weapon NewWeapon);

native(514) final function bool LineOfSightTo(
	Actor Other,
	optional Vector chkLocation,
	optional bool bTryAlternateTargetLoc
);

native(533) final function bool CanSee(Pawn Other);

native(537) final function bool CanSeeByPoints(Vector ViewLocation, Vector TestLocation, Rotator ViewRotation);

native(531) final function Pawn PickTarget(
	class<Pawn> TargetClass,
	out float bestAim,
	out float bestDist,
	Vector FireDir,
	Vector projStart,
	float MaxRange
);

event HearNoise(float Loudness, Actor NoiseMaker, optional name NoiseType);

event SeePlayer(Pawn Seen);

event SeeMonster(Pawn Seen);

event EnemyNotVisible();

native(500) final latent function MoveTo(Vector NewDestination, optional Actor ViewFocus, optional bool bShouldWalk);

native(502) final latent function MoveToward(
	Actor NewTarget,
	optional Actor ViewFocus,
	optional float DestinationOffset,
	optional bool bUseStrafing,
	optional bool bShouldWalk
);

event SetupSpecialPathAbilities();

native(508) final latent function FinishRotation();

native(518) final function Actor FindPathTo(Vector aPoint, optional int MaxPathLength, optional bool bReturnPartial);

native(517) final function Actor FindPathToward(
	Actor anActor,
	optional bool bWeightDetours,
	optional int MaxPathLength,
	optional bool bReturnPartial
);

native final function Actor FindPathTowardNearest(
	class<NavigationPoint> GoalClass,
	optional bool bWeightDetours,
	optional int MaxPathLength,
	optional bool bReturnPartial
);

native(525) final function NavigationPoint FindRandomDest();

native final function Actor FindPathToIntercept(
	Pawn P,
	Actor InRouteGoal,
	optional bool bWeightDetours,
	optional int MaxPathLength,
	optional bool bReturnPartial
);

native(521) final function bool PointReachable(Vector aPoint);

native(520) final function bool ActorReachable(Actor anActor);

event MoveUnreachable(Vector AttemptedDest, Actor AttemptedTarget);

native(526) final function bool PickWallAdjust(Vector HitNormal);

native(527) final latent function WaitForLanding(optional float waitDuration);

event LongFall();

native function EndClimbLadder();

event MayFall();

event bool AllowDetourTo(NavigationPoint N)
{
	return true;
}

function WaitForMover(InterpActor M)
{
	PendingMover = M;
	M.bMonitorMover = true;
	bPreparingMove = true;
	Pawn.Acceleration = vect(0,0,0);
}

event bool MoverFinished()
{
	if (Pawn == None || PendingMover.MyMarker == None || PendingMover.MyMarker.ProceedWithMove(Pawn))
	{
		PendingMover = None;
		bPreparingMove = false;
		return true;
	}
	return false;
}

function UnderLift(LiftCenter Lift);

event bool HandlePathObstruction(Actor BlockedBy);

simulated event GetPlayerViewPoint(out Vector out_Location, out Rotator out_Rotation)
{
	out_Location = Location;
	out_Rotation = Rotation;
}

simulated event GetActorEyesViewPoint(out Vector out_Location, out Rotator out_Rotation)
{
	if (Pawn != None)
	{
		Pawn.GetActorEyesViewPoint(out_Location, out_Rotation);
	}
	else
	{
		out_Location = Location;
		out_Rotation = Rotation;
	}
}

simulated function bool IsAimingAt(Actor ATarget, float Epsilon)
{
	local Vector Loc;
	local Rotator Rot;

	GetPlayerViewPoint(Loc, Rot);
	return (Normal(ATarget.Location - Loc) dot vector(Rot)) >= Epsilon;
}

simulated function bool LandingShake()
{
	return false;
}

event NotifyPhysicsVolumeChange(PhysicsVolume NewVolume);

event bool NotifyHeadVolumeChange(PhysicsVolume NewVolume);

event bool NotifyLanded(Vector HitNormal, Actor FloorActor);

event bool NotifyHitWall(Vector HitNormal, Actor Wall);

event NotifyFallingHitWall(Vector HitNormal, Actor Wall);

event bool NotifyBump(Actor Other, Vector HitNormal);

event NotifyJumpApex();

event NotifyMissedJump();

native final function bool InLatentExecution(int LatentActionNumber);

native final function StopLatentExecution();

simulated function DisplayDebug(HUD HUD, out float out_YL, out float out_YPos)
{
	local Canvas Canvas;

	Canvas = HUD.Canvas;
	if (Pawn == None)
	{
		if (PlayerReplicationInfo == None)
		{
			Canvas.DrawText("NO PLAYERREPLICATIONINFO", false);
		}
		else
		{
			PlayerReplicationInfo.DisplayDebug(HUD, out_YL, out_YPos);
		}
		out_YPos += out_YL;
		Canvas.SetPos(4.0, out_YPos);
		Super.DisplayDebug(HUD, out_YL, out_YPos);
		return;
	}
	Canvas.SetDrawColor(255, 0, 0);
	Canvas.DrawText("CONTROLLER " $ GetItemName(string(self)) $ " Pawn " $ GetItemName(string(Pawn)));
	out_YPos += out_YL;
	Canvas.SetPos(4.0, out_YPos);
	Canvas.DrawText(" bPreciseDestination:" @ string(bPreciseDestination));
	out_YPos += out_YL;
	Canvas.SetPos(4.0, out_YPos);
	if (HUD.ShouldDisplayDebug('AI'))
	{
		if (Enemy != None)
		{
			Canvas.DrawText("     STATE: " $ string(GetStateName()) $ " Enemy " $ Enemy.GetHumanReadableName(), false);
		}
		else
		{
			Canvas.DrawText("     STATE: " $ string(GetStateName()) $ " NO Enemy ", false);
		}
		out_YPos += out_YL;
		Canvas.SetPos(4.0, out_YPos);
	}
}

simulated function string GetHumanReadableName()
{
	if (PlayerReplicationInfo != None)
	{
		return PlayerReplicationInfo.PlayerName;
	}
	else
	{
		return GetItemName(string(self));
	}
}

function bool IsDead();

state Dead
{
	ignores SeePlayer, HearNoise, KilledBy, PawnDied;

	function bool IsDead()
	{
		return true;
	}

	reliable server function ServerRestartPlayer()
	{
		if (WorldInfo.NetMode == NM_Client)
		{
			return;
		}
		if (Pawn != None)
		{
			UnPossess();
		}
		WorldInfo.Game.RestartPlayer(self);
	}
}

state RoundEnded
{
	ignores SeePlayer, HearNoise, KilledBy, NotifyBump, HitWall, NotifyPhysicsVolumeChange,
		NotifyHeadVolumeChange, Falling, TakeDamage, ReceiveWarning;

	function bool GamePlayEndedState()
	{
		return true;
	}

	event BeginState(name PreviousStateName)
	{
		if (Pawn != None)
		{
			Pawn.TurnOff();
			StopFiring();
			if (!bIsPlayer)
			{
				Pawn.UnPossessed();
				Pawn = None;
			}
		}
		if (!bIsPlayer)
		{
			Destroy();
		}
	}
}

simulated function OnMakeNoise(SeqAct_MakeNoise Action)
{
	if (Pawn != None)
	{
		Pawn.MakeNoise(Action.Loudness, 'ScriptNoise');
	}
}

simulated function OnTeleport(SeqAct_Teleport Action)
{
	if (Action != None)
	{
		if (Pawn != None)
		{
			Pawn.OnTeleport(Action);
		}
		else
		{
			Super.OnTeleport(Action);
		}
	}
}

function OnToggleGodMode(SeqAct_ToggleGodMode inAction)
{
	if (inAction.InputLinks[0].bHasImpulse)
	{
		bGodMode = true;
	}
	else if (inAction.InputLinks[1].bHasImpulse)
	{
		bGodMode = false;
	}
	else
	{
		bGodMode = !bGodMode;
	}
}

function OnToggleAffectedByHitEffects(SeqAct_ToggleAffectedByHitEffects inAction)
{
	if (inAction.InputLinks[0].bHasImpulse)
	{
		bAffectedByHitEffects = true;
	}
	else if (inAction.InputLinks[1].bHasImpulse)
	{
		bAffectedByHitEffects = false;
	}
	else
	{
		bAffectedByHitEffects = !bAffectedByHitEffects;
	}
}

simulated function NotifyCoverDisabled(CoverLink Link, int SlotIdx);

simulated event NotifyCoverAdjusted();

simulated function bool NotifyCoverClaimViolation(Controller NewClaim, CoverLink Link, int SlotIdx);

simulated function OnCauseDamage(SeqAct_CauseDamage Action)
{
	if (Pawn != None)
	{
		Pawn.OnCauseDamage(Action);
	}
}

function NotifyAddInventory(Inventory NewItem);

simulated function OnToggleHidden(SeqAct_ToggleHidden Action)
{
	if (Pawn != None)
	{
		Pawn.OnToggleHidden(Action);
	}
}

function Controller GetKillerController()
{
	return self;
}

function bool IsSpectating()
{
	return false;
}

event bool IsInCombat();

function Actor GetRouteGoalAfter(int RouteIdx)
{
	if (RouteIdx + 1 < RouteCache.Length)
	{
		return RouteCache[RouteIdx + 1];
	}
	return RouteGoal;
}

event CurrentLevelUnloaded();

function SendMessage(
	PlayerReplicationInfo Recipient,
	name MessageType,
	float Wait,
	optional class<DamageType> DamageType
);

defaultproperties
{
	bAffectedByHitEffects=True
	bSlowerZAcquire=True
	MinHitWall=-1.0
	bHidden=True
	bOnlyRelevantToOwner=True
	bHiddenEd=True

	Begin Object Class=SpriteComponent Name=Sprite
		HiddenGame=True
		AlwaysLoadOnClient=False
		AlwaysLoadOnServer=False
	End Object
	Components(0)=Sprite

	RotationRate=(Pitch=30000,Yaw=30000,Roll=2048)
}
