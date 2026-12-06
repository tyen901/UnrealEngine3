// Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.

class Pawn extends Actor
	abstract
	native(Pawn)
	placeable
	config(Game)
	nativereplication
	hidecategories(Navigation);

enum EPathSearchType
{
	PST_Default,
	PST_Breadth,
	PST_NewBestPathTo,
	PST_Constraint
};

var const float MaxStepHeight, MaxJumpHeight;
var float WalkableFloorZ;
var repnotify Controller Controller;
var const Pawn NextPawn;
var float NetRelevancyTime;
var PlayerController LastRealViewer;
var Actor LastViewer;
var bool bUpAndOut, bIsWalking, bWantsToCrouch;
var const bool bIsCrouched, bTryToUncrouch;
var() bool bCanCrouch;
var bool bCrawler;
var const bool bReducedSpeed;
var bool bJumpCapable, bCanJump, bCanWalk, bCanSwim, bCanFly, bCanClimbLadders, bCanStrafe, bAvoidLedges, bStopAtLedges;
var const bool bSimulateGravity;
var bool bIgnoreForces, bCanWalkOffLedges, bCanBeBaseForPawns;
var const bool bSimGravityDisabled;
var bool bDirectHitWall;
var const bool bPushesRigidBodies;
var bool bForceFloorCheck, bForceKeepAnchor;
var config bool bCanMantle;
var bool bCanClimbCeilings;
var config bool bCanSwatTurn, bCanLeap, bCanCoverSlip;
var globalconfig bool bDisplayPathErrors;
var bool bIsFemale, bCanPickupInventory, bAmbientCreature;
var(AI) bool bLOSHearing, bMuffledHearing, bDontPossess;
var bool bAutoFire, bRollToDesired, bStationary, bCachedRelevant, bSpecialHUD, bNoWeaponFiring, bCanUse, bModifyReachSpecCost, bPathfindsAsVehicle, bRunPhysicsWithNoController, bForceMaxAccel, bForceRMVelocity, bForceRegularVelocity, bPlayedDeath;
var const float UncrouchTime;
var float CrouchHeight, CrouchRadius;
var const int FullHeight;
var float NonPreferredVehiclePathMultiplier;
var EPathSearchType PathSearchType;
var const byte RemoteViewPitch;
var repnotify byte FlashCount, FiringMode;
var PathConstraint PathConstraintList;
var PathGoalEvaluator PathGoalList;
var float DesiredSpeed, MaxDesiredSpeed;
var(AI) float HearingThreshold, Alertness, SightRadius, PeripheralVision;
var const float AvgPhysicsTime;
var float Mass, Buoyancy, MeleeRange;
var const NavigationPoint Anchor, LastAnchor;
var float FindAnchorFailedTime, LastValidAnchorTime, DestinationOffset, NextPathRadius;
var Vector SerpentineDir;
var float SerpentineDist, SerpentineTime, SpawnTime;
var int MaxPitchLimit;
var float GroundSpeed, WaterSpeed, AirSpeed, LadderSpeed, AccelRate, JumpZ, OutofWaterZ, MaxOutOfWaterStepHeight, AirControl, WalkingPct, CrouchedPct, MaxFallSpeed, AIMaxFallSpeedFactor;
var(Camera) float BaseEyeHeight, EyeHeight;
var Vector Floor;
var float SplashTime, OldZ;
var transient PhysicsVolume HeadVolume;
var() int Health, HealthMax;
var float BreathTime, UnderWaterTime, LastPainTime;
var Vector RMVelocity;
var export editinline SceneCaptureCharacterComponent SceneCapture;
var const export editinline DrawFrustumComponent DrawFrustum;
var const Vector noise1spot;
var const float noise1time;
var const Pawn noise1other;
var const float noise1loudness;
var const Vector noise2spot;
var const float noise2time;
var const Pawn noise2other;
var const float noise2loudness;
var float SoundDampening, DamageScaling;
var const localized string MenuName;
var class<AIController> ControllerClass;
var repnotify PlayerReplicationInfo PlayerReplicationInfo;
var LadderVolume OnLadder;
var name LandMovementState, WaterMovementState;
var PlayerStart LastStartSpot;
var float LastStartTime;
var Vector TakeHitLocation;
var class<DamageType> HitDamageType;
var Vector TearOffMomentum;
var() export editinline SkeletalMeshComponent Mesh;
var export editinline CylinderComponent CylinderComponent;
var() float RBPushRadius, RBPushStrength;
var repnotify Vehicle DrivenVehicle;
var float AlwaysRelevantDistanceSquared;
var() float VehicleCheckRadius;
var Controller LastHitBy;
var() float ViewPitchMin, ViewPitchMax;
var int AllowedYawError;
var class<InventoryManager> InventoryManagerClass;
var repnotify InventoryManager InvManager;
var() Weapon Weapon;
var repnotify Vector FlashLocation;
var Vector LastFiringFlashLocation;
var int ShotCount;
var export editinline PrimitiveComponent PreRagdollCollisionComponent;
var const native Pointer PhysicsPushBody;
var int FailedLandingCount;

replication
{
	if (bNetDirty && Role == ROLE_Authority)
		bIsWalking, bSimulateGravity, Health, PlayerReplicationInfo, TakeHitLocation, HitDamageType,
		DrivenVehicle, FlashLocation;

	if (bNetDirty && bNetOwner && Role == ROLE_Authority)
		Controller, GroundSpeed, WaterSpeed, AirSpeed, AccelRate, JumpZ, AirControl, InvManager;

	if (bNetDirty && (!bNetOwner || bDemoRecording) && Role == ROLE_Authority)
		bIsCrouched, FlashCount, FiringMode;

	if (bTearOff && bNetDirty && Role == ROLE_Authority)
		TearOffMomentum;

	if ((!bNetOwner || bDemoRecording) && Role == ROLE_Authority)
		RemoteViewPitch;
}

simulated event ReplicatedEvent(name VarName)
{
	Super.ReplicatedEvent(VarName);
	if (VarName == 'FlashCount')
	{
		FlashCountUpdated(true);
	}
	else if (VarName == 'FlashLocation')
	{
		FlashLocationUpdated(true);
	}
	else if (VarName == 'FiringMode')
	{
		FiringModeUpdated(true);
	}
	else if (VarName == 'DrivenVehicle')
	{
		if (DrivenVehicle != None)
		{
			NotifyTeamChanged();
		}
	}
	else if (VarName == 'PlayerReplicationInfo')
	{
		NotifyTeamChanged();
	}
	else if (VarName == 'Controller')
	{
		if ((Controller != None) && (Controller.Pawn == None))
		{
			Controller.Pawn = self;
			if ((PlayerController(Controller) != None) && (PlayerController(Controller).ViewTarget == Controller))
			{
				PlayerController(Controller).SetViewTarget(self);
			}
		}
	}
}

native function bool ValidAnchor();

native function bool SuggestJumpVelocity(out Vector JumpVelocity, Vector Destination, Vector Start);

native function bool IsValidTargetFor(const Controller C);

native function bool IsValidEnemyTargetFor(const PlayerReplicationInfo PRI, bool bNoPRIisEnemy);

native function bool IsInvisible();

native final function SetRemoteViewPitch(int NewRemoteViewPitch);

native function SetAnchor(NavigationPoint NewAnchor);

native function NavigationPoint GetBestAnchor(
	Actor TestActor,
	Vector TestLocation,
	bool bStartPoint,
	bool bOnlyCheckVisible,
	out float out_Dist
);

native function bool ReachedDestination(Actor Goal);

native function bool ReachedPoint(Vector Point, Actor NewAnchor);

native function ForceCrouch();

native function SetPushesRigidBodies(bool NewPush);

native function GetBoundingCylinder(out float CollisionRadius, out float CollisionHeight);

function int SpecialCostForPath(ReachSpec Path)
{
	return Path.End.Nav.Cost;
}

simulated function bool IsValidEnemy()
{
	return true;
}

native function bool InitRagdoll();

native function bool TermRagdoll();

function bool SpecialMoveTo(NavigationPoint Start, NavigationPoint End, Actor Next);

simulated function SetBaseEyeheight()
{
	if (!bIsCrouched)
	{
		BaseEyeHeight = default.BaseEyeHeight;
	}
	else
	{
		BaseEyeHeight = FMin((0.8 * CrouchHeight), (CrouchHeight - 10.0));
	}
}

