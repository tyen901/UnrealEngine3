class Vehicle extends Pawn
	abstract
	config(Game)
	native(Pawn)
	nativereplication
	placeable
	hidecategories(Navigation);

var repnotify Pawn Driver;
var repnotify bool bDriving;
var bool bDriverIsVisible;
var bool bAttachDriver;
var bool bTurnInPlace;
var bool bSeparateTurretFocus;
var bool bFollowLookDir;
var bool bHasHandbrake;
var bool bScriptedRise;
var bool bAvoidReversing;
var bool bRetryPathfindingWithDriver;
var() bool bIgnoreStallZ;
var bool bDoExtraNetRelevancyTraces;
var() array<Vector> ExitPositions;
var float ExitRadius;
var Vector ExitOffset;
var() float Steering;
var() float Throttle;
var() float Rise;
var Vector TargetLocationAdjustment;
var float DriverDamageMult;
var() float MomentumMult;
var class<DamageType> CrushedDamageType;
var float MinCrushSpeed;
var float ForceCrushPenetration;
var byte StuckCount;
var float ThrottleTime;
var float StuckTime;
var float OldSteering;
var float OnlySteeringStartTime;
var float OldThrottle;
var const float AIMoveCheckTime;
var float VehicleMovingTime;
var float TurnTime;

replication
{
	if (bNetDirty && Role == ROLE_Authority)
		bDriving;

	if (bNetDirty && (bNetOwner || Driver == None || !Driver.bHidden) && Role == ROLE_Authority)
		Driver;
}

simulated function NotifyTeamChanged()
{
	if ((PlayerReplicationInfo != None) && (Driver != None))
	{
		Driver.NotifyTeamChanged();
	}
}

simulated function DisplayDebug(HUD HUD, out float out_YL, out float out_YPos)
{
	local string DriverText;

	Super.DisplayDebug(HUD, out_YL, out_YPos);
	HUD.Canvas.SetDrawColor(255, 255, 255);
	HUD.Canvas.DrawText(((((("Steering " $ string(Steering)) $ " throttle ") $ string(Throttle)) $ " rise ") $ string(Rise)));
	out_YPos += out_YL;
	HUD.Canvas.SetPos(4.0, out_YPos);
	HUD.Canvas.SetDrawColor(255, 0, 0);
	out_YPos += out_YL;
	HUD.Canvas.SetPos(4.0, out_YPos);
	if (Driver == None)
	{
		DriverText = "NO DRIVER";
	}
	else
	{
		DriverText = ((("Driver Mesh " $ string(Driver.Mesh)) $ " hidden ") $ string(Driver.bHidden));
	}
	HUD.Canvas.DrawText(DriverText);
	out_YPos += out_YL;
	HUD.Canvas.SetPos(4.0, out_YPos);
}

function Suicide()
{
	if (Driver != None)
	{
		Driver.KilledBy(Driver);
	}
	else
	{
		KilledBy(self);
	}
}

native simulated function Vector GetTargetLocation(optional Actor RequestedBy, optional bool bRequestAlternateLoc);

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
	if (Role < ROLE_Authority)
	{
		return;
	}
	Super.TakeRadiusDamage(InstigatedBy, BaseDamage, DamageRadius, DamageType, Momentum, HurtOrigin, bFullDamage, DamageCauser);
	if (Health > 0)
	{
		DriverRadiusDamage(BaseDamage, DamageRadius, InstigatedBy, DamageType, Momentum, HurtOrigin, DamageCauser);
	}
}

function DriverRadiusDamage(
	float DamageAmount,
	float DamageRadius,
	Controller EventInstigator,
	class<DamageType> DamageType,
	float Momentum,
	Vector HitLocation,
	Actor DamageCauser
)
{
	if (((((EventInstigator != None) && (Driver != None)) && bAttachDriver) && (!Driver.bCollideActors)) && (!Driver.bBlockActors))
	{
		Driver.TakeRadiusDamage(EventInstigator, DamageAmount, DamageRadius, DamageType, Momentum, HitLocation, false, DamageCauser);
	}
}

