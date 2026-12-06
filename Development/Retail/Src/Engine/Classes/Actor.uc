// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class Actor extends Object
	abstract
	native
	nativereplication
	hidecategories(Navigation)
	dependson(AnimNode);

const TRACEFLAG_Bullet = 1;
const TRACEFLAG_PhysicsVolumes = 2;
const TRACEFLAG_SkipMovers = 4;
const TRACEFLAG_Blocking = 8;
const TRACEFLAG_AIBlocking = 16;
const REP_RBLOCATION_ERROR_TOLERANCE_SQ = 16.0f;
const MINFLOORZ = 0.7;
const ACTORMAXSTEPHEIGHT = 35.0;
const RBSTATE_LINVELSCALE = 10.0;
const RBSTATE_ANGVELSCALE = 1000.0;
const RB_None = 0x00;
const RB_NeedsUpdate = 0x01;
const RB_Sleeping = 0x02;

enum EPhysics
{
	PHYS_None,
	PHYS_Walking,
	PHYS_Falling,
	PHYS_Swimming,
	PHYS_Flying,
	PHYS_Rotating,
	PHYS_Projectile,
	PHYS_Interpolating,
	PHYS_Spider,
	PHYS_Ladder,
	PHYS_RigidBody,
	PHYS_SoftBody,
	PHYS_WallRunning,
	PHYS_WallClimbing,
	PHYS_Unused
};

enum EMoveDir
{
	MD_Stationary,
	MD_Forward,
	MD_Backward,
	MD_Left,
	MD_Right,
	MD_Up,
	MD_Down
};

struct native TimerData
{
	var bool bLoop;
	var name FuncName;
	var float Rate, Count;
	var Object TimerObj;
};

enum ENetRole
{
	ROLE_None,
	ROLE_SimulatedProxy,
	ROLE_AutonomousProxy,
	ROLE_Authority
};

struct native transient TraceHitInfo
{
	var Material Material;
	var PhysicalMaterial PhysMaterial;
	var int Item, LevelIndex;
	var name BoneName;
	var export editinline PrimitiveComponent HitComponent;
};

struct native transient ImpactInfo
{
	var Actor HitActor;
	var Vector HitLocation, HitNormal, RayDir;
	var TraceHitInfo HitInfo;
	var float TracedDistance;
};

struct native transient AnimSlotInfo
{
	var name SlotName;
	var array<float> ChannelWeights;
};

struct native transient AnimSlotDesc
{
	var name SlotName;
	var int NumChannels;
};

enum ECollisionType
{
	COLLIDE_CustomDefault,
	COLLIDE_NoCollision,
	COLLIDE_BlockAll,
	COLLIDE_BlockWeapons,
	COLLIDE_TouchAll,
	COLLIDE_TouchWeapons,
	COLLIDE_BlockAllButWeapons,
	COLLIDE_TouchAllButWeapons
};

struct RigidBodyState
{
	var Vector Position;
	var Quat Quaternion;
	var Vector LinVel, AngVel;
	var byte bNewData;
};

struct RigidBodyContactInfo
{
	var Vector ContactPosition, ContactNormal;
	var float ContactPenetration;
	var Vector ContactVelocity[2];
	var PhysicalMaterial PhysMaterial[2];
};

struct CollisionImpactData
{
	var array<RigidBodyContactInfo> ContactInfos;
	var Vector TotalNormalForceVector, TotalFrictionForceVector;
};

struct AsyncLineCheckResult
{
	var int bCheckStarted, bCheckCompleted, bHit;
};

struct native ReplicatedHitImpulse
{
	var Vector AppliedImpulse, HitLocation;
	var name BoneName;
	var byte ImpulseCount;
	var bool bRadialImpulse;
};

enum ETravelType
{
	TRAVEL_Absolute,
	TRAVEL_Partial,
	TRAVEL_Relative
};

enum EDoubleClickDir
{
	DCLICK_None,
	DCLICK_Left,
	DCLICK_Right,
	DCLICK_Forward,
	DCLICK_Back,
	DCLICK_Active,
	DCLICK_Done
};

struct native NavReference
{
	var() NavigationPoint Nav;
	var() const editconst Guid Guid;
};

var() bool bExludeHandMoves, bExludeFootMoves, bPhysXMutatable;
var const bool bStatic;
var(Display) const bool bHidden;
var const bool bNoDelete, bDeleteMe;
var const transient bool bTicked;
var const bool bOnlyOwnerSee;
var bool bStasis, bWorldGeometry, bIgnoreRigidBodyPawns, bOrientOnSlope;
var const bool bIgnoreEncroachers;
var bool bPushedByEncroachers, bDestroyedByInterpActor;
var const bool bRouteBeginPlayEvenIfStatic, bIsMoving;
var bool bAlwaysEncroachCheck, bHasAlternateTargetLocation;
var const bool bNetTemporary, bOnlyRelevantToOwner;
var transient bool bNetDirty;
var bool bAlwaysRelevant, bReplicateInstigator, bReplicateMovement, bSkipActorPropertyReplication, bUpdateSimulatedPosition, bTearOff, bOnlyDirtyReplication;
var transient bool bDemoRecording;
var bool bDemoOwner, bForceDemoRelevant;
var const bool bNetInitialRotation;
var bool bReplicateRigidBodyLocation, bKillDuringLevelTransition;
var const bool bExchangedRoles;
var(Advanced) bool bConsiderAllStaticMeshComponentsForStreaming;
var(AI) bool bIgnoreForAITraces;
var(Interaction) bool bInteractable;
var(Interaction) const bool bLOIObject;
var(Debug) bool bDebug;
var bool bPostRenderIfNotVisible;
var transient bool bForceNetUpdate;
var const transient bool bPendingNetUpdate;
var(Attachment) const bool bHardAttach;
var(Attachment) bool bIgnoreBaseRotation, bShadowParented;
var bool bCanBeAdheredTo, bCanBeFrictionedTo, bHurtEntry, bGameRelevant;
var const bool bMovable;
var bool bDestroyInPainVolume, bCanBeDamaged, bShouldBaseAtStartup, bPendingDelete, bCanTeleport;
var const bool bAlwaysTick;
var(Navigation) bool bBlocksNavigation;
var(Collision) const transient bool BlockRigidBody;
var bool bCollideWhenPlacing;
var const bool bCollideActors;
var bool bCollideWorld;
var(Collision) bool bCollideComplex;
var bool bBlockActors, bProjTarget, bBlocksTeleport;
var(Collision) bool bNoEncroachCheck, bPhysRigidBodyOutOfWorldCheck;
var const bool bComponentOutsideWorld;
var bool bBounce;
var const bool bJustTeleported, bNetInitial, bNetOwner;
var(Advanced) const bool bHiddenEd, bHiddenEdGroup;
var const bool bHiddenEdCustom;
var(Advanced) bool bEdShouldSnap;
var const transient bool bTempEditor;
var(Collision) bool bPathColliding;
var transient bool bPathTemp;
var bool bScriptInitialized;
var(Advanced) bool bLockLocation;
var const export editinline array<ActorComponent> Components;
var const export transient editinline array<ActorComponent> AllComponents;
var const native RenderCommandFence DetachFence;
var float CustomTimeDilation;
var(Movement) const EPhysics Physics;
var ENetRole RemoteRole, Role;
var(Collision) const transient ECollisionType CollisionType;
var const ETickingGroup TickGroup;
var const Actor Owner;
var(Attachment) const Actor Base;
var const array<TimerData> Timers;
var const transient int NetTag;
var const float NetUpdateTime;
var float NetUpdateFrequency, NetPriority;
var const transient float LastNetUpdateTime;
var Pawn Instigator;
var const transient WorldInfo WorldInfo;
var float LifeSpan;
var const float CreationTime;
var transient float LastRenderTime;
var(Object) name Tag;
var name InitialState;
var(Object) name Group;
var const transient array<Actor> Touching, Children;
var const float LatentFloat;
var const AnimNodeSequence LatentSeqNode;
var const transient PhysicsVolume PhysicsVolume;
var(Movement) const Vector Location;
var(Movement) const Rotator Rotation;
var Vector Velocity, Acceleration;
var const transient Vector AngularVelocity;
var(Attachment) export editinline SkeletalMeshComponent BaseSkelComponent;
var(Attachment) name BaseBoneName;
var const array<Actor> Attached;
var const Vector RelativeLocation;
var const Rotator RelativeRotation;
var(Display) const interp float DrawScale;
var(Display) const interp Vector DrawScale3D;
var(Display) const Vector PrePivot;
var(Collision) export editinline PrimitiveComponent CollisionComponent;
var native int OverlapTag;
var(Movement) Rotator RotationRate, DesiredRotation;
var Actor PendingTouch;
var(Physics) float MinDistForNetRBCorrection;
var class<LocalMessage> MessageClass;
var const array<class<SequenceEvent> > SupportedEvents;
var const array<SequenceEvent> GeneratedEvents;
var array<SeqAct_Latent> LatentActions;