function PlayerChangedTeam()
{
	Died(None, class'DamageType', Location);
}

function Reset()
{
	if ((Controller == None) || Controller.bIsPlayer)
	{
		DetachFromController();
		Destroy();
	}
	else
	{
		Super.Reset();
	}
}

function bool StopFiring()
{
	if (Weapon != None)
	{
		Weapon.StopFire(Weapon.CurrentFireMode);
	}
	return true;
}

native final function TextureRenderTarget2D CreateHemiTexture();

simulated function StartFire(byte FireModeNum)
{
	if (bNoWeaponFiring)
	{
		return;
	}
	if (InvManager != None)
	{
		InvManager.StartFire(FireModeNum);
	}
}

simulated function StopFire(byte FireModeNum)
{
	if (InvManager != None)
	{
		InvManager.StopFire(FireModeNum);
	}
}

simulated function SetFiringMode(byte FiringModeNum)
{
	if (int(FiringModeNum) != int(FiringMode))
	{
		FiringMode = FiringModeNum;
		bForceNetUpdate = true;
		FiringModeUpdated(false);
	}
}

simulated function FiringModeUpdated(bool bViaReplication)
{
	if (Weapon != None)
	{
		Weapon.FireModeUpdated(FiringMode, bViaReplication);
	}
}

simulated function IncrementFlashCount(Weapon Who, byte FireModeNum)
{
	bForceNetUpdate = true;
	FlashCount++;
	if (int(FlashCount) == 0)
	{
		FlashCount += 2;
	}
	SetFiringMode(FireModeNum);
	FlashCountUpdated(false);
}

simulated function ClearFlashCount(Weapon Who)
{
	if (int(FlashCount) != 0)
	{
		bForceNetUpdate = true;
		FlashCount = 0;
		FlashCountUpdated(false);
	}
}

function SetFlashLocation(Weapon Who, byte FireModeNum, Vector NewLoc)
{
	if (NewLoc == LastFiringFlashLocation)
	{
		NewLoc += vect(0.0, 0.0, 1.0);
	}
	if (NewLoc == vect(0.0, 0.0, 0.0))
	{
		NewLoc = vect(0.0, 0.0, 1.0);
	}
	bForceNetUpdate = true;
	FlashLocation = NewLoc;
	LastFiringFlashLocation = NewLoc;
	SetFiringMode(FireModeNum);
	FlashLocationUpdated(false);
}

function ClearFlashLocation(Weapon Who)
{
	if (!IsZero(FlashLocation))
	{
		bForceNetUpdate = true;
		FlashLocation = vect(0.0, 0.0, 0.0);
		FlashLocationUpdated(false);
	}
}

simulated function FlashCountUpdated(bool bViaReplication)
{
	if (int(FlashCount) > 0)
	{
		WeaponFired(bViaReplication);
	}
	else
	{
		WeaponStoppedFiring(bViaReplication);
	}
}

simulated function FlashLocationUpdated(bool bViaReplication)
{
	if (!IsZero(FlashLocation))
	{
		WeaponFired(bViaReplication, FlashLocation);
	}
	else
	{
		WeaponStoppedFiring(bViaReplication);
	}
}

simulated function WeaponFired(bool bViaReplication, optional Vector HitLocation)
{
	ShotCount++;
	if (Weapon != None)
	{
		Weapon.PlayFireEffects(FiringMode, HitLocation);
	}
}

simulated function WeaponStoppedFiring(bool bViaReplication)
{
	ShotCount = 0;
	if (Weapon != None)
	{
		Weapon.StopFireEffects(FiringMode);
	}
}

function bool BotFire(bool bFinished)
{
	StartFire(ChooseFireMode());
	return true;
}

function byte ChooseFireMode()
{
	return 0;
}

function bool CanAttack(Actor Other)
{
	if (Weapon == None)
	{
		return false;
	}
	return Weapon.CanAttack(Other);
}

function bool TooCloseToAttack(Actor Other)
{
	return false;
}

function bool FireOnRelease()
{
	if (Weapon != None)
	{
		return Weapon.FireOnRelease();
	}
	return false;
}

function bool HasRangedAttack()
{
	return Weapon != None;
}

function bool IsFiring()
{
	if (Weapon != None)
	{
		return Weapon.IsFiring();
	}
	return false;
}

function bool NeedToTurn(Vector targ)
{
	local Vector LookDir;
	local Vector AimDir;

	LookDir = vector(Rotation);
	LookDir.Z = 0.0;
	LookDir = Normal(LookDir);
	AimDir = (targ - Location);
	AimDir.Z = 0.0;
	AimDir = Normal(AimDir);
	return (LookDir dot AimDir) < 0.93;
}

simulated function string GetHumanReadableName()
{
	if (PlayerReplicationInfo != None)
	{
		return PlayerReplicationInfo.PlayerName;
	}
	return MenuName;
}

function PlayTeleportEffect(bool bOut, bool bSound)
{
	MakeNoise(1.0);
}

simulated function NotifyTeamChanged();

function PossessedBy(Controller C, bool bVehicleTransition)
{
	Controller = C;
	NetPriority = 3.0;
	NetUpdateFrequency = 100.0;
	bForceNetUpdate = true;
	if (C.PlayerReplicationInfo != None)
	{
		PlayerReplicationInfo = C.PlayerReplicationInfo;
	}
	UpdateControllerOnPossess(bVehicleTransition);
	SetOwner(Controller);
	EyeHeight = BaseEyeHeight;
	if (C.IsA('PlayerController'))
	{
		if (WorldInfo.NetMode != NM_Standalone)
		{
			RemoteRole = ROLE_AutonomousProxy;
		}
		if (Weapon != None)
		{
			Weapon.ClientWeaponSet(false);
		}
	}
	else
	{
		RemoteRole = default.RemoteRole;
	}
}

function UpdateControllerOnPossess(bool bVehicleTransition)
{
	if (!bVehicleTransition)
	{
		Controller.SetRotation(Rotation);
	}
}

function UnPossessed()
{
	bForceNetUpdate = true;
	if (DrivenVehicle != None)
	{
		NetUpdateFrequency = 5.0;
	}
	PlayerReplicationInfo = None;
	SetOwner(None);
	Controller = None;
}

simulated function name GetDefaultCameraMode(PlayerController RequestedBy)
{
	if (((RequestedBy != None) && (RequestedBy.PlayerCamera != None)) && (RequestedBy.PlayerCamera.CameraStyle == 'Fixed'))
	{
		return 'Fixed';
	}
	return 'FirstPerson';
}

function DropToGround()
{
	bCollideWorld = true;
	if (Health > 0)
	{
		SetCollision(true, true);
		SetPhysics(PHYS_Falling);
		if (IsHumanControlled())
		{
			Controller.GotoState(LandMovementState);
		}
	}
}

function bool CanGrabLadder()
{
	return ((bCanClimbLadders && (Controller != None)) && (Physics != PHYS_Ladder)) && ((Physics != PHYS_Falling) || (Abs(Velocity.Z) <= JumpZ));
}

function bool RecommendLongRangedAttack()
{
	return false;
}

function float RangedAttackTime()
{
	return 0.0;
}

event SetWalking(bool bNewIsWalking)
{
	if (bNewIsWalking != bIsWalking)
	{
		bIsWalking = bNewIsWalking;
	}
}

event bool GetIsWalkingFlagSet()
{
	return bIsWalking;
}

simulated function bool CanSplash()
{
	if ((((WorldInfo.TimeSeconds - SplashTime) > 0.15) && ((Physics == PHYS_Falling) || (Physics == PHYS_Flying))) && (Abs(Velocity.Z) > 100.0))
	{
		SplashTime = WorldInfo.TimeSeconds;
		return true;
	}
	return false;
}

function EndClimbLadder(LadderVolume OldLadder)
{
	if (Controller != None)
	{
		Controller.EndClimbLadder();
	}
	if (Physics == PHYS_Ladder)
	{
		SetPhysics(PHYS_Falling);
	}
}

function ClimbLadder(LadderVolume L)
{
	OnLadder = L;
	SetRotation(OnLadder.WallDir);
	SetPhysics(PHYS_Ladder);
	if (IsHumanControlled())
	{
		Controller.GotoState('PlayerClimbing');
	}
}