function PlayerChangedTeam()
{
	if (Driver != None)
	{
		Driver.KilledBy(Driver);
	}
	else
	{
		Super.PlayerChangedTeam();
	}
}

simulated function SetBaseEyeheight()
{
	BaseEyeHeight = default.BaseEyeHeight;
	EyeHeight = BaseEyeHeight;
}

event PostBeginPlay()
{
	Super.PostBeginPlay();
	if (!bDeleteMe)
	{
		AddDefaultInventory();
	}
}

function bool CheatWalk()
{
	return false;
}

function bool CheatGhost()
{
	return false;
}

function bool CheatFly()
{
	return false;
}

simulated event Destroyed()
{
	if (Driver != None)
	{
		Destroyed_HandleDriver();
	}
	Super.Destroyed();
}

simulated function Destroyed_HandleDriver()
{
	local Pawn OldDriver;

	Driver.LastRenderTime = LastRenderTime;
	if (Role == ROLE_Authority)
	{
		OldDriver = Driver;
		Driver = None;
		OldDriver.DrivenVehicle = None;
		OldDriver.Destroy();
	}
	else if (Driver.DrivenVehicle == self)
	{
		Driver.StopDriving(self);
	}
}

function bool CanEnterVehicle(Pawn P)
{
	return (((((((!bDeleteMe) && AnySeatAvailable()) && ((!bAttachDriver) || (!P.bIsCrouched))) && (P.DrivenVehicle == None)) && (P.Controller != None)) && P.Controller.bIsPlayer) && (!P.IsA('Vehicle'))) && (Health > 0);
}

function bool AnySeatAvailable()
{
	return Driver == None;
}

function bool TryToDrive(Pawn P)
{
	if (!CanEnterVehicle(P))
	{
		return false;
	}
	return DriverEnter(P);
}

function bool DriverEnter(Pawn P)
{
	local Controller C;

	C = P.Controller;
	Driver = P;
	Driver.StartDriving(self);
	if (Driver.Health <= 0)
	{
		Driver = None;
		return false;
	}
	SetDriving(true);
	C.UnPossess();
	Driver.SetOwner(self);
	C.Possess(self, true);
	if (PlayerController(C) != None)
	{
		PlayerController(C).GotoState(LandMovementState);
	}
	WorldInfo.Game.DriverEnteredVehicle(self, P);
	return true;
}

function PossessedBy(Controller C, bool bVehicleTransition)
{
	Super.PossessedBy(C, bVehicleTransition);
	EntryAnnouncement(C);
	NetPriority = 3.0;
	NetUpdateFrequency = 100.0;
	ThrottleTime = WorldInfo.TimeSeconds;
	OnlySteeringStartTime = WorldInfo.TimeSeconds;
}

function EntryAnnouncement(Controller C);

simulated function AttachDriver(Pawn P)
{
	if (!bAttachDriver)
	{
		return;
	}
	P.SetCollision(false, false);
	P.bCollideWorld = false;
	P.SetBase(None);
	P.SetHardAttach(true);
	P.SetPhysics(PHYS_None);
	if ((P.Mesh != None) && (Mesh != None))
	{
		P.Mesh.SetShadowParent(Mesh);
	}
	if (!bDriverIsVisible)
	{
		P.SetHidden(true);
		P.SetLocation(Location);
	}
	P.SetBase(self);
	P.SetPhysics(PHYS_None);
}

simulated function DetachDriver(Pawn P);

event bool ContinueOnFoot()
{
	if (AIController(Controller) != None)
	{
		return DriverLeave(false);
	}
	else
	{
		return false;
	}
}