replication
{
	if ((!bSkipActorPropertyReplication || bNetInitial) && bReplicateMovement
		&& ((RemoteRole == ROLE_AutonomousProxy && bNetInitial)
			|| (RemoteRole == ROLE_SimulatedProxy && (bNetInitial || bUpdateSimulatedPosition)
				&& (Base == None || Base.bWorldGeometry))))
		Location, Rotation;

	if ((!bSkipActorPropertyReplication || bNetInitial) && bReplicateMovement
		&& RemoteRole == ROLE_SimulatedProxy)
		Base;

	if ((!bSkipActorPropertyReplication || bNetInitial) && bReplicateMovement
		&& (bNetInitial || bUpdateSimulatedPosition) && RemoteRole == ROLE_SimulatedProxy
		&& Base != None && !Base.bWorldGeometry)
		RelativeRotation, RelativeLocation;

	if ((!bSkipActorPropertyReplication || bNetInitial) && bReplicateMovement
		&& RemoteRole == ROLE_SimulatedProxy && (bNetInitial || bUpdateSimulatedPosition))
		Velocity, Physics;

	if ((!bSkipActorPropertyReplication || bNetInitial) && Role == ROLE_Authority)
		bHardAttach;

	if ((!bSkipActorPropertyReplication || bNetInitial) && Role == ROLE_Authority && bNetDirty)
		bHidden;

	if ((!bSkipActorPropertyReplication || bNetInitial) && Role == ROLE_Authority
		&& bNetDirty && (bCollideActors || bCollideWorld))
		bProjTarget, bBlockActors;

	if ((!bSkipActorPropertyReplication || bNetInitial) && Role == ROLE_Authority)
		Role, RemoteRole, bNetOwner, bTearOff;

	if ((!bSkipActorPropertyReplication || bNetInitial) && Role == ROLE_Authority
		&& bNetDirty && bReplicateInstigator)
		Instigator;

	if ((!bSkipActorPropertyReplication || bNetInitial) && Role == ROLE_Authority && bNetDirty)
		DrawScale, bCollideActors, bCollideWorld;

	if (bNetOwner && (!bSkipActorPropertyReplication || bNetInitial)
		&& Role == ROLE_Authority && bNetDirty)
		Owner;
}

native function ForceUpdateComponents(optional bool bCollisionUpdate, optional bool bTransformOnly);

native function string ConsoleCommand(string Command, optional bool bWriteToLog);

native(256) final latent function Sleep(float Seconds);

native(261) final latent function FinishAnim(AnimNodeSequence SeqNode);

native(262) final function SetCollision(
	optional bool bNewColActors,
	optional bool bNewBlockActors,
	optional bool bNewIgnoreEncroachers
);

native(283) final function SetCollisionSize(float NewRadius, float NewHeight);

native final function SetCollisionType(ECollisionType NewCollisionType);

native final function SetDrawScale(float NewScale);

native final function SetDrawScale3D(Vector NewScale3D);

native(266) final function bool Move(Vector Delta);

native(267) final function bool SetLocation(Vector NewLocation);

native(299) final function bool SetRotation(Rotator NewRotation);

native function EMoveDir MovingWhichWay(out float Amount);

native final function SetZone(bool bForceRefresh);

native final function bool SetRelativeRotation(Rotator NewRotation);

native final function bool SetRelativeLocation(Vector NewLocation);

native final function SetHardAttach(optional bool bNewHardAttach);

native(3969) final function bool MoveSmooth(Vector Delta);

native(3971) final function AutonomousPhysics(float DeltaSeconds);

native function float GetTerminalVelocity();

native(298) final function SetBase(
	Actor NewBase,
	optional Vector NewFloor,
	optional SkeletalMeshComponent SkelComp,
	optional name AttachName
);

native(272) final function SetOwner(Actor NewOwner);

native function FindBase();

native final function bool IsBasedOn(Actor TestActor);

native function Actor GetBaseMost();

native final function bool IsOwnedBy(Actor TestActor);

simulated event ReplicatedEvent(name VarName);

native final function SetForcedInitialReplicatedProperty(Property PropToReplicate, bool bAdd);

native final static function FlushPersistentDebugLines();

native final static function DrawDebugLine(
	Vector LineStart,
	Vector LineEnd,
	byte R,
	byte G,
	byte B,
	optional bool bPersistentLines
);