simulated function DisplayDebug(HUD HUD, out float out_YL, out float out_YPos)
{
	local string T;
	local Canvas Canvas;
	local AnimTree AnimTreeRootNode;
	local int I;

	Canvas = HUD.Canvas;
	if (PlayerReplicationInfo == None)
	{
		Canvas.DrawText("NO PLAYERREPLICATIONINFO", false);
		out_YPos += out_YL;
		Canvas.SetPos(4.0, out_YPos);
	}
	else
	{
		PlayerReplicationInfo.DisplayDebug(HUD, out_YL, out_YPos);
	}
	Super.DisplayDebug(HUD, out_YL, out_YPos);
	Canvas.SetDrawColor(255, 255, 255);
	Canvas.DrawText(("Health " $ string(Health)));
	out_YPos += out_YL;
	Canvas.SetPos(4.0, out_YPos);
	if (HUD.ShouldDisplayDebug('AI'))
	{
		Canvas.DrawText(((((("Anchor " $ string(Anchor)) $ " Serpentine Dist ") $ string(SerpentineDist)) $ " Time ") $ string(SerpentineTime)));
		out_YPos += out_YL;
		Canvas.SetPos(4.0, out_YPos);
	}
	if (HUD.ShouldDisplayDebug('Physics'))
	{
		T = ((((("Floor " $ string(Floor)) $ " DesiredSpeed ") $ string(DesiredSpeed)) $ " Crouched ") $ string(bIsCrouched));
		if ((OnLadder != None) || (Physics == PHYS_Ladder))
		{
			T = ((T $ " on ladder ") $ string(OnLadder));
		}
		Canvas.DrawText(T);
		out_YPos += out_YL;
		Canvas.SetPos(4.0, out_YPos);
		T = ("Collision Component:" @ string(CollisionComponent));
		Canvas.DrawText(T);
		out_YPos += out_YL;
		Canvas.SetPos(4.0, out_YPos);
		T = ("bForceMaxAccel:" @ string(bForceMaxAccel));
		Canvas.DrawText(T);
		out_YPos += out_YL;
		Canvas.SetPos(4.0, out_YPos);
		if (Mesh != None)
		{
			T = ((("RootMotionMode:" @ string(Mesh.RootMotionMode)) @ "RootMotionVelocity:") @ string(Mesh.RootMotionVelocity));
			Canvas.DrawText(T);
			out_YPos += out_YL;
			Canvas.SetPos(4.0, out_YPos);
		}
	}
	if (HUD.ShouldDisplayDebug('Camera'))
	{
		Canvas.DrawText(((("EyeHeight " $ string(EyeHeight)) $ " BaseEyeHeight ") $ string(BaseEyeHeight)));
		out_YPos += out_YL;
		Canvas.SetPos(4.0, out_YPos);
	}
	if (Controller == None)
	{
		Canvas.SetDrawColor(255, 0, 0);
		Canvas.DrawText("NO CONTROLLER");
		out_YPos += out_YL;
		Canvas.SetPos(4.0, out_YPos);
		HUD.PlayerOwner.DisplayDebug(HUD, out_YL, out_YPos);
	}
	else
	{
		Controller.DisplayDebug(HUD, out_YL, out_YPos);
	}
	if (HUD.ShouldDisplayDebug('Weapon'))
	{
		if (Weapon == None)
		{
			Canvas.SetDrawColor(0, 255, 0);
			Canvas.DrawText("NO WEAPON");
			out_YPos += out_YL;
			Canvas.SetPos(4.0, out_YPos);
		}
		else
		{
			Weapon.DisplayDebug(HUD, out_YL, out_YPos);
		}
	}
	if (HUD.ShouldDisplayDebug('Animation'))
	{
		if ((Mesh != None) && (Mesh.Animations != None))
		{
			AnimTreeRootNode = AnimTree(Mesh.Animations);
			if (AnimTreeRootNode != None)
			{
				Canvas.DrawText(("AnimGroups count:" @ string(AnimTreeRootNode.AnimGroups.Length)));
				out_YPos += out_YL;
				Canvas.SetPos(4.0, out_YPos);
				I = 0;
				while (I < AnimTreeRootNode.AnimGroups.Length)
				{
					Canvas.DrawText((((((" GroupName:" @ string(AnimTreeRootNode.AnimGroups[I].GroupName)) @ "NodeCount:") @ string(AnimTreeRootNode.AnimGroups[I].SeqNodes.Length)) @ "RateScale:") @ string(AnimTreeRootNode.AnimGroups[I].RateScale)));
					out_YPos += out_YL;
					Canvas.SetPos(4.0, out_YPos);
					I++;
				}
			}
		}
	}
}

native final simulated function bool IsHumanControlled();

native final simulated function bool IsLocallyControlled();

native simulated function bool IsPlayerPawn();

simulated function bool WasPlayerPawn()
{
	return false;
}

simulated function bool IsFirstPerson()
{
	local PlayerController PC;

	PC = PlayerController(Controller);
	return (PC != None) && PC.UsingFirstPersonCamera();
}

simulated function ProcessViewRotation(float DeltaTime, out Rotator out_ViewRotation, out Rotator out_DeltaRot)
{
	out_ViewRotation += out_DeltaRot;
	out_DeltaRot = rot(0, 0, 0);
	if (PlayerController(Controller) != None)
	{
		out_ViewRotation = PlayerController(Controller).LimitViewRotation(out_ViewRotation, ViewPitchMin, ViewPitchMax);
	}
}

simulated event GetActorEyesViewPoint(out Vector out_Location, out Rotator out_Rotation)
{
	out_Location = GetPawnViewLocation();
	out_Rotation = GetViewRotation();
}

simulated event Rotator GetViewRotation()
{
	local PlayerController PC;

	if (Controller != None)
	{
		return Controller.Rotation;
	}
	else if (Role < ROLE_Authority)
	{
		foreach LocalPlayerControllers(class'PlayerController', PC)
		{
			if (PC.ViewTarget == self)
			{
				return PC.BlendedTargetViewRotation;
			}
		}
	}
	return Rotation;
}

simulated event Vector GetPawnViewLocation()
{
	return Location + (vect(0.0, 0.0, 1.0) * BaseEyeHeight);
}

simulated function Vector GetWeaponStartTraceLocation(optional Weapon CurrentWeapon)
{
	local Vector POVLoc;
	local Rotator POVRot;

	if (Controller != None)
	{
		Controller.GetPlayerViewPoint(POVLoc, POVRot);
		return POVLoc;
	}
	return GetPawnViewLocation();
}

singular simulated function Rotator GetBaseAimRotation()
{
	local Vector POVLoc;
	local Rotator POVRot;

	if ((Controller != None) && (!InFreeCam()))
	{
		Controller.GetPlayerViewPoint(POVLoc, POVRot);
		return POVRot;
	}
	POVRot = Rotation;
	if (POVRot.Pitch == 0)
	{
		POVRot.Pitch = (int(RemoteViewPitch) << 8);
	}
	return POVRot;
}

simulated event bool InFreeCam()
{
	local PlayerController PC;

	PC = PlayerController(Controller);
	return ((PC != None) && (PC.PlayerCamera != None)) && (PC.PlayerCamera.CameraStyle == 'FreeCam');
}

simulated function Rotator GetAdjustedAimFor(Weapon W, Vector StartFireLoc)
{
	if ((Controller == None) || (Role < ROLE_Authority))
	{
		return GetBaseAimRotation();
	}
	return Controller.GetAdjustedAimFor(W, StartFireLoc);
}

simulated function SetViewRotation(Rotator NewRotation)
{
	if (Controller != None)
	{
		Controller.SetRotation(NewRotation);
	}
	else
	{
		SetRotation(NewRotation);
	}
}

simulated function bool PawnCalcCamera(
	float fDeltaTime,
	out Vector out_CamLoc,
	out Rotator out_CamRot,
	out float out_FOV
)
{
	return CalcCamera(fDeltaTime, out_CamLoc, out_CamRot, out_FOV);
}

function bool InGodMode()
{
	return (Controller != None) && Controller.bGodMode;
}

simulated function bool AffectedByHitEffects()
{
	return (Controller == None) || Controller.bAffectedByHitEffects;
}

