class SVehicle extends Vehicle
	abstract
	config(Game)
	native(Physics)
	nativereplication
	placeable
	hidecategories(Navigation);

struct native VehicleState
{
	var Actor.RigidBodyState RBState;
	var byte ServerBrake;
	var byte ServerGas;
	var byte ServerSteering;
	var byte ServerRise;
	var bool bServerHandbrake;
	var int ServerView;
};

var() const export noclear editinline SVehicleSimBase SimObj;
var() export editinline array<SVehicleWheel> Wheels;
var() Vector COMOffset;
var() Vector InertiaTensorMultiplier;
var(UprightConstraint) bool bStayUpright;
var bool bUseSuspensionAxis;
var bool bUpdateWheelShapes;
var const bool bVehicleOnGround;
var const bool bVehicleOnWater;
var const bool bIsInverted;
var const bool bChassisTouchingGround;
var const bool bWasChassisTouchingGroundLastTick;
var bool bCanFlip;
var bool bFlipRight;
var bool bIsUprighting;
var bool bOutputHandbrake;
var bool bHoldingDownHandbrake;
var(UprightConstraint) float StayUprightRollResistAngle;
var(UprightConstraint) float StayUprightPitchResistAngle;
var(UprightConstraint) float StayUprightStiffness;
var(UprightConstraint) float StayUprightDamping;
var export editinline RB_StayUprightSetup StayUprightConstraintSetup;
var export editinline RB_ConstraintInstance StayUprightConstraintInstance;
var float HeavySuspensionShiftPercent;
var() float MaxSpeed;
var() float MaxAngularVelocity;
var const float TimeOffGround;
var(Uprighting) float UprightLiftStrength;
var(Uprighting) float UprightTorqueStrength;
var(Uprighting) float UprightTime;
var float UprightStartTime;
var(Sounds) const export editconst editinline AudioComponent EngineSound;
var(Sounds) const export editconst editinline AudioComponent SquealSound;
var(Sounds) SoundCue CollisionSound;
var(Sounds) SoundCue EnterVehicleSound;
var(Sounds) SoundCue ExitVehicleSound;
var(Sounds) float CollisionIntervalSecs;
var(Sounds) const float SquealThreshold;
var(Sounds) const float SquealLatThreshold;
var(Sounds) const float LatAngleVolumeMult;
var(Sounds) const float EngineStartOffsetSecs;
var(Sounds) const float EngineStopOffsetSecs;
var float LastCollisionSoundTime;
var float OutputBrake;
var float OutputGas;
var float OutputSteering;
var float OutputRise;
var float ForwardVel;
var int NumPoweredWheels;
var() Vector BaseOffset;
var() float CamDist;
var int DriverViewPitch;
var int DriverViewYaw;
var const native VehicleState VState;
var const native float AngErrorAccumulator;
var float RadialImpulseScaling;

replication
{
	if (Physics == PHYS_RigidBody)
		VState;
}

native final function SetWheelCollision(int WheelNum, bool bCollision);

simulated event PostBeginPlay()
{
	Super.PostBeginPlay();
	if (EngineSound != None)
	{
		EngineSound.bShouldRemainActiveIfDropped = true;
	}
	if ((CollisionSound != None) && (CollisionIntervalSecs <= 0.0))
	{
		CollisionIntervalSecs = (CollisionSound.GetCueDuration() / WorldInfo.TimeDilation);
	}
}

simulated event PostInitAnimTree(SkeletalMeshComponent SkelComp)
{
	local int WheelIndex;
	local SVehicleWheel Wheel;

	Super.PostInitAnimTree(SkelComp);
	if (SkelComp == Mesh)
	{
		WheelIndex = 0;
		while (WheelIndex < Wheels.Length)
		{
			Wheel = Wheels[WheelIndex];
			Wheel.WheelControl = SkelControlWheel(Mesh.FindSkelControl(Wheel.SkelControlName));
			WheelIndex++;
		}
	}
}