native final static function DrawDebugLineTime(
	Vector LineStart,
	Vector LineEnd,
	byte R,
	byte G,
	byte B,
	optional float timeToLive
);

native final static function DrawDebugBoxTime(
	Vector Center,
	Vector Extent,
	byte R,
	byte G,
	byte B,
	optional float timeToLive
);

native final static function DrawDebugBox(
	Vector Center,
	Vector Extent,
	byte R,
	byte G,
	byte B,
	optional bool bPersistentLines
);

native final static function DrawDebugCoordinateSystem(
	Vector AxisLoc,
	Rotator AxisRot,
	float Scale,
	optional bool bPersistentLines
);

native final static function DrawDebugSphere(
	Vector Center,
	float Radius,
	int Segments,
	byte R,
	byte G,
	byte B,
	optional bool bPersistentLines
);

native final static function DrawDebugSphereTime(
	Vector Center,
	float Radius,
	int Segments,
	byte R,
	byte G,
	byte B,
	optional float timeToLive
);

native final static function DrawDebugCylinder(
	Vector Start,
	Vector End,
	float Radius,
	int Segments,
	byte R,
	byte G,
	byte B,
	optional bool bPersistentLines
);

native final static function DrawDebugCone(
	Vector Origin,
	Vector Direction,
	float Length,
	float AngleWidth,
	float AngleHeight,
	int NumSides,
	Color DrawColor,
	optional bool bPersistentLines
);

native final static function DrawDebugArc(
	Vector Origin,
	Vector Up,
	Vector Forward,
	float Size,
	int Degrees,
	int ArcDegreesResolution,
	byte R,
	byte G,
	byte B,
	optional bool bUseDistanceMarker,
	optional bool bPersistentLines
);

native final function ChartData(string DataName, float DataValue);

native final function SetHidden(bool bNewHidden);

native final function SetOnlyOwnerSee(bool bNewOnlyOwnerSee);

native(3970) final function SetPhysics(EPhysics newPhysics);

native final function Clock(out float Time);

native final function UnClock(out float Time);

native final function AttachComponent(ActorComponent NewComponent);

native final function DetachComponent(ActorComponent ExComponent);

native final function SetTickGroup(ETickingGroup NewTickGroup);

event Destroyed();

event GainedChild(Actor Other);

event LostChild(Actor Other);

event Tick(float DeltaTime);

event Timer();

event HitWall(Vector HitNormal, Actor Wall, PrimitiveComponent WallComp);

event Falling();

event Landed(Vector HitNormal, Actor FloorActor);

event PhysicsVolumeChange(PhysicsVolume NewVolume);

event Touch(Actor Other, PrimitiveComponent OtherComp, Vector HitLocation, Vector HitNormal);

event PostTouch(Actor Other);

event UnTouch(Actor Other);

event Bump(Actor Other, PrimitiveComponent OtherComp, Vector HitNormal);

event BaseChange();

event Attach(Actor Other);

event Detach(Actor Other);

event Actor SpecialHandling(Pawn Other);

event CollisionChanged();

event bool EncroachingOn(Actor Other);

event EncroachedBy(Actor Other);

event RanInto(Actor Other);

native final simulated function bool ClampRotation(
	out Rotator out_Rot,
	Rotator rBase,
	Rotator rUpperLimits,
	Rotator rLowerLimits
);

simulated event bool OverRotated(out Rotator out_Desired, out Rotator out_Actual);

function bool UsedBy(Pawn User)
{
	return TriggerEventClass(class'SeqEvent_Used', User, -1);
}

simulated function VolumeBasedDestroy(PhysicsVolume PV)
{
	Destroy();
}

simulated event FellOutOfWorld(class<DamageType> dmgType)
{
	SetPhysics(PHYS_None);
	SetHidden(true);
	SetCollision(false, false);
	Destroy();
}

simulated event OutsideWorldBounds()
{
	Destroy();
}

native(277) final function Actor Trace(
	out Vector HitLocation,
	out Vector HitNormal,
	Vector TraceEnd,
	optional Vector TraceStart,
	optional bool bTraceActors,
	optional Vector Extent,
	optional out TraceHitInfo HitInfo,
	optional int ExtraTraceFlags
);

native final function bool TraceComponent(
	out Vector HitLocation,
	out Vector HitNormal,
	PrimitiveComponent InComponent,
	Vector TraceEnd,
	optional Vector TraceStart,
	optional Vector Extent,
	optional out TraceHitInfo HitInfo
);

native final function bool PointCheckComponent(PrimitiveComponent InComponent, Vector PointLocation, Vector PointExtent);

native(548) final function bool FastTrace(
	Vector TraceEnd,
	optional Vector TraceStart,
	optional Vector BoxExtent,
	optional bool bTraceBullet
);

native final function bool FindSpot(Vector BoxExtent, out Vector SpotLocation);

native final function bool ContainsPoint(Vector Spot);

native final function bool IsOverlapping(Actor A);

native final function GetComponentsBoundingBox(out Box ActorBox);

native function GetBoundingCylinder(out float CollisionRadius, out float CollisionHeight);

native final function coerce Actor Spawn(
	class<Actor> SpawnClass,
	optional Actor SpawnOwner,
	optional name SpawnTag,
	optional Vector SpawnLocation,
	optional Rotator SpawnRotation,
	optional Actor ActorTemplate,
	optional bool bNoCollisionFail
);

native(279) final function bool Destroy();

event TornOff();

native(280) final function SetTimer(
	float InRate,
	optional bool inbLoop,
	optional name inTimerFunc,
	optional Object inObj
);

native final function ClearTimer(optional name inTimerFunc, optional Object inObj);

native final function bool IsTimerActive(optional name inTimerFunc, optional Object inObj);

native final function float GetTimerCount(optional name inTimerFunc, optional Object inObj);

native final function float GetTimerRate(optional name TimerFuncName, optional Object inObj);

native final function AudioComponent CreateAudioComponent(
	SoundCue InSoundCue,
	optional bool bPlay,
	optional bool bStopWhenOwnerDestroyed,
	optional bool bUseLocation,
	optional Vector SourceLocation,
	optional bool bAttachToSelf
);

native final function PlaySound(
	SoundCue InSoundCue,
	optional bool bNotReplicated,
	optional bool bNoRepToOwner,
	optional bool bStopWhenOwnerDestroyed,
	optional Vector SoundLocation,
	optional bool bNoRepToRelevant,
	optional bool bPlayOnSelf
);

native(512) final function MakeNoise(float Loudness, optional name NoiseType);

native(532) final function bool PlayerCanSeeMe();