function bool NearMoveTarget()
{
	if ((Controller == None) || (Controller.MoveTarget == None))
	{
		return false;
	}
	return ReachedDestination(Controller.MoveTarget);
}

function Actor GetMoveTarget()
{
	if (Controller == None)
	{
		return None;
	}
	return Controller.MoveTarget;
}

function SetMoveTarget(Actor NewTarget)
{
	if (Controller != None)
	{
		Controller.MoveTarget = NewTarget;
	}
}

function bool LineOfSightTo(Actor Other)
{
	return (Controller != None) && Controller.LineOfSightTo(Other);
}

function float AdjustedStrength()
{
	return 0.0;
}

function HandlePickup(Inventory Inv)
{
	MakeNoise(0.2);
	if (Controller != None)
	{
		Controller.HandlePickup(Inv);
	}
}

function ReceiveLocalizedMessage(
	class<LocalMessage> Message,
	optional int Switch,
	optional PlayerReplicationInfo RelatedPRI_1,
	optional PlayerReplicationInfo RelatedPRI_2,
	optional Object OptionalObject
)
{
	if (PlayerController(Controller) != None)
	{
		PlayerController(Controller).ReceiveLocalizedMessage(Message, Switch, RelatedPRI_1, RelatedPRI_2, OptionalObject);
	}
}

event ClientMessage(coerce string S, optional name Type)
{
	if (PlayerController(Controller) != None)
	{
		PlayerController(Controller).ClientMessage(S, Type);
	}
}

function FinishedInterpolation()
{
	DropToGround();
}

function JumpOutOfWater(Vector jumpDir)
{
	Falling();
	Velocity = (jumpDir * WaterSpeed);
	Acceleration = (jumpDir * AccelRate);
	Velocity.Z = OutofWaterZ;
	bUpAndOut = true;
}

simulated event ModifyVelocity(float DeltaTime, Vector OldVelocity);

simulated event FellOutOfWorld(class<DamageType> dmgType)
{
	if (Role == ROLE_Authority)
	{
		Health = -1;
		Died(None, dmgType, Location);
		if (dmgType == None)
		{
			SetPhysics(PHYS_None);
			SetHidden(true);
			LifeSpan = FMin(LifeSpan, 1.0);
		}
	}
}

singular simulated event OutsideWorldBounds()
{
	if (Role == ROLE_Authority)
	{
		KilledBy(self);
	}
	SetPhysics(PHYS_None);
	SetHidden(true);
	LifeSpan = FMin(LifeSpan, 1.0);
}

simulated function UnCrouch()
{
	if (bIsCrouched || bWantsToCrouch)
	{
		ShouldCrouch(false);
	}
}

function ShouldCrouch(bool bCrouch)
{
	bWantsToCrouch = bCrouch;
}

simulated event EndCrouch(float HeightAdjust)
{
	EyeHeight -= HeightAdjust;
	OldZ += HeightAdjust;
	SetBaseEyeheight();
}

simulated event StartCrouch(float HeightAdjust)
{
	EyeHeight += HeightAdjust;
	OldZ -= HeightAdjust;
	SetBaseEyeheight();
}

function RestartPlayer();

function AddVelocity(
	Vector NewVelocity,
	Vector HitLocation,
	class<DamageType> DamageType,
	optional TraceHitInfo HitInfo
)
{
	if (bIgnoreForces || (NewVelocity == vect(0.0, 0.0, 0.0)))
	{
		return;
	}
	if ((Physics == PHYS_Walking) || (((Physics == PHYS_Ladder) || (Physics == PHYS_Spider)) && (NewVelocity.Z > default.JumpZ)))
	{
		SetPhysics(PHYS_Falling);
	}
	if ((Velocity.Z > default.JumpZ) && (NewVelocity.Z > 0.0))
	{
		NewVelocity.Z *= 0.5;
	}
	Velocity += NewVelocity;
}

function KilledBy(Pawn EventInstigator)
{
	local Controller Killer;

	Health = 0;
	if (EventInstigator != None)
	{
		Killer = EventInstigator.Controller;
		LastHitBy = None;
	}
	Died(Killer, class'DmgType_Suicided', Location);
}

function TakeFallingDamage()
{
	local float EffectiveSpeed;

	if (Velocity.Z < (-0.5 * MaxFallSpeed))
	{
		if (Role == ROLE_Authority)
		{
			MakeNoise(1.0);
			if (Velocity.Z < (-1.0 * MaxFallSpeed))
			{
				EffectiveSpeed = Velocity.Z;
				if (TouchingWaterVolume())
				{
					EffectiveSpeed += 100.0;
				}
				if (EffectiveSpeed < (-1.0 * MaxFallSpeed))
				{
					TakeDamage(int(((-100.0 * (EffectiveSpeed + MaxFallSpeed)) / MaxFallSpeed)), None, Location, vect(0.0, 0.0, 0.0), class'DmgType_Fell');
				}
			}
		}
	}
	else if (Velocity.Z < (-1.4 * JumpZ))
	{
		MakeNoise(0.5);
	}
	else if (Velocity.Z < (-0.8 * JumpZ))
	{
		MakeNoise(0.2);
	}
}

function Restart();

simulated function ClientRestart()
{
	Velocity = vect(0.0, 0.0, 0.0);
	Acceleration = vect(0.0, 0.0, 0.0);
	SetBaseEyeheight();
}

function ClientSetLocation(Vector NewLocation, Rotator NewRotation)
{
	if (Controller != None)
	{
		Controller.ClientSetLocation(NewLocation, NewRotation);
	}
}

function ClientSetRotation(Rotator NewRotation)
{
	if (Controller != None)
	{
		Controller.ClientSetRotation(NewRotation);
	}
}

simulated function FaceRotation(Rotator NewRotation, float DeltaTime)
{
	if (!InFreeCam())
	{
		if (Physics == PHYS_Ladder)
		{
			NewRotation = OnLadder.WallDir;
		}
		else if ((Physics == PHYS_Walking) || (Physics == PHYS_Falling))
		{
			NewRotation.Pitch = 0;
		}
		SetRotation(NewRotation);
	}
}

event bool EncroachingOn(Actor Other)
{
	if (Other.bWorldGeometry || Other.bBlocksTeleport)
	{
		return true;
	}
	if (((Controller == None) || (!Controller.bIsPlayer)) && (Pawn(Other) != None))
	{
		return true;
	}
	return false;
}

event EncroachedBy(Actor Other)
{
	if ((Pawn(Other) != None) && (Vehicle(Other) == None))
	{
		gibbedBy(Other);
	}
}

function gibbedBy(Actor Other)
{
	if (Role < ROLE_Authority)
	{
		return;
	}
	if (Pawn(Other) != None)
	{
		Died(Pawn(Other).Controller, class'DmgType_Telefragged', Location);
	}
	else
	{
		Died(None, class'DmgType_Telefragged', Location);
	}
}

function JumpOffPawn()
{
	Velocity += ((100.0 + CylinderComponent.CollisionRadius) * VRand());
	if (VSize2D(Velocity) > FMax(500.0, GroundSpeed))
	{
		Velocity = (FMax(500.0, GroundSpeed) * Normal(Velocity));
	}
	Velocity.Z = (200.0 + CylinderComponent.CollisionHeight);
	SetPhysics(PHYS_Falling);
}

event StuckOnPawn(Pawn OtherPawn);

singular event BaseChange()
{
	local DynamicSMActor Dyn;

	if ((Pawn(Base) != None) && ((DrivenVehicle == None) || (!DrivenVehicle.IsBasedOn(Base))))
	{
		if (!Pawn(Base).CanBeBaseForPawn(self))
		{
			Pawn(Base).CrushedBy(self);
			JumpOffPawn();
		}
	}
	Dyn = DynamicSMActor(Base);
	if ((Dyn != None) && (!Dyn.CanBasePawn(self)))
	{
		JumpOffPawn();
	}
}

simulated function bool CanBeBaseForPawn(Pawn aPawn)
{
	return bCanBeBaseForPawns;
}

function CrushedBy(Pawn OtherPawn)
{
	TakeDamage(int((((1.0 - (OtherPawn.Velocity.Z / 400.0)) * OtherPawn.Mass) / Mass)), OtherPawn.Controller, Location, vect(0.0, 0.0, 0.0), class'DmgType_Crushed');
}