simulated event Destroyed()
{
	Super.Destroyed();
	StopVehicleSounds();
}

simulated function TurnOff()
{
	Super.TurnOff();
	StopVehicleSounds();
}

simulated function StopVehicleSounds()
{
	if (EngineSound != None)
	{
		EngineSound.Stop();
	}
	if (SquealSound != None)
	{
		SquealSound.Stop();
	}
}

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
	local Vector HitLocation;
	local Vector Dir;
	local Vector NewDir;
	local float Dist;
	local float DamageScale;
	local Actor.TraceHitInfo HitInfo;

	if (Role < ROLE_Authority)
	{
		return;
	}
	HitLocation = Location;
	Dir = (Location - HurtOrigin);
	CheckHitInfo(HitInfo, Mesh, Dir, HitLocation);
	NewDir = (HitLocation - HurtOrigin);
	Dist = VSize(NewDir);
	if (bFullDamage)
	{
		DamageScale = 1.0;
	}
	else if (Dist > DamageRadius)
	{
		return;
	}
	else
	{
		DamageScale = FMax(0.0, (1.0 - (Dist / DamageRadius)));
	}
	RadialImpulseScaling = DamageScale;
	TakeDamage(int((DamageScale * BaseDamage)), InstigatedBy, HitLocation, ((DamageScale * Momentum) * Normal(Dir)), DamageType, HitInfo, DamageCauser);
	RadialImpulseScaling = 1.0;
	if (Health > 0)
	{
		DriverRadiusDamage(BaseDamage, DamageRadius, InstigatedBy, DamageType, Momentum, HurtOrigin, DamageCauser);
	}
}

native function InitVehicleRagdoll(SkeletalMesh RagdollMesh, PhysicsAsset RagdollPhysAsset, Vector ActorMove);

function AddVelocity(
	Vector NewVelocity,
	Vector HitLocation,
	class<DamageType> DamageType,
	optional Actor.TraceHitInfo HitInfo
)
{
	if (!IsZero(NewVelocity))
	{
		NewVelocity = ((((RadialImpulseScaling * MomentumMult) * DamageType.default.VehicleMomentumScaling) * DamageType.default.KDamageImpulse) * Normal(NewVelocity));
		if ((!bIgnoreForces) && (!IsZero(NewVelocity)))
		{
			if (Location.Z > WorldInfo.StallZ)
			{
				NewVelocity.Z = FMin(NewVelocity.Z, 0.0);
			}
			if (InGodMode())
			{
				NewVelocity *= 0.25;
			}
			Mesh.AddImpulse(NewVelocity, HitLocation);
		}
	}
	RadialImpulseScaling = 1.0;
}

function bool Died(Controller Killer, class<DamageType> DamageType, Vector HitLocation)
{
	if (Super.Died(Killer, DamageType, HitLocation))
	{
		bDriving = false;
		AddVelocity(TearOffMomentum, HitLocation, DamageType);
		return true;
	}
	return false;
}

simulated function bool CalcCamera(float fDeltaTime, out Vector out_CamLoc, out Rotator out_CamRot, out float out_FOV)
{
	local Vector pos;
	local Vector HitLocation;
	local Vector HitNormal;

	GetActorEyesViewPoint(out_CamLoc, out_CamRot);
	out_CamLoc += BaseOffset;
	pos = (out_CamLoc - (vector(out_CamRot) * CamDist));
	if (Trace(HitLocation, HitNormal, pos, out_CamLoc, false, vect(0.0, 0.0, 0.0)) != None)
	{
		out_CamLoc = (HitLocation + (HitNormal * 2.0));
	}
	else
	{
		out_CamLoc = pos;
	}
	return true;
}

simulated function name GetDefaultCameraMode(PlayerController RequestedBy)
{
	return 'Default';
}