event bool DriverLeave(bool bForceLeave)
{
	local Controller C;
	local PlayerController PC;
	local Rotator ExitRotation;

	if (Role < ROLE_Authority)
	{
		ScriptTrace();
		return false;
	}
	if ((!bForceLeave) && (!WorldInfo.Game.CanLeaveVehicle(self, Driver)))
	{
		return false;
	}
	if (Controller == None)
	{
		return false;
	}
	if (Driver != None)
	{
		Driver.SetHardAttach(false);
		Driver.bCollideWorld = true;
		Driver.SetCollision(true, true);
		if (!PlaceExitingDriver())
		{
			if (!bForceLeave)
			{
				Driver.SetHardAttach(true);
				Driver.bCollideWorld = false;
				Driver.SetCollision(false, false);
				return false;
			}
			else
			{
				Driver.SetLocation(GetTargetLocation());
			}
		}
	}
	ExitRotation.Yaw = Controller.Rotation.Yaw;
	SetDriving(false);
	C = Controller;
	if (C.RouteGoal == self)
	{
		C.RouteGoal = None;
	}
	if (C.MoveTarget == self)
	{
		C.MoveTarget = None;
	}
	Controller.UnPossess();
	if ((Driver != None) && (Driver.Health > 0))
	{
		Driver.SetRotation(ExitRotation);
		Driver.SetOwner(C);
		C.Possess(Driver, true);
		PC = PlayerController(C);
		if (PC != None)
		{
			PC.ClientSetViewTarget(Driver);
		}
		Driver.StopDriving(self);
	}
	if (C == Controller)
	{
		Controller = None;
	}
	WorldInfo.Game.DriverLeftVehicle(self, Driver);
	DriverLeft();
	return true;
}

simulated function SetInputs(float InForward, float InStrafe, float InUp)
{
	Throttle = InForward;
	Steering = InStrafe;
	Rise = InUp;
}

function DriverLeft()
{
	Driver = None;
	SetDriving(false);
}

function bool PlaceExitingDriver(optional Pawn ExitingDriver)
{
	local int I;
	local Vector tryPlace;
	local Vector Extent;
	local Vector HitLocation;
	local Vector HitNormal;
	local Vector ZOffset;

	if (ExitingDriver == None)
	{
		ExitingDriver = Driver;
	}
	if (ExitingDriver == None)
	{
		return false;
	}
	Extent = (ExitingDriver.GetCollisionRadius() * vect(1.0, 1.0, 0.0));
	Extent.Z = ExitingDriver.GetCollisionHeight();
	ZOffset = (Extent.Z * vect(0.0, 0.0, 1.0));
	if (ExitPositions.Length > 0)
	{
		I = 0;
		while (I < ExitPositions.Length)
		{
			if (ExitPositions[0].Z != 0.0)
			{
				ZOffset = (vect(0.0, 0.0, 1.0) * ExitPositions[0].Z);
			}
			else
			{
				ZOffset = (ExitingDriver.CylinderComponent.default.CollisionHeight * vect(0.0, 0.0, 2.0));
			}
			tryPlace = ((Location + ((ExitPositions[I] - ZOffset) >> Rotation)) + ZOffset);
			if (Trace(HitLocation, HitNormal, tryPlace, (Location + ZOffset), false, Extent) != None)
			{
			}
			else if (!ExitingDriver.SetLocation(tryPlace))
			{
			}
			else
			{
				return true;
			}
			I++;
		}
	}
	else
	{
		return FindAutoExit(ExitingDriver);
	}
	return false;
}

function bool FindAutoExit(Pawn ExitingDriver)
{
	local Vector FacingDir;
	local Vector CrossProduct;
	local float PlaceDist;

	FacingDir = vector(Rotation);
	CrossProduct = Normal((FacingDir cross vect(0.0, 0.0, 1.0)));
	if (ExitRadius == 0.0)
	{
		ExitRadius = (GetCollisionRadius() + ExitingDriver.VehicleCheckRadius);
	}
	PlaceDist = (ExitRadius + ExitingDriver.GetCollisionRadius());
	return ((TryExitPos(ExitingDriver, ((GetTargetLocation() + ExitOffset) + (PlaceDist * CrossProduct)), false) || TryExitPos(ExitingDriver, ((GetTargetLocation() + ExitOffset) - (PlaceDist * CrossProduct)), false)) || TryExitPos(ExitingDriver, ((GetTargetLocation() + ExitOffset) - (PlaceDist * FacingDir)), false)) || TryExitPos(ExitingDriver, ((GetTargetLocation() + ExitOffset) + (PlaceDist * FacingDir)), false);
}