native final function bool SuggestTossVelocity(
	out Vector TossVelocity,
	Vector Destination,
	Vector Start,
	float TossSpeed,
	optional float BaseTossZ,
	optional float DesiredZPct,
	optional Vector CollisionSize,
	optional float TerminalVelocity
);

native final function Vector GetDestination(Controller C);

function bool PreTeleport(Teleporter InTeleporter);

function PostTeleport(Teleporter OutTeleporter);

native(547) final function string GetURLMap();

native(304) final iterator function AllActors(class<Actor> BaseClass, out Actor Actor);

native(313) final iterator function DynamicActors(class<Actor> BaseClass, out Actor Actor);

native(305) final iterator function ChildActors(class<Actor> BaseClass, out Actor Actor);

native(306) final iterator function BasedActors(class<Actor> BaseClass, out Actor Actor);

native(307) final iterator function TouchingActors(class<Actor> BaseClass, out Actor Actor);

native(309) final iterator function TraceActors(
	class<Actor> BaseClass,
	out Actor Actor,
	out Vector HitLoc,
	out Vector HitNorm,
	Vector End,
	optional Vector Start,
	optional Vector Extent,
	optional out TraceHitInfo HitInfo,
	optional int ExtraTraceFlags
);

native(311) final iterator function VisibleActors(
	class<Actor> BaseClass,
	out Actor Actor,
	optional float Radius,
	optional Vector Loc
);

native(312) final iterator function VisibleCollidingActors(
	class<Actor> BaseClass,
	out Actor Actor,
	float Radius,
	optional Vector Loc,
	optional bool bIgnoreHidden
);

native(321) final iterator function CollidingActors(
	class<Actor> BaseClass,
	out Actor Actor,
	float Radius,
	optional Vector Loc,
	optional bool bUseOverlapCheck
);

native final iterator function OverlappingActors(
	class<Actor> BaseClass,
	out Actor out_Actor,
	float Radius,
	optional Vector Loc,
	optional bool bIgnoreHidden
);

native final iterator function ComponentList(class BaseClass, out ActorComponent out_Component);

native final iterator function AllOwnedComponents(class<Component> BaseClass, out ActorComponent OutComponent);

native final iterator function LocalPlayerControllers(class<PlayerController> BaseClass, out PlayerController PC);

final function bool FindActorsOfClass(class<Actor> ActorClass, out array<Actor> out_Actors)
{
	local Actor TestActor;

	out_Actors.Length = 0;
	foreach AllActors(ActorClass, TestActor)
	{
		out_Actors[out_Actors.Length] = TestActor;
	}
	return out_Actors.Length > 0;
}

event PreBeginPlay()
{
	if (bPhysXMutatable && bStatic)
	{
		if (!WorldInfo.Game.CheckRelevance(self))
		{
			SetHidden(true);
			SetCollisionType(COLLIDE_NoCollision);
		}
	}
	else if ((bPhysXMutatable || (!bGameRelevant && !bStatic && WorldInfo.NetMode != NM_Client))
		&& !WorldInfo.Game.CheckRelevance(self))
	{
		if (bNoDelete)
		{
			ShutDown();
		}
		else
		{
			Destroy();
		}
	}
}

event BroadcastLocalizedMessage(
	class<LocalMessage> InMessageClass,
	optional int Switch,
	optional PlayerReplicationInfo RelatedPRI_1,
	optional PlayerReplicationInfo RelatedPRI_2,
	optional Object OptionalObject
)
{
	WorldInfo.Game.BroadcastLocalized(self, InMessageClass, Switch, RelatedPRI_1, RelatedPRI_2, OptionalObject);
}

event BroadcastLocalizedTeamMessage(
	int TeamIndex,
	class<LocalMessage> InMessageClass,
	optional int Switch,
	optional PlayerReplicationInfo RelatedPRI_1,
	optional PlayerReplicationInfo RelatedPRI_2,
	optional Object OptionalObject
)
{
	WorldInfo.Game.BroadcastLocalizedTeam(TeamIndex, self, InMessageClass, Switch, RelatedPRI_1, RelatedPRI_2, OptionalObject);
}

event PostBeginPlay();

simulated event SetInitialState()
{
	bScriptInitialized = true;
	if (InitialState != 'None')
	{
		GotoState(InitialState);
	}
	else
	{
		GotoState('Auto');
	}
}

simulated event ConstraintBrokenNotify(Actor ConOwner, RB_ConstraintSetup ConSetup, RB_ConstraintInstance ConInstance);

simulated event NotifySkelControlBeyondLimit(SkelControlLookAt LookAt);

simulated function bool StopsProjectile(Projectile P)
{
	return bProjTarget || bBlockActors;
}

simulated function bool HurtRadius(
	float BaseDamage,
	float DamageRadius,
	class<DamageType> DamageType,
	float Momentum,
	Vector HurtOrigin,
	optional Actor IgnoredActor,
	optional Controller InstigatedByController = (Instigator != None) ? Instigator.Controller : None,
	optional bool bDoFullDamage
)
{
	local Actor Victim;
	local bool bCausedDamage;

	if (bHurtEntry)
	{
		return false;
	}

	bHurtEntry = true;
	bCausedDamage = false;
	foreach VisibleCollidingActors(class'Actor', Victim, DamageRadius, HurtOrigin)
	{
		if (!Victim.bWorldGeometry && Victim != self && Victim != IgnoredActor
			&& (Victim.bProjTarget || NavigationPoint(Victim) == None))
		{
			Victim.TakeRadiusDamage(InstigatedByController, BaseDamage, DamageRadius, DamageType,
				Momentum, HurtOrigin, bDoFullDamage, self);
			bCausedDamage = bCausedDamage || Victim.bProjTarget;
		}
	}
	bHurtEntry = false;
	return bCausedDamage;
}

function KilledBy(Pawn EventInstigator);

event TakeDamage(
	int DamageAmount,
	Controller EventInstigator,
	Vector HitLocation,
	Vector Momentum,
	class<DamageType> DamageType,
	optional TraceHitInfo HitInfo,
	optional Actor DamageCauser
)
{
	local int Idx;
	local SeqEvent_TakeDamage dmgEvent;

	for (Idx = 0; Idx < GeneratedEvents.Length; Idx++)
	{
		dmgEvent = SeqEvent_TakeDamage(GeneratedEvents[Idx]);
		if (dmgEvent != None)
		{
			dmgEvent.HandleDamage(self, EventInstigator, DamageType, DamageAmount);
		}
	}
}

function bool HealDamage(int Amount, Controller Healer, class<DamageType> DamageType);