function DetachFromController(optional bool bDestroyController)
{
	local Controller OldController;

	if ((Controller != None) && (Controller.Pawn == self))
	{
		OldController = Controller;
		Controller.PawnDied(self);
		if (Controller != None)
		{
			Controller.UnPossess();
		}
		if (((bDestroyController && (OldController != None)) && (!OldController.bDeleteMe)) && (!OldController.bIsPlayer))
		{
			OldController.Destroy();
		}
		Controller = None;
	}
}

simulated event Destroyed()
{
	DetachFromController();
	if (WorldInfo.NetMode == NM_Client)
	{
		return;
	}
	if (InvManager != None)
	{
		InvManager.Destroy();
	}
	SetAnchor(None);
	SetWeapon(None);
	ClearPathStep();
	Super.Destroyed();
}

simulated function SetWeapon(Weapon W)
{
	Weapon = W;
}

simulated event PreBeginPlay()
{
	if (HealthMax == 0)
	{
		HealthMax = default.Health;
	}
	Super.PreBeginPlay();
	Instigator = self;
	DesiredRotation = Rotation;
	EyeHeight = BaseEyeHeight;
}

event PostBeginPlay()
{
	Super.PostBeginPlay();
	SplashTime = 0.0;
	SpawnTime = WorldInfo.TimeSeconds;
	EyeHeight = BaseEyeHeight;
	if ((WorldInfo.bStartup && (Health > 0)) && (!bDontPossess))
	{
		SpawnDefaultController();
	}
	if (((Role == ROLE_Authority) && (InvManager == None)) && (InventoryManagerClass != None))
	{
		InvManager = Spawn(InventoryManagerClass, self);
		if (InvManager == None)
		{
		}
		else
		{
			InvManager.SetupFor(self);
		}
	}
	ClearPathStep();
}

function SpawnDefaultController()
{
	if (Controller != None)
	{
		return;
	}
	if (ControllerClass != None)
	{
		Controller = Spawn(ControllerClass);
	}
	if (Controller != None)
	{
		Controller.Possess(self, false);
	}
}

function OnAssignController(SeqAct_AssignController inAction)
{
	if (inAction.ControllerClass != None)
	{
		if (Controller != None)
		{
			DetachFromController(true);
		}
		Controller = Spawn(inAction.ControllerClass);
		Controller.Possess(self, false);
		if (Controller.IsA('AIController'))
		{
			ControllerClass = class<AIController>(Controller.Class);
		}
	}
}

simulated function OnGiveInventory(SeqAct_GiveInventory inAction)
{
	local int Idx;
	local class<Inventory> InvClass;

	if (inAction.bClearExisting)
	{
		InvManager.DiscardInventory();
	}
	if (inAction.InventoryList.Length > 0)
	{
		Idx = 0;
		while (Idx < inAction.InventoryList.Length)
		{
			InvClass = inAction.InventoryList[Idx];
			if (InvClass != None)
			{
				if (FindInventoryType(InvClass, false) == None)
				{
					CreateInventory(InvClass);
				}
			}
			else
			{
				inAction.ScriptLog("WARNING: Attempting to give NULL inventory!");
			}
			Idx++;
		}
	}
	else
	{
		inAction.ScriptLog("WARNING: Give Inventory without any inventory specified!");
	}
}

function Gasp();

function SetMovementPhysics()
{
	if (PhysicsVolume.bWaterVolume)
	{
		SetPhysics(PHYS_Swimming);
	}
	else if (Physics != PHYS_Falling)
	{
		SetPhysics(PHYS_Falling);
	}
}

function AdjustDamage(
	out int inDamage,
	out Vector Momentum,
	Controller InstigatedBy,
	Vector HitLocation,
	class<DamageType> DamageType,
	optional TraceHitInfo HitInfo
);

function bool HealDamage(int Amount, Controller Healer, class<DamageType> DamageType)
{
	if ((Health > 0) && (Health < HealthMax))
	{
		Health = Min(HealthMax, (Health + Amount));
		return true;
	}
	else
	{
		return false;
	}
}

function PruneDamagedBoneList(out array<name> Bones);

event bool TakeRadiusDamageOnBones(
	Controller InstigatedBy,
	float BaseDamage,
	float DamageRadius,
	class<DamageType> DamageType,
	float Momentum,
	Vector HurtOrigin,
	bool bFullDamage,
	Actor DamageCauser,
	array<name> Bones
)
{
	local int Idx;
	local TraceHitInfo HitInfo;
	local bool bResult;
	local float DamageScale;
	local float Dist;
	local Vector Dir;
	local Vector BoneLoc;

	PruneDamagedBoneList(Bones);
	Idx = 0;
	while (Idx < Bones.Length)
	{
		HitInfo.BoneName = Bones[Idx];
		HitInfo.HitComponent = Mesh;
		BoneLoc = Mesh.GetBoneLocation(Bones[Idx]);
		Dir = (BoneLoc - HurtOrigin);
		Dist = VSize(Dir);
		Dir = Normal(Dir);
		if (bFullDamage)
		{
			DamageScale = 1.0;
		}
		else
		{
			DamageScale = (1.0 - (Dist / DamageRadius));
		}
		if (DamageScale > 0.0)
		{
			TakeDamage(int((DamageScale * BaseDamage)), InstigatedBy, BoneLoc, ((DamageScale * Momentum) * Dir), DamageType, HitInfo, DamageCauser);
		}
		bResult = true;
		Idx++;
	}
	return bResult;
}

function NotifyTakeHit(
	Controller InstigatedBy,
	Vector HitLocation,
	int Damage,
	class<DamageType> DamageType,
	Vector Momentum
)
{
	if (Controller != None)
	{
		Controller.NotifyTakeHit(InstigatedBy, HitLocation, Damage, DamageType, Momentum);
	}
}

function Controller SetKillInstigator(Controller InstigatedBy, class<DamageType> DamageType)
{
	if ((InstigatedBy != None) && (InstigatedBy != Controller))
	{
		return InstigatedBy;
	}
	else if (DamageType.default.bCausedByWorld && (LastHitBy != None))
	{
		return LastHitBy;
	}
	return InstigatedBy;
}

event TakeDamage(
	int Damage,
	Controller InstigatedBy,
	Vector HitLocation,
	Vector Momentum,
	class<DamageType> DamageType,
	optional TraceHitInfo HitInfo,
	optional Actor DamageCauser
)
{
	local int actualDamage;
	local PlayerController PC;
	local Controller Killer;

	if ((Role < ROLE_Authority) || (Health <= 0))
	{
		return;
	}
	if (DamageType == None)
	{
		DamageType = class'DamageType';
	}
	Damage = Max(Damage, 0);
	if ((Physics == PHYS_None) && (DrivenVehicle == None))
	{
		SetMovementPhysics();
	}
	if ((Physics == PHYS_Walking) && DamageType.default.bExtraMomentumZ)
	{
		Momentum.Z = FMax(Momentum.Z, (0.4 * VSize(Momentum)));
	}
	Momentum = (Momentum / Mass);
	if (DrivenVehicle != None)
	{
		DrivenVehicle.AdjustDriverDamage(Damage, InstigatedBy, HitLocation, Momentum, DamageType);
	}
	actualDamage = Damage;
	WorldInfo.Game.ReduceDamage(actualDamage, self, InstigatedBy, HitLocation, Momentum, DamageType);
	AdjustDamage(actualDamage, Momentum, InstigatedBy, HitLocation, DamageType, HitInfo);
	Super.TakeDamage(actualDamage, InstigatedBy, HitLocation, Momentum, DamageType, HitInfo, DamageCauser);
	Health -= actualDamage;
	if (HitLocation == vect(0.0, 0.0, 0.0))
	{
		HitLocation = Location;
	}
	if (Health <= 0)
	{
		PC = PlayerController(Controller);
		if (PC != None)
		{
			PC.ClientPlayForceFeedbackWaveform(DamageType.default.KilledFFWaveform);
		}
		Killer = SetKillInstigator(InstigatedBy, DamageType);
		TearOffMomentum = Momentum;
		Died(Killer, DamageType, HitLocation);
	}
	else
	{
		AddVelocity(Momentum, HitLocation, DamageType, HitInfo);
		NotifyTakeHit(InstigatedBy, HitLocation, actualDamage, DamageType, Momentum);
		if (DrivenVehicle != None)
		{
			DrivenVehicle.NotifyDriverTakeHit(InstigatedBy, HitLocation, actualDamage, DamageType, Momentum);
		}
		if ((InstigatedBy != None) && (InstigatedBy != Controller))
		{
			LastHitBy = InstigatedBy;
		}
	}
	PlayHit(float(actualDamage), InstigatedBy, HitLocation, DamageType, Momentum, HitInfo);
	MakeNoise(1.0);
}