function bool TryExitPos(Pawn ExitingDriver, Vector ExitPos, bool bMustFindGround)
{
	local Vector Slice;
	local Vector HitLocation;
	local Vector HitNormal;
	local Vector StartLocation;
	local Vector NewActorPos;
	local Actor HitActor;

	Slice = (ExitingDriver.GetCollisionRadius() * vect(1.0, 1.0, 0.0));
	Slice.Z = 2.0;
	StartLocation = GetTargetLocation();
	if (Trace(HitLocation, HitNormal, ExitPos, StartLocation, false, Slice) != None)
	{
		return false;
	}
	HitActor = Trace(HitLocation, HitNormal, (ExitPos - (ExitingDriver.GetCollisionHeight() * vect(0.0, 0.0, 5.0))), ExitPos, true, Slice);
	if (HitActor == None)
	{
		if (bMustFindGround)
		{
			return false;
		}
		HitLocation = ExitPos;
	}
	NewActorPos = (HitLocation + ((ExitingDriver.GetCollisionHeight() + ExitingDriver.MaxStepHeight) * vect(0.0, 0.0, 1.0)));
	if (PointCheckComponent(Mesh, NewActorPos, ExitingDriver.GetCollisionExtent()))
	{
		return false;
	}
	return ExitingDriver.SetLocation(NewActorPos);
}

function UnPossessed()
{
	NetPriority = default.NetPriority;
	bForceNetUpdate = true;
	NetUpdateFrequency = 8.0;
	Super.UnPossessed();
}

function Controller SetKillInstigator(Controller InstigatedBy, class<DamageType> DamageType)
{
	return InstigatedBy;
}

event TakeDamage(
	int Damage,
	Controller EventInstigator,
	Vector HitLocation,
	Vector Momentum,
	class<DamageType> DamageType,
	optional Actor.TraceHitInfo HitInfo,
	optional Actor DamageCauser
)
{
	bForceNetUpdate = true;
	if (DamageType != None)
	{
		Damage *= DamageType.static.VehicleDamageScalingFor(self);
		Momentum *= (DamageType.default.VehicleMomentumScaling * MomentumMult);
	}
	Super.TakeDamage(Damage, EventInstigator, HitLocation, Momentum, DamageType, HitInfo);
}

function AdjustDriverDamage(
	out int Damage,
	Controller InstigatedBy,
	Vector HitLocation,
	out Vector Momentum,
	class<DamageType> DamageType
)
{
	if (InGodMode())
	{
		Damage = 0;
	}
	else if (!DamageType.default.bIgnoreDriverDamageMult)
	{
		Damage *= DriverDamageMult;
	}
}

function ThrowActiveWeapon(optional class<DamageType> DamageType);

function bool Died(Controller Killer, class<DamageType> DamageType, Vector HitLocation)
{
	if (Super.Died(Killer, DamageType, HitLocation))
	{
		SetDriving(false);
		return true;
	}
	else
	{
		return false;
	}
}

function DriverDied()
{
	local Controller C;
	local PlayerReplicationInfo RealPRI;

	if (Driver == None)
	{
		return;
	}
	WorldInfo.Game.DiscardInventory(Driver);
	C = Controller;
	Driver.StopDriving(self);
	Driver.Controller = C;
	Driver.DrivenVehicle = self;
	if (Controller == None)
	{
		return;
	}
	if (PlayerController(Controller) != None)
	{
		Controller.SetLocation(Location);
		PlayerController(Controller).SetViewTarget(Driver);
		PlayerController(Controller).ClientSetViewTarget(Driver);
	}
	Controller.UnPossess();
	if (Controller == C)
	{
		Controller = None;
	}
	C.Pawn = Driver;
	RealPRI = Driver.PlayerReplicationInfo;
	if (RealPRI == None)
	{
		Driver.PlayerReplicationInfo = C.PlayerReplicationInfo;
	}
	WorldInfo.Game.DriverLeftVehicle(self, Driver);
	Driver.PlayerReplicationInfo = RealPRI;
	DriverLeft();
}

simulated function PlayDying(class<DamageType> DamageType, Vector HitLoc);