simulated function TakeRadiusDamage(
	Controller InstigatedBy,
	float BaseDamage,
	float DamageRadius,
	class<DamageType> DamageType,
	float Momentum,
	Vector HurtOrigin,
	bool bFullDamage,
	Actor DamageCauser
)
{
	local float ColRadius;
	local float ColHeight;
	local float DamageScale;
	local float Dist;
	local Vector Dir;

	GetBoundingCylinder(ColRadius, ColHeight);
	Dir = Location - HurtOrigin;
	Dist = VSize(Dir);
	Dir = Normal(Dir);
	if (bFullDamage)
	{
		DamageScale = 1.0;
	}
	else
	{
		Dist = FClamp(Dist - ColRadius, 0.0, DamageRadius);
		DamageScale = 1.0 - Dist / DamageRadius;
	}
	if (DamageScale > 0.0)
	{
		TakeDamage(int(DamageScale * BaseDamage), InstigatedBy,
			Location - 0.5 * (ColHeight + ColRadius) * Dir,
			DamageScale * Momentum * Dir, DamageType,, DamageCauser);
	}
}

final simulated function CheckHitInfo(
	out TraceHitInfo HitInfo,
	PrimitiveComponent FallBackComponent,
	Vector Dir,
	out Vector out_HitLocation
)
{
	local Vector out_NewHitLocation;
	local Vector out_HitNormal;
	local Vector TraceEnd;
	local Vector TraceStart;
	local TraceHitInfo newHitInfo;

	if (SkeletalMeshComponent(HitInfo.HitComponent) != None && HitInfo.BoneName != 'None')
	{
		return;
	}
	if (HitInfo.HitComponent == None
		|| (SkeletalMeshComponent(HitInfo.HitComponent) == None && SkeletalMeshComponent(FallBackComponent) != None))
	{
		HitInfo.HitComponent = FallBackComponent;
	}
	if (SkeletalMeshComponent(HitInfo.HitComponent) != None && HitInfo.BoneName == 'None')
	{
		if (IsZero(Dir))
		{
			Dir = vector(Rotation);
		}
		if (IsZero(out_HitLocation))
		{
			out_HitLocation = Location;
		}
		TraceStart = out_HitLocation - 128 * Normal(Dir);
		TraceEnd = out_HitLocation + 128 * Normal(Dir);
		if (TraceComponent(out_NewHitLocation, out_HitNormal, HitInfo.HitComponent, TraceEnd, TraceStart,
			vect(0,0,0), newHitInfo))
		{
			HitInfo.BoneName = newHitInfo.BoneName;
			HitInfo.PhysMaterial = newHitInfo.PhysMaterial;
			out_HitLocation = out_NewHitLocation;
		}
	}
}

native function float GetGravityZ();

function DebugFreezeGame()
{
	local PlayerController PC;

	ScriptTrace();
	foreach LocalPlayerControllers(class'PlayerController', PC)
	{
		PC.ConsoleCommand("PlayersOnly");
		return;
	}
}

function bool CheckForErrors();

event BecomeViewTarget(PlayerController PC);

event EndViewTarget(PlayerController PC);

simulated function bool CalcCamera(float fDeltaTime, out Vector out_CamLoc, out Rotator out_CamRot, out float out_FOV)
{
	local Vector HitNormal;
	local float Radius;
	local float Height;

	GetBoundingCylinder(Radius, Height);
	if (Trace(out_CamLoc, HitNormal, Location - vector(out_CamRot) * Radius * 20, Location, false) == None)
	{
		out_CamLoc = Location - vector(out_CamRot) * Radius * 20;
	}
	else
	{
		out_CamLoc = Location + Height * vector(Rotation);
	}
	return false;
}

simulated function string GetItemName(string FullName)
{
	local int pos;

	pos = InStr(FullName, ".");
	while (pos != -1)
	{
		FullName = Right(FullName, Len(FullName) - pos - 1);
		pos = InStr(FullName, ".");
	}
	return FullName;
}

simulated function string GetHumanReadableName()
{
	return GetItemName(string(Class));
}

static function ReplaceText(out string Text, string Replace, string With)
{
	local int I;
	local string Input;

	Input = Text;
	Text = "";
	I = InStr(Input, Replace);
	while (I != -1)
	{
		Text = Text $ Left(Input, I) $ With;
		Input = Mid(Input, I + Len(Replace));
		I = InStr(Input, Replace);
	}
	Text = Text $ Input;
}

static function string GetLocalString(
	optional int Switch,
	optional PlayerReplicationInfo RelatedPRI_1,
	optional PlayerReplicationInfo RelatedPRI_2
)
{
	return "";
}

function MatchStarting();

function SetGRI(GameReplicationInfo GRI);

function string GetDebugName()
{
	return GetItemName(string(self));
}

simulated function DisplayDebug(HUD HUD, out float out_YL, out float out_YPos)
{
	local string T;
	local Actor A;
	local float MyRadius;
	local float MyHeight;
	local Canvas Canvas;

	Canvas = HUD.Canvas;
	Canvas.SetPos(4, out_YPos);
	Canvas.SetDrawColor(255, 0, 0);

	T = GetDebugName();
	if (bDeleteMe)
	{
		T = T $ " DELETED (bDeleteMe == true)";
	}
	if (T != "")
	{
		Canvas.DrawText(T, false);
		out_YPos += out_YL;
		Canvas.SetPos(4, out_YPos);
	}
	Canvas.SetDrawColor(255, 255, 255);

	if (HUD.ShouldDisplayDebug('net') && WorldInfo.NetMode != NM_Standalone)
	{
		T = "ROLE:" @ string(Role) @ "RemoteRole:" @ string(RemoteRole) @ "NetMode:" @ string(WorldInfo.NetMode);
		if (bTearOff)
		{
			T = T @ "Tear Off";
		}
		Canvas.DrawText(T, false);
		out_YPos += out_YL;
		Canvas.SetPos(4, out_YPos);
	}

	Canvas.DrawText("Location:" @ string(Location) @ "Rotation:" @ string(Rotation), false);
	out_YPos += out_YL;
	Canvas.SetPos(4, out_YPos);

	if (HUD.ShouldDisplayDebug('Physics'))
	{
		T = "Physics" @ GetPhysicsName() @ "in physicsvolume" @ GetItemName(string(PhysicsVolume))
			@ "on base" @ GetItemName(string(Base)) @ "gravity" @ string(GetGravityZ());
		if (bBounce)
		{
			T = T $ " - will bounce";
		}
		Canvas.DrawText(T, false);
		out_YPos += out_YL;
		Canvas.SetPos(4, out_YPos);

		Canvas.DrawText("bHardAttach:" @ string(bHardAttach) @ "RelativeLoc:" @ string(RelativeLocation)
			@ "RelativeRot:" @ string(RelativeRotation) @ "SkelComp:" @ string(BaseSkelComponent)
			@ "Bone:" @ string(BaseBoneName), false);
		out_YPos += out_YL;
		Canvas.SetPos(4, out_YPos);

		Canvas.DrawText("Velocity:" @ string(Velocity) @ "Speed:" @ string(VSize(Velocity))
			@ "Speed2D:" @ string(VSize2D(Velocity)), false);
		out_YPos += out_YL;
		Canvas.SetPos(4, out_YPos);

		Canvas.DrawText("Acceleration:" @ string(Acceleration), false);
		out_YPos += out_YL;
		Canvas.SetPos(4, out_YPos);
	}

	if (HUD.ShouldDisplayDebug('Collision'))
	{
		Canvas.DrawColor.B = 0;
		GetBoundingCylinder(MyRadius, MyHeight);
		Canvas.DrawText("Collision Radius:" @ string(MyRadius) @ "Height:" @ string(MyHeight));
		out_YPos += out_YL;
		Canvas.SetPos(4, out_YPos);

		Canvas.DrawText("Collides with Actors:" @ string(bCollideActors) @ " world:" @ string(bCollideWorld)
			@ "proj. target:" @ string(bProjTarget));
		out_YPos += out_YL;
		Canvas.SetPos(4, out_YPos);

		Canvas.DrawText("Blocks Actors:" @ string(bBlockActors));
		out_YPos += out_YL;
		Canvas.SetPos(4, out_YPos);

		T = "Touching ";
		foreach TouchingActors(class'Actor', A)
		{
			T = T $ GetItemName(string(A)) $ " ";
		}
		if (T == "Touching ")
		{
			T = "Touching nothing";
		}
		Canvas.DrawText(T, false);
		out_YPos += out_YL;
		Canvas.SetPos(4, out_YPos);
	}

	Canvas.DrawColor.B = 255;
	Canvas.DrawText(" STATE:" @ string(GetStateName()), false);
	out_YPos += out_YL;
	Canvas.SetPos(4, out_YPos);

	Canvas.DrawText(" Instigator:" @ GetItemName(string(Instigator)) @ "Owner:" @ GetItemName(string(Owner)));
	out_YPos += out_YL;
	Canvas.SetPos(4, out_YPos);
}