native simulated function byte GetTeamNum();

simulated function TeamInfo GetTeam()
{
	if ((Controller != None) && (Controller.PlayerReplicationInfo != None))
	{
		return Controller.PlayerReplicationInfo.Team;
	}
	else if (PlayerReplicationInfo != None)
	{
		return PlayerReplicationInfo.Team;
	}
	else if ((DrivenVehicle != None) && (DrivenVehicle.PlayerReplicationInfo != None))
	{
		return DrivenVehicle.PlayerReplicationInfo.Team;
	}
	else
	{
		return None;
	}
}

simulated event bool IsSameTeam(Pawn Other)
{
	return ((Other != None) && (Other.GetTeam() != None)) && (Other.GetTeam() == GetTeam());
}

function bool Died(Controller Killer, class<DamageType> DamageType, Vector HitLocation)
{
	local SeqAct_Latent Action;

	if (Killer != None)
	{
		Killer = Killer.GetKillerController();
	}
	if (DamageType == None)
	{
		DamageType = class'DamageType';
	}
	if ((bDeleteMe || (WorldInfo.Game == None)) || WorldInfo.Game.bLevelChange)
	{
		return false;
	}
	if ((DamageType.default.bCausedByWorld && ((Killer == None) || (Killer == Controller))) && (LastHitBy != None))
	{
		Killer = LastHitBy;
	}
	if (WorldInfo.Game.PreventDeath(self, Killer, DamageType, HitLocation))
	{
		Health = Max(Health, 1);
		return false;
	}
	Health = Min(0, Health);
	TriggerEventClass(class'SeqEvent_Death', self);
	foreach LatentActions(Action)
	{
		Action.AbortFor(self);
	}
	LatentActions.Length = 0;
	if (DrivenVehicle != None)
	{
		Velocity = DrivenVehicle.Velocity;
		DrivenVehicle.DriverDied();
	}
	else if (Weapon != None)
	{
		Weapon.HolderDied();
		ThrowActiveWeapon(DamageType);
	}
	if (Controller != None)
	{
		WorldInfo.Game.Killed(Killer, Controller, self, DamageType);
	}
	else
	{
		WorldInfo.Game.Killed(Killer, Controller(Owner), self, DamageType);
	}
	DrivenVehicle = None;
	if (InvManager != None)
	{
		InvManager.OwnerEvent('Died');
	}
	Velocity.Z *= 1.3;
	if (IsHumanControlled())
	{
		PlayerController(Controller).ForceDeathUpdate();
	}
	NetUpdateFrequency = default.NetUpdateFrequency;
	PlayDying(DamageType, HitLocation);
	return true;
}

event Falling();

event HitWall(Vector HitNormal, Actor Wall, PrimitiveComponent WallComp);

event Landed(Vector HitNormal, Actor FloorActor)
{
	TakeFallingDamage();
	if (Health > 0)
	{
		PlayLanded(Velocity.Z);
	}
	LastHitBy = None;
}

event HeadVolumeChange(PhysicsVolume newHeadVolume)
{
	if ((WorldInfo.NetMode == NM_Client) || (Controller == None))
	{
		return;
	}
	if (HeadVolume.bWaterVolume)
	{
		if (!newHeadVolume.bWaterVolume)
		{
			if ((Controller.bIsPlayer && (BreathTime > 0.0)) && (BreathTime < 8.0))
			{
				Gasp();
			}
			BreathTime = -1.0;
		}
	}
	else if (newHeadVolume.bWaterVolume)
	{
		BreathTime = UnderWaterTime;
	}
}

function bool TouchingWaterVolume()
{
	local PhysicsVolume V;

	foreach TouchingActors(class'PhysicsVolume', V)
	{
		if (V.bWaterVolume)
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
		if (V.bPainCausing && (V.DamagePerSec > 0.0))
		{
			return true;
		}
	}
	return false;
}

event BreathTimer()
{
	if (HeadVolume.bWaterVolume)
	{
		if (((Health < 0) || (WorldInfo.NetMode == NM_Client)) || (DrivenVehicle != None))
		{
			return;
		}
		TakeDrowningDamage();
		if (Health > 0)
		{
			BreathTime = 2.0;
		}
	}
	else
	{
		BreathTime = 0.0;
	}
}

function TakeDrowningDamage();

function bool CheckWaterJump(out Vector WallNormal)
{
	local Actor HitActor;
	local Vector HitLocation;
	local Vector HitNormal;
	local Vector Checkpoint;
	local Vector Start;
	local Vector checkNorm;
	local Vector Extent;

	if (AIController(Controller) != None)
	{
		if ((Controller.InLatentExecution(Controller.LATENT_MOVETOWARD) && (Controller.MoveTarget != None)) && (!Controller.MoveTarget.PhysicsVolume.bWaterVolume))
		{
			Checkpoint = Normal((Controller.MoveTarget.Location - Location));
		}
		else
		{
			Checkpoint = Acceleration;
		}
		Checkpoint.Z = 0.0;
	}
	if (Checkpoint == vect(0.0, 0.0, 0.0))
	{
		Checkpoint = vector(Rotation);
	}
	Checkpoint.Z = 0.0;
	checkNorm = Normal(Checkpoint);
	Checkpoint = (Location + ((1.2 * CylinderComponent.CollisionRadius) * checkNorm));
	Extent = (CylinderComponent.CollisionRadius * vect(1.0, 1.0, 0.0));
	Extent.Z = CylinderComponent.CollisionHeight;
	HitActor = Trace(HitLocation, HitNormal, Checkpoint, Location, true, Extent, , TRACEFLAG_Blocking);
	if ((HitActor != None) && (Pawn(HitActor) == None))
	{
		WallNormal = (-1.0 * HitNormal);
		Start = Location;
		Start.Z += MaxOutOfWaterStepHeight;
		Checkpoint = (Start + ((3.2 * CylinderComponent.CollisionRadius) * WallNormal));
		HitActor = Trace(HitLocation, HitNormal, Checkpoint, Start, true, , , TRACEFLAG_Blocking);
		if ((HitActor == None) || (HitNormal.Z > 0.7))
		{
			return true;
		}
	}
	return false;
}

function bool DoJump(bool bUpdating)
{
	if (((bJumpCapable && (!bIsCrouched)) && (!bWantsToCrouch)) && (((Physics == PHYS_Walking) || (Physics == PHYS_Ladder)) || (Physics == PHYS_Spider)))
	{
		if (Physics == PHYS_Spider)
		{
			Velocity = (JumpZ * Floor);
		}
		else if (Physics == PHYS_Ladder)
		{
			Velocity.Z = 0.0;
		}
		else if (bIsWalking)
		{
			Velocity.Z = default.JumpZ;
		}
		else
		{
			Velocity.Z = JumpZ;
		}
		if (((Base != None) && (!Base.bWorldGeometry)) && (Base.Velocity.Z > 0.0))
		{
			Velocity.Z += Base.Velocity.Z;
		}
		SetPhysics(PHYS_Falling);
		return true;
	}
	return false;
}

function PlayDyingSound();

function PlayHit(
	float Damage,
	Controller InstigatedBy,
	Vector HitLocation,
	class<DamageType> DamageType,
	Vector Momentum,
	TraceHitInfo HitInfo
)
{
	if ((Damage <= 0.0) && ((Controller == None) || (!Controller.bGodMode)))
	{
		return;
	}
	LastPainTime = WorldInfo.TimeSeconds;
}

simulated function TurnOff()
{
	if (Role == ROLE_Authority)
	{
		RemoteRole = ROLE_SimulatedProxy;
	}
	if ((WorldInfo.NetMode != NM_DedicatedServer) && (Mesh != None))
	{
		Mesh.bPauseAnims = true;
		if (Physics == PHYS_RigidBody)
		{
			Mesh.PhysicsWeight = 1.0;
			Mesh.bUpdateKinematicBonesFromAnimation = false;
		}
	}
	SetCollision(true, false);
	bNoWeaponFiring = true;
	Velocity = vect(0.0, 0.0, 0.0);
	SetPhysics(PHYS_None);
	bIgnoreForces = true;
	if (Weapon != None)
	{
		Weapon.StopFire(Weapon.CurrentFireMode);
	}
}