function bool TryToDrive(Pawn P)
{
	if ((bIsInverted && (!bVehicleOnGround)) && (VSize(Velocity) <= 0.1))
	{
		if (bCanFlip)
		{
			bIsUprighting = true;
			UprightStartTime = WorldInfo.TimeSeconds;
		}
		return false;
	}
	return Super.TryToDrive(P);
}

native simulated function bool HasWheelsOnGround();

simulated function StartEngineSound()
{
	if (EngineSound != None)
	{
		EngineSound.Play();
	}
	ClearTimer('StartEngineSound');
	ClearTimer('StopEngineSound');
}

simulated function StartEngineSoundTimed()
{
	if (EngineStartOffsetSecs > 0.0)
	{
		ClearTimer('StopEngineSound');
		SetTimer(EngineStartOffsetSecs, false, 'StartEngineSound');
	}
	else
	{
		StartEngineSound();
	}
}

simulated function StopEngineSound()
{
	if (EngineSound != None)
	{
		EngineSound.Stop();
	}
	ClearTimer('StartEngineSound');
	ClearTimer('StopEngineSound');
}

simulated function StopEngineSoundTimed()
{
	if (EngineStopOffsetSecs > 0.0)
	{
		ClearTimer('StartEngineSound');
		SetTimer(EngineStopOffsetSecs, false, 'StopEngineSound');
	}
	else
	{
		StopEngineSound();
	}
}

simulated function VehiclePlayEnterSound()
{
	if (EnterVehicleSound != None)
	{
		PlaySound(EnterVehicleSound);
	}
	StartEngineSoundTimed();
}

simulated function VehiclePlayExitSound()
{
	if (ExitVehicleSound != None)
	{
		PlaySound(ExitVehicleSound);
	}
	StopEngineSoundTimed();
}

simulated function DrivingStatusChanged()
{
	bUpdateWheelShapes = true;
	if (bDriving)
	{
		VehiclePlayEnterSound();
	}
	else if (Health > 0)
	{
		VehiclePlayExitSound();
	}
}

simulated event RigidBodyCollision(
	PrimitiveComponent HitComponent,
	PrimitiveComponent OtherComponent,
	const out Actor.CollisionImpactData RigidCollisionData,
	int ContactIndex
)
{
	if ((WorldInfo.TimeSeconds - LastCollisionSoundTime) > CollisionIntervalSecs)
	{
		PlaySound(CollisionSound, true);
		LastCollisionSoundTime = WorldInfo.TimeSeconds;
	}
}

simulated event SuspensionHeavyShift(float Delta);

function PostTeleport(Teleporter OutTeleporter)
{
	Mesh.SetRBPosition(Location);
}

simulated function DisplayDebug(HUD HUD, out float out_YL, out float out_YPos)
{
	local array<string> DebugInfo;
	local int I;

	Super.DisplayDebug(HUD, out_YL, out_YPos);
	GetSVehicleDebug(DebugInfo);
	HUD.Canvas.SetDrawColor(0, 255, 0);
	I = 0;
	while (I < DebugInfo.Length)
	{
		HUD.Canvas.DrawText(("  " @ DebugInfo[I]));
		out_YPos += out_YL;
		HUD.Canvas.SetPos(4.0, out_YPos);
		I++;
	}
}