simulated function name GetDefaultCameraMode(PlayerController RequestedBy)
{
	if (((RequestedBy != None) && (RequestedBy.PlayerCamera != None)) && (RequestedBy.PlayerCamera.CameraStyle == 'Fixed'))
	{
		return 'Fixed';
	}
	return 'ThirdPerson';
}

simulated function FaceRotation(Rotator NewRotation, float DeltaTime);

event EncroachedBy(Actor Other);

function Controller GetCollisionDamageInstigator()
{
	if (Controller != None)
	{
		return Controller;
	}
	else
	{
		return (Instigator != None) ? Instigator.Controller : None;
	}
}

event bool EncroachingOn(Actor Other)
{
	local Pawn P;
	local Vector PushVelocity;
	local Vector CheckExtent;
	local bool bSlowEncroach;
	local bool bDeepEncroach;

	P = Pawn(Other);
	if (P == None)
	{
		return false;
	}
	bSlowEncroach = (VSize(Velocity) < MinCrushSpeed);
	if (bSlowEncroach)
	{
		CheckExtent.X = (P.CylinderComponent.CollisionRadius - ForceCrushPenetration);
		CheckExtent.Y = CheckExtent.X;
		CheckExtent.Z = (P.CylinderComponent.CollisionHeight - ForceCrushPenetration);
		bDeepEncroach = PointCheckComponent(CollisionComponent, P.Location, CheckExtent);
	}
	if ((((((Other == Instigator) && (!bDeepEncroach)) || (Vehicle(Other) != None)) || (Other.Role != ROLE_Authority)) || ((!Other.bCollideActors) && (!Other.bBlockActors))) || (bSlowEncroach && (!bDeepEncroach)))
	{
		if ((P.Velocity dot (Location - P.Location)) > 0.0)
		{
			PushVelocity = (Normal((P.Location - Location)) * 200.0);
			PushVelocity.Z = 100.0;
			P.AddVelocity(PushVelocity, Location, CrushedDamageType);
		}
		return false;
	}
	if (P.Base == self)
	{
		RanInto(P);
		if (P.Base != None)
		{
			P.JumpOffPawn();
		}
		if (P.Base == None)
		{
			return false;
		}
	}
	Other.TakeDamage(10000, GetCollisionDamageInstigator(), Other.Location, (Velocity * P.Mass), CrushedDamageType);
	return false;
}

function CrushedBy(Pawn OtherPawn);

simulated function Vector GetEntryLocation()
{
	return Location;
}

simulated function SetDriving(bool B)
{
	if (bDriving != B)
	{
		bDriving = B;
		DrivingStatusChanged();
	}
}

function HandleDeadVehicleDriver();

simulated function DrivingStatusChanged()
{
	if (!bDriving)
	{
		Throttle = 0.0;
		Steering = 0.0;
		Rise = 0.0;
	}
}

simulated event ReplicatedEvent(name VarName)
{
	if (VarName == 'bDriving')
	{
		DrivingStatusChanged();
	}
	else if (VarName == 'Driver')
	{
		if ((PlayerReplicationInfo != None) && (Driver != None))
		{
			Driver.NotifyTeamChanged();
		}
	}
	else
	{
		Super.ReplicatedEvent(VarName);
	}
}

function NotifyDriverTakeHit(
	Controller InstigatedBy,
	Vector HitLocation,
	int Damage,
	class<DamageType> DamageType,
	Vector Momentum
);

defaultproperties
{
	bAttachDriver=True
	bRetryPathfindingWithDriver=True
	bDoExtraNetRelevancyTraces=True
	MomentumMult=1
	CrushedDamageType=class'DmgType_Crushed'
	MinCrushSpeed=20
	ForceCrushPenetration=10
	TurnTime=2
	bCanBeBaseForPawns=True
	bDontPossess=True
	bPathfindsAsVehicle=True
	SceneCapture=SceneCaptureCharacterComponent0
	DrawFrustum=DrawFrust0
	LandMovementState=PlayerDriving
	CylinderComponent=CollisionCylinder
	Components(0)=SceneCaptureCharacterComponent0
	Components(1)=DrawFrust0
	Components(2)=CollisionCylinder
	CollisionComponent=CollisionCylinder
}