state Dying
{
	ignores BreathTimer, FellOutOfWorld, Died,
		HitWall, Falling, PhysicsVolumeChange, HeadVolumeChange, Bump;

	simulated function PlayWeaponSwitch(Weapon OldWeapon, Weapon NewWeapon);
	simulated function PlayNextAnimation();
	singular event BaseChange();
	event Landed(vector HitNormal, Actor FloorActor);

	singular simulated event OutsideWorldBounds()
	{
		SetPhysics(PHYS_None);
		SetHidden(true);
		LifeSpan = FMin(LifeSpan, 1.0);
	}

	event Timer()
	{
		if (!PlayerCanSeeMe())
		{
			Destroy();
		}
		else
		{
			SetTimer(2.0, false);
		}
	}

	event TakeDamage(
		int Damage,
		Controller EventInstigator,
		Vector HitLocation,
		Vector Momentum,
		class<DamageType> DamageType,
		optional TraceHitInfo HitInfo,
		optional Actor DamageCauser
	)
	{
		SetPhysics(PHYS_Falling);
		if ((Physics == PHYS_None) && (Momentum.Z < 0.0))
		{
			Momentum.Z *= -1.0;
		}
		Velocity += ((3.0 * Momentum) / (Mass + 200.0));
		if (DamageType == None)
		{
			DamageType = class'DamageType';
		}
		Damage *= DamageType.default.GibModifier;
		Health -= Damage;
	}

	event BeginState(name PreviousStateName)
	{
		local Actor A;
		local array<SequenceEvent> TouchEvents;
		local int I;

		if (bTearOff && (WorldInfo.NetMode == NM_DedicatedServer))
		{
			LifeSpan = 2.0;
		}
		else
		{
			SetTimer(5.0, false);
		}
		if (Physics != PHYS_RigidBody)
		{
			SetPhysics(PHYS_Falling);
		}
		SetCollision(true, false);
		if (Controller != None)
		{
			if (Controller.bIsPlayer)
			{
				DetachFromController();
			}
			else
			{
				Controller.Destroy();
			}
		}
		foreach TouchingActors(class'Actor', A)
		{
			if (A.FindEventsOfClass(class'SeqEvent_Touch', TouchEvents))
			{
				I = 0;
				while (I < TouchEvents.Length)
				{
					SeqEvent_Touch(TouchEvents[I]).NotifyTouchingPawnDied(self);
					I++;
				}
				TouchEvents.Length = 0;
			}
		}
		foreach BasedActors(class'Actor', A)
		{
			A.PawnBaseDied();
		}
	}

	Begin:
		Sleep(0.2);
		PlayDyingSound();
		stop;
}

simulated function PlayDying(class<DamageType> DamageType, Vector HitLoc)
{
	GotoState('Dying');
	bReplicateMovement = false;
	bTearOff = true;
	Velocity += TearOffMomentum;
	SetPhysics(PHYS_Falling);
	bPlayedDeath = true;
}

simulated event TornOff()
{
	if (!bPlayedDeath)
	{
		PlayDying(HitDamageType, TakeHitLocation);
	}
}

event PlayFootStepSound(int FootDown);

function bool CannotJumpNow()
{
	return false;
}

function PlayLanded(float ImpactVel);

native function Vehicle GetVehicleBase();

function Suicide()
{
	KilledBy(self);
}

simulated function bool CanThrowWeapon()
{
	return (Weapon != None) && Weapon.CanThrow();
}

simulated event StartDriving(Vehicle V)
{
	StopFiring();
	if (Health <= 0)
	{
		return;
	}
	DrivenVehicle = V;
	bForceNetUpdate = true;
	ShouldCrouch(false);
	bIgnoreForces = true;
	bCanTeleport = false;
	BreathTime = 0.0;
	V.AttachDriver(self);
}

simulated event StopDriving(Vehicle V)
{
	if (Mesh != None)
	{
		Mesh.SetCullDistance(default.Mesh.CachedCullDistance);
		Mesh.SetShadowParent(None);
	}
	bForceNetUpdate = true;
	if (V != None)
	{
		V.StopFiring();
	}
	if (Physics == PHYS_RigidBody)
	{
		return;
	}
	DrivenVehicle = None;
	bIgnoreForces = false;
	SetHardAttach(false);
	bCanTeleport = true;
	bCollideWorld = true;
	if (V != None)
	{
		V.DetachDriver(self);
	}
	SetCollision(true, true);
	if (Role == ROLE_Authority)
	{
		if (PhysicsVolume.bWaterVolume && (Health > 0))
		{
			SetPhysics(PHYS_Swimming);
		}
		else
		{
			SetPhysics(PHYS_Falling);
		}
		SetBase(None);
		SetHidden(false);
	}
}

function AddDefaultInventory();

final event Inventory CreateInventory(class<Inventory> NewInvClass, optional bool bDoNotActivate)
{
	if (InvManager != None)
	{
		return InvManager.CreateInventory(NewInvClass, bDoNotActivate);
	}
	return None;
}

final simulated function Inventory FindInventoryType(class<Inventory> DesiredClass, optional bool bAllowSubclass)
{
	return (InvManager != None) ? InvManager.FindInventoryType(DesiredClass, bAllowSubclass) : None;
}

simulated function DrawHUD(HUD H)
{
	if (InvManager != None)
	{
		InvManager.DrawHUD(H);
	}
}

function ThrowActiveWeapon(optional class<DamageType> DamageType)
{
	if (Weapon != None)
	{
		TossInventory(Weapon, , DamageType);
	}
}

function TossInventory(Inventory Inv, optional Vector ForceVelocity, optional class<DamageType> DamageType)
{
	local Vector POVLoc;
	local Vector TossVel;
	local Rotator POVRot;
	local Vector X;
	local Vector Y;
	local Vector Z;

	if (ForceVelocity != vect(0.0, 0.0, 0.0))
	{
		TossVel = ForceVelocity;
	}
	else
	{
		GetActorEyesViewPoint(POVLoc, POVRot);
		TossVel = vector(POVRot);
		TossVel = ((TossVel * ((Velocity dot TossVel) + 500.0)) + vect(0.0, 0.0, 200.0));
	}
	GetAxes(Rotation, X, Y, Z);
	Inv.DropFrom(((Location + ((0.8 * CylinderComponent.CollisionRadius) * X)) - ((0.5 * CylinderComponent.CollisionRadius) * Y)), TossVel);
}

simulated function SetActiveWeapon(Weapon NewWeapon)
{
	if (InvManager != None)
	{
		InvManager.SetCurrentWeapon(NewWeapon);
	}
}

simulated function PlayWeaponSwitch(Weapon OldWeapon, Weapon NewWeapon);

function bool CheatWalk()
{
	UnderWaterTime = default.UnderWaterTime;
	SetCollision(true, true);
	SetPhysics(PHYS_Falling);
	bCollideWorld = true;
	SetPushesRigidBodies(default.bPushesRigidBodies);
	return true;
}

function bool CheatGhost()
{
	UnderWaterTime = -1.0;
	SetCollision(false, false);
	bCollideWorld = false;
	SetPushesRigidBodies(false);
	return true;
}

function bool CheatFly()
{
	UnderWaterTime = default.UnderWaterTime;
	SetCollision(true, true);
	bCollideWorld = true;
	return true;
}

simulated function float GetCollisionRadius()
{
	return (CylinderComponent != None) ? CylinderComponent.CollisionRadius : 0.0;
}

simulated function float GetCollisionHeight()
{
	return (CylinderComponent != None) ? CylinderComponent.CollisionHeight : 0.0;
}

final simulated function Vector GetCollisionExtent()
{
	local Vector Extent;

	Extent = (GetCollisionRadius() * vect(1.0, 1.0, 0.0));
	Extent.Z = GetCollisionHeight();
	return Extent;
}

function bool IsStationary()
{
	return false;
}

event SpawnedByKismet()
{
	if (Controller != None)
	{
		Controller.SpawnedByKismet();
	}
}