simulated function DisplayWheelsDebug(HUD HUD, float YL)
{
	local int I;
	local int J;
	local Vector WorldLoc;
	local Vector ScreenLoc;
	local Vector X;
	local Vector Y;
	local Vector Z;
	local Color SaveColor;
	local float LastForceValue;
	local float GraphScale;
	local float ForceValue;
	local Vector ForceValueLoc;

	if (SimObj == None)
	{
		return;
	}
	GraphScale = 100.0;
	SaveColor = HUD.Canvas.DrawColor;
	I = 0;
	while (I < Wheels.Length)
	{
		GetAxes(Rotation, X, Y, Z);
		WorldLoc = (Location + (Wheels[I].WheelPosition >> Rotation));
		ScreenLoc = HUD.Canvas.Project(WorldLoc);
		if ((((ScreenLoc.X >= 0.0) && (ScreenLoc.X < HUD.Canvas.ClipX)) && (ScreenLoc.Y >= 0.0)) && (ScreenLoc.Y < HUD.Canvas.ClipY))
		{
			HUD.Canvas.DrawColor = MakeColor(255, 255, 255, 255);
			HUD.Draw2DLine(int(ScreenLoc.X), int(ScreenLoc.Y), int((ScreenLoc.X + GraphScale)), int(ScreenLoc.Y), MakeColor(0, 0, 255, 255));
			HUD.Canvas.SetPos((ScreenLoc.X + GraphScale), ScreenLoc.Y);
			HUD.Canvas.DrawText(string((3.1415927 * 0.5)));
			HUD.Draw2DLine(int(ScreenLoc.X), int(ScreenLoc.Y), int(ScreenLoc.X), int((ScreenLoc.Y - GraphScale)), MakeColor(0, 0, 255, 255));
			HUD.Canvas.SetPos(ScreenLoc.X, (ScreenLoc.Y - GraphScale));
			HUD.Canvas.DrawText(string(SimObj.WheelLatExtremumValue));
			LastForceValue = 0.0;
			J = 0;
			while (float(J) <= GraphScale)
			{
				ForceValue = HermiteEval((float(J) * ((3.1415927 * 0.5) / GraphScale)));
				ForceValue = ((ForceValue / SimObj.WheelLatExtremumValue) * GraphScale);
				HUD.Draw2DLine(int((ScreenLoc.X + float((J - 1)))), int((ScreenLoc.Y - LastForceValue)), int((ScreenLoc.X + float(J))), int((ScreenLoc.Y - ForceValue)), MakeColor(0, 255, 0, 255));
				LastForceValue = ForceValue;
				J++;
			}
			ForceValue = HermiteEval(Abs(Wheels[I].LatSlipAngle));
			ForceValueLoc.X = (ScreenLoc.X + ((Abs(Wheels[I].LatSlipAngle) / (3.1415927 * 0.5)) * GraphScale));
			ForceValueLoc.Y = (ScreenLoc.Y - ((ForceValue / SimObj.WheelLatExtremumValue) * GraphScale));
			HUD.Draw2DLine(int((ForceValueLoc.X - 5.0)), int(ForceValueLoc.Y), int((ForceValueLoc.X + 5.0)), int(ForceValueLoc.Y), MakeColor(255, 0, 0, 255));
			HUD.Draw2DLine(int(ForceValueLoc.X), int((ForceValueLoc.Y - 5.0)), int(ForceValueLoc.X), int((ForceValueLoc.Y + 5.0)), MakeColor(255, 0, 0, 255));
			HUD.Canvas.SetPos(ScreenLoc.X, ForceValueLoc.Y);
			HUD.Canvas.DrawText(string(ForceValue));
			HUD.Canvas.SetPos(ForceValueLoc.X, (ScreenLoc.Y + YL));
			HUD.Canvas.DrawText(string(Wheels[I].LatSlipAngle));
		}
		I++;
	}
	HUD.Canvas.DrawColor = SaveColor;
}