simulated function string GetPhysicsName()
{
	switch (Physics)
	{
	case PHYS_None:          return "None";
	case PHYS_Walking:       return "Walking";
	case PHYS_Falling:       return "Falling";
	case PHYS_Swimming:      return "Swimming";
	case PHYS_Flying:        return "Flying";
	case PHYS_Rotating:      return "Rotating";
	case PHYS_Projectile:    return "Projectile";
	case PHYS_Interpolating: return "Interpolating";
	case PHYS_Spider:        return "Spider";
	case PHYS_Ladder:        return "Ladder";
	case PHYS_RigidBody:     return "RigidBody";
	case PHYS_Unused:        return "Unused";
	}
	return "Unknown";
}

simulated event ModifyHearSoundComponent(AudioComponent AC);

simulated event AudioComponent GetFaceFXAudioComponent()
{
	return None;
}

event Reset();

function bool IsInVolume(Volume aVolume)
{
	local Volume V;

	foreach TouchingActors(class'Volume', V)
	{
		if (V == aVolume)
		{
			return true;
		}
	}
	return false;
}

function bool IsInPain()
{
	local PhysicsVolume V;

	foreach TouchingActors(class'PhysicsVolume', V)
	{
		if (V.bPainCausing && V.DamagePerSec > 0)
		{
			return true;
		}
	}
	return false;
}

function PlayTeleportEffect(bool bOut, bool bSound);

simulated function bool CanSplash()
{
	return false;
}

simulated function bool CheckMaxEffectDistance(PlayerController P, Vector SpawnLocation, optional float CullDistance)
{
	local float Dist;

	if (P.ViewTarget == None)
	{
		return true;
	}
	if ((vector(P.Rotation) dot (SpawnLocation - P.ViewTarget.Location)) < 0.0)
	{
		return VSize(P.ViewTarget.Location - SpawnLocation) < 1600;
	}
	Dist = VSize(SpawnLocation - P.ViewTarget.Location);
	if (CullDistance > 0 && CullDistance < Dist * P.LODDistanceFactor)
	{
		return false;
	}
	return !P.BeyondFogDistance(P.ViewTarget.Location, SpawnLocation);
}

simulated function bool EffectIsRelevant(Vector SpawnLocation, bool bForceDedicated, optional float CullDistance)
{
	local PlayerController P;
	local bool bResult;

	if (WorldInfo.NetMode == NM_DedicatedServer)
	{
		return bForceDedicated;
	}
	if (WorldInfo.NetMode == NM_ListenServer && WorldInfo.Game.NumPlayers > 1)
	{
		if (bForceDedicated)
		{
			return true;
		}
		if (Instigator != None && Instigator.IsHumanControlled() && Instigator.IsLocallyControlled())
		{
			return true;
		}
	}
	else if (Instigator != None && Instigator.IsHumanControlled())
	{
		return true;
	}
	if (SpawnLocation == Location)
	{
		bResult = WorldInfo.TimeSeconds - LastRenderTime < 0.5;
	}
	else if (Instigator != None && WorldInfo.TimeSeconds - Instigator.LastRenderTime < 1.0)
	{
		bResult = true;
	}
	if (bResult)
	{
		bResult = false;
		foreach LocalPlayerControllers(class'PlayerController', P)
		{
			if (P.ViewTarget != None)
			{
				if (P.Pawn == Instigator && Instigator != None)
				{
					return true;
				}
				bResult = CheckMaxEffectDistance(P, SpawnLocation, CullDistance);
				break;
			}
		}
	}
	return bResult;
}

final simulated function float TimeSince(float Time)
{
	return WorldInfo.TimeSeconds - Time;
}

simulated function bool TriggerEventClass(
	class<SequenceEvent> InEventClass,
	Actor InInstigator,
	optional int ActivateIndex = -1,
	optional bool bTest,
	optional out array<SequenceEvent> ActivatedEvents
)
{
	local array<int> ActivateIndices;

	if (ActivateIndex >= 0)
	{
		ActivateIndices[0] = ActivateIndex;
	}
	return ActivateEventClass(InEventClass, InInstigator, GeneratedEvents, ActivateIndices, bTest, ActivatedEvents);
}

final simulated function bool ActivateEventClass(
	class<SequenceEvent> InClass,
	Actor InInstigator,
	const out array<SequenceEvent> EventList,
	const optional out array<int> ActivateIndices,
	optional bool bTest,
	optional out array<SequenceEvent> ActivatedEvents
)
{
	local SequenceEvent Evt;

	ActivatedEvents.Length = 0;
	foreach EventList(Evt)
	{
		if (ClassIsChildOf(Evt.Class, InClass) && Evt.CheckActivate(self, InInstigator, bTest, ActivateIndices))
		{
			ActivatedEvents.AddItem(Evt);
		}
	}
	return ActivatedEvents.Length > 0;
}