function DoKismetAttachment(Actor Attachment, SeqAct_AttachToActor Action)
{
	local bool bOldCollideActors;
	local bool bOldBlockActors;
	local bool bValidBone;
	local bool bValidSocket;

	if ((Mesh != None) && (Action.BoneName != 'None'))
	{
		bValidSocket = (Mesh.GetSocketByName(Action.BoneName) != None);
		bValidBone = (Mesh.MatchRefBone(Action.BoneName) != -1);
		if ((!bValidBone) && (!bValidSocket))
		{
		}
	}
	if (bValidBone || bValidSocket)
	{
		bOldCollideActors = Attachment.bCollideActors;
		bOldBlockActors = Attachment.bBlockActors;
		Attachment.SetCollision(false, false);
		Attachment.SetHardAttach(Action.bHardAttach);
		if (bValidBone && (!bValidSocket))
		{
			if (Action.bUseRelativeOffset)
			{
				Attachment.SetLocation(Mesh.GetBoneLocation(Action.BoneName));
			}
			if (Action.bUseRelativeRotation)
			{
				Attachment.SetRotation(QuatToRotator(Mesh.GetBoneQuaternion(Action.BoneName)));
			}
		}
		Attachment.SetBase(self, , Mesh, Action.BoneName);
		if (Action.bUseRelativeRotation)
		{
			Attachment.SetRelativeRotation((Attachment.RelativeRotation + Action.RelativeRotation));
		}
		if (Action.bUseRelativeOffset)
		{
			Attachment.SetRelativeLocation((Attachment.RelativeLocation + Action.RelativeOffset));
		}
		Attachment.SetCollision(bOldCollideActors, bOldBlockActors);
	}
	else
	{
		Super.DoKismetAttachment(Attachment, Action);
	}
}

function float GetDamageScaling()
{
	return DamageScaling;
}

function bool PoweredUp()
{
	return DamageScaling > 1.0;
}

function bool InCombat()
{
	return false;
}

event OnSetMaterial(SeqAct_SetMaterial Action)
{
	if (Mesh != None)
	{
		Mesh.SetMaterial(Action.MaterialIndex, Action.NewMaterial);
	}
}

simulated function OnTeleport(SeqAct_Teleport Action)
{
	local array<Object> objVars;
	local int Idx;
	local Actor destActor;
	local Controller C;

	Action.GetObjectVars(objVars, "Destination");
	Idx = 0;
	while ((Idx < objVars.Length) && (destActor == None))
	{
		destActor = Actor(objVars[Idx]);
		C = Controller(destActor);
		if ((C != None) && (C.Pawn != None))
		{
			destActor = C.Pawn;
		}
		Idx++;
	}
	if ((destActor != None) && SetLocation(destActor.Location))
	{
		PlayTeleportEffect(false, true);
		if (Action.bUpdateRotation)
		{
			SetRotation(destActor.Rotation);
			if (Controller != None)
			{
				Controller.SetRotation(destActor.Rotation);
				Controller.ClientSetRotation(destActor.Rotation);
			}
		}
	}
	if (Controller != None)
	{
		Controller.OnTeleport(None);
	}
}

simulated function bool EffectIsRelevant(Vector SpawnLocation, bool bForceDedicated, optional float CullDistance)
{
	local PlayerController P;

	if (WorldInfo.NetMode == NM_DedicatedServer)
	{
		return bForceDedicated;
	}
	if ((WorldInfo.NetMode == NM_ListenServer) && ((WorldInfo.Game.NumPlayers + WorldInfo.Game.NumSpectators) > 1))
	{
		if (bForceDedicated)
		{
			return true;
		}
		if (IsHumanControlled() && IsLocallyControlled())
		{
			return true;
		}
	}
	else if (IsHumanControlled())
	{
		return true;
	}
	if ((SpawnLocation != Location) || ((WorldInfo.TimeSeconds - LastRenderTime) < 1.0))
	{
		foreach LocalPlayerControllers(class'PlayerController', P)
		{
			if ((P.ViewTarget != None) && ((P.Pawn == self) || CheckMaxEffectDistance(P, SpawnLocation, CullDistance)))
			{
				return true;
			}
		}
	}
	return false;
}

final event MessagePlayer(coerce string msg);

simulated function AdjustCameraScale(bool bMoveCameraIn);

simulated event BecomeViewTarget(PlayerController PC)
{
	if (PhysicsVolume != None)
	{
		PhysicsVolume.NotifyPawnBecameViewTarget(self, PC);
	}
}

event SoakPause()
{
	local PlayerController PC;

	foreach WorldInfo.LocalPlayerControllers(class'PlayerController', PC)
	{
		PC.SoakPause(self);
		break;
	}
}

native function ClearConstraints();

native function AddPathConstraint(PathConstraint Constraint);

native function AddGoalEvaluator(PathGoalEvaluator Evaluator);

native function IncrementPathStep(int Cnt, Canvas C);

native function IncrementPathChild(int Cnt, Canvas C);

native function DrawPathStep(Canvas C);

native function ClearPathStep();

event float GetRunSpeed()
{
	return GroundSpeed;
}

event float GetWalkSpeed()
{
	return GroundSpeed * WalkingPct;
}

defaultproperties
{
	Begin Object Class=SceneCaptureCharacterComponent Name=SceneCaptureCharacterComponent0
		FieldOfView=160
		FarPlane=1000
	End Object

	Begin Object Class=DrawFrustumComponent Name=DrawFrust0
		FrustumColor=(A=255,B=255,G=255,R=255)
		HiddenGame=False
	End Object

	Begin Object Class=SpriteComponent Name=Sprite
		HiddenGame=True
		AlwaysLoadOnClient=False
		AlwaysLoadOnServer=False
	End Object

	Begin Object Class=CylinderComponent Name=CollisionCylinder
		CollisionHeight=78
		CollisionRadius=34
		CollideActors=True
		BlockActors=True
	End Object

	Begin Object Class=ArrowComponent Name=Arrow
		ArrowColor=(A=255,B=255,G=200,R=150)
	End Object

	MaxStepHeight=35
	MaxJumpHeight=96
	WalkableFloorZ=0.7
	bJumpCapable=True
	bCanJump=True
	bCanWalk=True
	bSimulateGravity=True
	bLOSHearing=True
	bCanUse=True
	CrouchHeight=40
	CrouchRadius=34
	NonPreferredVehiclePathMultiplier=1
	DesiredSpeed=1
	MaxDesiredSpeed=1
	HearingThreshold=2800
	SightRadius=5000
	AvgPhysicsTime=0.1
	Mass=100
	MaxPitchLimit=3072
	GroundSpeed=600
	WaterSpeed=300
	AirSpeed=600
	LadderSpeed=200
	AccelRate=2048
	JumpZ=420
	OutofWaterZ=420
	MaxOutOfWaterStepHeight=40
	AirControl=0.05
	WalkingPct=0.5
	CrouchedPct=0.5
	MaxFallSpeed=1200
	AIMaxFallSpeedFactor=1
	BaseEyeHeight=64
	EyeHeight=54
	Health=100
	SceneCapture=SceneCaptureCharacterComponent0
	DrawFrustum=DrawFrust0
	noise1time=-10
	noise2time=-10
	SoundDampening=1
	DamageScaling=1
	ControllerClass=Class'AIController'
	LandMovementState=PlayerWalking
	WaterMovementState=PlayerSwimming
	CylinderComponent=CollisionCylinder
	RBPushRadius=10
	RBPushStrength=50
	VehicleCheckRadius=150
	ViewPitchMin=-16384
	ViewPitchMax=16383
	AllowedYawError=2000
	InventoryManagerClass=Class'InventoryManager'
	bUpdateSimulatedPosition=True
	bCanBeDamaged=True
	bShouldBaseAtStartup=True
	bCanTeleport=True
	bCollideActors=True
	bCollideWorld=True
	bBlockActors=True
	bProjTarget=True
	Components(0)=SceneCaptureCharacterComponent0
	Components(1)=DrawFrust0
	Components(2)=Sprite
	Components(3)=CollisionCylinder
	Components(4)=Arrow
	RemoteRole=ROLE_SimulatedProxy
	NetPriority=2
	CollisionComponent=CollisionCylinder
	RotationRate=(Pitch=20000,Yaw=20000,Roll=20000)
}