simulated function float HermiteEval(float Slip)
{
	local float LatExtremumSlip;
	local float LatExtremumValue;
	local float LatAsymptoteSlip;
	local float LatAsymptoteValue;
	local float SlipSquared;
	local float SlipCubed;
	local float C0;
	local float C1;
	local float C3;

	LatExtremumSlip = SimObj.WheelLatExtremumSlip;
	LatExtremumValue = SimObj.WheelLatExtremumValue;
	LatAsymptoteSlip = SimObj.WheelLatAsymptoteSlip;
	LatAsymptoteValue = SimObj.WheelLatAsymptoteValue;
	if (Slip < LatExtremumSlip)
	{
		Slip /= LatExtremumSlip;
		SlipSquared = (Slip * Slip);
		SlipCubed = (SlipSquared * Slip);
		C3 = ((-2.0 * SlipCubed) + (3.0 * SlipSquared));
		C1 = ((SlipCubed - (2.0 * SlipSquared)) + Slip);
		return (C1 + C3) * LatExtremumValue;
	}
	else if (Slip > LatAsymptoteSlip)
	{
		return LatAsymptoteValue;
	}
	else
	{
		Slip /= (LatAsymptoteSlip - LatExtremumSlip);
		Slip -= LatExtremumSlip;
		SlipSquared = (Slip * Slip);
		SlipCubed = (SlipSquared * Slip);
		C3 = ((-2.0 * SlipCubed) + (3.0 * SlipSquared));
		C0 = (((2.0 * SlipCubed) - (3.0 * SlipSquared)) + 1.0);
		return (C0 * LatExtremumValue) + (C3 * LatAsymptoteValue);
	}
}

simulated function GetSVehicleDebug(out array<string> DebugInfo)
{
	DebugInfo[DebugInfo.Length] = "----Vehicle----: ";
	DebugInfo[DebugInfo.Length] = (((("Speed: " $ string(VSize(Velocity))) $ " Unreal -- ") $ string((VSize(Velocity) * 0.0426125))) $ " MPH");
	if (Wheels.Length > 0)
	{
		DebugInfo[DebugInfo.Length] = ("MotorTorque: " $ string(Wheels[0].MotorTorque));
	}
	DebugInfo[DebugInfo.Length] = ("Throttle: " $ string(OutputGas));
	DebugInfo[DebugInfo.Length] = ("Brake: " $ string(OutputBrake));
}

defaultproperties
{
	Begin Object Class=RB_ConstraintInstance Name=MyStayUprightConstraintInstance
	End Object

	Begin Object Class=RB_StayUprightSetup Name=MyStayUprightSetup
	End Object

	Begin Object Class=SkeletalMeshComponent Name=SVehicleMesh
		bUseSingleBodyPhysics=1
		bForceDiscardRootMotion=True
		CollideActors=True
		BlockActors=True
		BlockZeroExtent=True
		BlockNonZeroExtent=True
		BlockRigidBody=True
		RBChannel=RBCC_Vehicle
		RBCollideWithChannels=(Default=True,Vehicle=True,GameplayPhysics=True,EffectPhysics=True)
		bNotifyRigidBodyCollision=True
		ScriptRigidBodyCollisionThreshold=250
	End Object

	InertiaTensorMultiplier=(X=1,Y=1,Z=1)
	bCanFlip=True
	StayUprightConstraintSetup=MyStayUprightSetup
	StayUprightConstraintInstance=MyStayUprightConstraintInstance
	HeavySuspensionShiftPercent=0.5
	MaxSpeed=2500
	MaxAngularVelocity=75000
	UprightLiftStrength=225
	UprightTorqueStrength=50
	UprightTime=1.5
	SquealThreshold=250
	SquealLatThreshold=250
	LatAngleVolumeMult=1
	EngineStartOffsetSecs=2
	EngineStopOffsetSecs=1
	BaseOffset=(X=0,Y=0,Z=128)
	CamDist=512
	RadialImpulseScaling=1
	SceneCapture=SceneCaptureCharacterComponent0
	DrawFrustum=DrawFrust0
	Mesh=SVehicleMesh
	CylinderComponent=CollisionCylinder
	bNetInitialRotation=True
	bBlocksTeleport=True
	bEdShouldSnap=True
	Components(0)=SceneCaptureCharacterComponent0
	Components(1)=DrawFrust0
	Components(2)=CollisionCylinder
	Components(3)=SVehicleMesh
	Physics=PHYS_RigidBody
	TickGroup=TG_PostAsyncWork
	CollisionComponent=SVehicleMesh
}