final simulated function bool FindEventsOfClass(
	class<SequenceEvent> EventClass,
	optional out array<SequenceEvent> out_EventList,
	optional bool bIncludeDisabled
)
{
	local SequenceEvent Evt;
	local bool bFoundEvent;

	foreach GeneratedEvents(Evt)
	{
		if (Evt != None && (Evt.bEnabled || bIncludeDisabled) && ClassIsChildOf(Evt.Class, EventClass)
			&& (Evt.MaxTriggerCount == 0 || Evt.MaxTriggerCount > Evt.TriggerCount))
		{
			out_EventList.AddItem(Evt);
			bFoundEvent = true;
		}
	}
	return bFoundEvent;
}

final simulated function ClearLatentAction(
	class<SeqAct_Latent> actionClass,
	optional bool bAborted,
	optional SeqAct_Latent exceptionAction
)
{
	local int Idx;

	for (Idx = 0; Idx < LatentActions.Length; Idx++)
	{
		if (LatentActions[Idx] == None)
		{
			LatentActions.Remove(Idx--, 1);
		}
		else if (ClassIsChildOf(LatentActions[Idx].Class, actionClass) && LatentActions[Idx] != exceptionAction)
		{
			if (bAborted)
			{
				LatentActions[Idx].AbortFor(self);
			}
			LatentActions.Remove(Idx--, 1);
		}
	}
}

simulated function OnDestroy(SeqAct_Destroy Action)
{
	if (bNoDelete || Role < ROLE_Authority)
	{
		ShutDown();
	}
	else if (!bDeleteMe)
	{
		Destroy();
	}
}

function ForceNetRelevant()
{
	if (RemoteRole == ROLE_None && bNoDelete && !bStatic)
	{
		RemoteRole = ROLE_SimulatedProxy;
		bAlwaysRelevant = true;
		NetUpdateFrequency = 0.1;
	}
	bForceNetUpdate = true;
}

native final function SetNetUpdateTime(float NewUpdateTime);

simulated event ShutDown()
{
	SetPhysics(PHYS_None);
	SetCollision(false, false);
	if (CollisionComponent != None)
	{
		CollisionComponent.SetBlockRigidBody(false);
	}
	SetHidden(true);
	bStasis = true;
	ForceNetRelevant();

	if (RemoteRole != ROLE_None)
	{
		SetForcedInitialReplicatedProperty(Property'Engine.Actor.bCollideActors', bCollideActors == default.bCollideActors);
		SetForcedInitialReplicatedProperty(Property'Engine.Actor.bBlockActors', bBlockActors == default.bBlockActors);
		SetForcedInitialReplicatedProperty(Property'Engine.Actor.bHidden', bHidden == default.bHidden);
		SetForcedInitialReplicatedProperty(Property'Engine.Actor.Physics', Physics == default.Physics);
	}

	NetUpdateFrequency = 0.1;
	bForceNetUpdate = true;
}

simulated function OnCauseDamage(SeqAct_CauseDamage Action)
{
	local Controller InstigatorController;
	local Pawn InstigatorPawn;

	InstigatorController = Controller(Action.Instigator);
	if (InstigatorController == None)
	{
		InstigatorPawn = Pawn(Action.Instigator);
		if (InstigatorPawn != None)
		{
			InstigatorController = InstigatorPawn.Controller;
		}
	}
	TakeDamage(int(Action.DamageAmount), InstigatorController, Location,
		vector(Rotation) * -Action.Momentum, Action.DamageType);
}

function OnHealDamage(SeqAct_HealDamage Action)
{
	local Controller InstigatorController;
	local Pawn InstigatorPawn;

	InstigatorController = Controller(Action.Instigator);
	if (InstigatorController == None)
	{
		InstigatorPawn = Pawn(Action.Instigator);
		if (InstigatorPawn != None)
		{
			InstigatorController = InstigatorPawn.Controller;
		}
	}
	HealDamage(Action.HealAmount, InstigatorController, Action.DamageType);
}

simulated function OnTeleport(SeqAct_Teleport Action)
{
	local array<Object> objVars;
	local int Idx;
	local Actor destActor;
	local Controller C;

	Action.GetObjectVars(objVars, "Destination");
	for (Idx = 0; Idx < objVars.Length && destActor == None; Idx++)
	{
		destActor = Actor(objVars[Idx]);
		C = Controller(destActor);
		if (C != None && C.Pawn != None)
		{
			destActor = C.Pawn;
		}
		ForceNetRelevant();
		bUpdateSimulatedPosition = true;
	}
	if (destActor != None && SetLocation(destActor.Location))
	{
		PlayTeleportEffect(false, true);
		if (Action.bUpdateRotation)
		{
			SetRotation(destActor.Rotation);
		}
		ForceNetRelevant();
		bUpdateSimulatedPosition = true;
	}
}

simulated function OnSetBlockRigidBody(SeqAct_SetBlockRigidBody Action)
{
	if (CollisionComponent != None)
	{
		if (Action.InputLinks[0].bHasImpulse)
		{
			CollisionComponent.SetBlockRigidBody(true);
		}
		else if (Action.InputLinks[1].bHasImpulse)
		{
			CollisionComponent.SetBlockRigidBody(false);
		}
	}
}

simulated function OnSetPhysics(SeqAct_SetPhysics Action)
{
	ForceNetRelevant();
	SetPhysics(Action.newPhysics);
	if (RemoteRole != ROLE_None)
	{
		SetForcedInitialReplicatedProperty(Property'Engine.Actor.Physics', Physics == default.Physics);
	}
}

function OnChangeCollision(SeqAct_ChangeCollision Action)
{
	if (Action.ObjInstanceVersion < Action.ObjClassVersion)
	{
		SetCollision(Action.bCollideActors, Action.bBlockActors, Action.bIgnoreEncroachers);
	}
	else
	{
		SetCollisionType(Action.CollisionType);
	}
	ForceNetRelevant();
	if (RemoteRole != ROLE_None)
	{
		SetForcedInitialReplicatedProperty(Property'Engine.Actor.bCollideActors', bCollideActors == default.bCollideActors);
		SetForcedInitialReplicatedProperty(Property'Engine.Actor.bBlockActors', bBlockActors == default.bBlockActors);
	}
}

simulated function OnToggleHidden(SeqAct_ToggleHidden Action)
{
	if (Action.InputLinks[0].bHasImpulse)
	{
		SetHidden(true);
	}
	else if (Action.InputLinks[1].bHasImpulse)
	{
		SetHidden(false);
	}
	else
	{
		SetHidden(!bHidden);
	}
	ForceNetRelevant();
	if (RemoteRole != ROLE_None)
	{
		SetForcedInitialReplicatedProperty(Property'Engine.Actor.bHidden', bHidden == default.bHidden);
	}
}

function OnAttachToActor(SeqAct_AttachToActor Action)
{
	local int Idx;
	local Actor Attachment;
	local Controller C;
	local array<Object> objVars;

	Action.GetObjectVars(objVars, "Attachment");
	for (Idx = 0; Idx < objVars.Length && Attachment == None; Idx++)
	{
		Attachment = Actor(objVars[Idx]);
		C = Controller(Attachment);
		if (C != None && C.Pawn != None)
		{
			Attachment = C.Pawn;
		}
		if (Attachment != None)
		{
			if (Action.bDetach)
			{
				Attachment.SetBase(None);
			}
			else
			{
				C = Controller(self);
				if (C != None && C.Pawn != None)
				{
					C.Pawn.DoKismetAttachment(Attachment, Action);
				}
				else
				{
					DoKismetAttachment(Attachment, Action);
				}
			}
		}
	}
}

function DoKismetAttachment(Actor Attachment, SeqAct_AttachToActor Action)
{
	local bool bOldCollideActors;
	local bool bOldBlockActors;
	local Vector X;
	local Vector Y;
	local Vector Z;

	Attachment.SetBase(None);
	Attachment.SetHardAttach(Action.bHardAttach);

	if (Action.bUseRelativeOffset || Action.bUseRelativeRotation)
	{
		bOldCollideActors = Attachment.bCollideActors;
		bOldBlockActors = Attachment.bBlockActors;
		Attachment.SetCollision(false, false);
		if (Action.bUseRelativeRotation)
		{
			Attachment.SetRotation(Rotation + Action.RelativeRotation);
		}
		if (Action.bUseRelativeOffset)
		{
			GetAxes(Rotation, X, Y, Z);
			Attachment.SetLocation(Location + Action.RelativeOffset.X * X
				+ Action.RelativeOffset.Y * Y + Action.RelativeOffset.Z * Z);
		}
		Attachment.SetCollision(bOldCollideActors, bOldBlockActors);
	}

	Attachment.SetBase(self);
}

simulated function OnMakeNoise(SeqAct_MakeNoise Action)
{
	MakeNoise(Action.Loudness, 'ScriptNoise');
}

event OnAnimEnd(AnimNodeSequence SeqNode, float PlayedTime, float ExcessTime);

event OnAnimPlay(AnimNodeSequence SeqNode);

event BeginAnimControl(array<AnimSet> InAnimSets);

event SetAnimPosition(
	name SlotName,
	int ChannelIndex,
	name InAnimSeqName,
	float InPosition,
	bool bFireNotifies,
	bool bLooping
);

event SetAnimWeights(array<AnimSlotInfo> SlotInfos);

event FinishAnimControl();

event bool PlayActorFaceFXAnim(FaceFXAnimSet AnimSet, string GroupName, string SeqName);

event StopActorFaceFXAnim();

event SetMorphWeight(name MorphNodeName, float MorphWeight);

event SetSkelControlScale(name SkelControlName, float Scale);

simulated function bool IsActorPlayingFaceFXAnim()
{
	return false;
}

event FaceFXAsset GetActorFaceFXAsset();

function bool IsStationary()
{
	return true;
}

simulated event GetActorEyesViewPoint(out Vector out_Location, out Rotator out_Rotation)
{
	out_Location = Location;
	out_Rotation = Rotation;
}

native simulated function bool IsPlayerOwned();

function PawnBaseDied();

native simulated function byte GetTeamNum();

simulated event byte ScriptGetTeamNum()
{
	return 255;
}

simulated function string GetLocationStringFor(PlayerReplicationInfo PRI)
{
	return "";
}

simulated function NotifyLocalPlayerTeamReceived();

simulated function FindGoodEndView(PlayerController PC, out Rotator GoodRotation)
{
	GoodRotation = PC.Rotation;
}

native simulated function Vector GetTargetLocation(optional Actor RequestedBy, optional bool bRequestAlternateLoc);

event SpawnedByKismet();

function PickedUpBy(Pawn P);

simulated event InterpolationStarted(SeqAct_Interp InterpAction);

simulated event InterpolationFinished(SeqAct_Interp InterpAction);

simulated event InterpolationChanged(SeqAct_Interp InterpAction);

event RigidBodyCollision(
	PrimitiveComponent HitComponent,
	PrimitiveComponent OtherComponent,
	const out CollisionImpactData RigidCollisionData,
	int ContactIndex
);

event OnRanOver(SVehicle Vehicle, PrimitiveComponent RunOverComponent, int WheelIndex);

native simulated function SetHUDLocation(Vector NewHUDLocation);

native simulated function NativePostRenderFor(
	PlayerController PC,
	Canvas Canvas,
	Vector CameraPosition,
	Vector CameraDir
);

simulated event PostRenderFor(PlayerController PC, Canvas Canvas, Vector CameraPosition, Vector CameraDir);

simulated event RootMotionModeChanged(SkeletalMeshComponent SkelComp);

simulated event RootMotionExtracted(SkeletalMeshComponent SkelComp, out AnimNode.BoneAtom ExtractedRootMotionDelta);

event PostInitAnimTree(SkeletalMeshComponent SkelComp);

native final static function Guid GetPackageGuid(name PackageName);

function InitLOI()
{
	local PlayerController PC;

	foreach LocalPlayerControllers(class'PlayerController', PC)
	{
		if (PC.bCanSeeLOI)
		{
			AssignPlayerToLOI(PC);
			break;
		}
	}
}

function AssignPlayerToLOI(Actor Player);

event ActivateLOI();

function OnDeactivateLOI(SeqAct_DeactivateLOI Sender);

function OnActivateLOI(SeqAct_ActivateLOI Sender);

defaultproperties
{
	bPushedByEncroachers=True
	bRouteBeginPlayEvenIfStatic=True
	bReplicateMovement=True
	bMovable=True
	bJustTeleported=True
	CustomTimeDilation=1.0
	Role=ROLE_Authority
	NetUpdateFrequency=100.0
	NetPriority=1.0
	DrawScale=1.0
	DrawScale3D=(X=1.0,Y=1.0,Z=1.0)
	MessageClass=class'LocalMessage'
	SupportedEvents(0)=class'SeqEvent_Touch'
	SupportedEvents(1)=class'SeqEvent_Destroyed'
	SupportedEvents(2)=class'SeqEvent_TakeDamage'
}
