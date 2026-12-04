class Weapon extends Inventory
	native
	abstract
	config(Game)
	notplaceable;

enum EWeaponFireType
{
	EWFT_InstantHit,
	EWFT_Projectile,
	EWFT_Custom,
	EWFT_None
};

var byte CurrentFireMode;
var array<name> FiringStatesArray;
var array<EWeaponFireType> WeaponFireTypes;
var array<class<Projectile> > WeaponProjectiles;
var(Weapon) array<float> FireInterval;
var(Weapon) array<float> Spread;
var(Weapon) array<float> InstantHitDamage;
var(Weapon) array<float> InstantHitMomentum;
var array<class<DamageType> > InstantHitDamageTypes;
var(Weapon) float EquipTime;
var(Weapon) float PutDownTime;
var(Weapon) vector FireOffset;
var bool bWeaponPutDown;
var bool bCanThrow;
var bool bInstantHit;
var bool bMeleeWeapon;
var(Weapon) float WeaponRange;
var(Weapon) float ClothImpulseRadius;
var(Weapon) float ClothImpulseScale;
var(Weapon) editinline MeshComponent Mesh;
var(Weapon) float DefaultAnimSpeed;
var config databinding float Priority;
var AIController AIController;
var array<byte> ShouldFireOnRelease;
var float AIRating;
var float CachedMaxRange;

simulated event Destroyed()
{
	DetachWeapon();
	Super.Destroyed();
}

function ItemRemovedFromInvManager()
{
	DetachWeapon();
	if (IsActiveWeapon())
	{
		Instigator.SetWeapon(None);
	}
	Super.ItemRemovedFromInvManager();
}

simulated function bool IsActiveWeapon()
{
	if (InvManager != None)
	{
		return InvManager.IsActiveWeapon(self);
	}
	return false;
}

function HolderDied()
{
	ServerStopFire(CurrentFireMode);
}

simulated function bool DoOverrideNextWeapon()
{
	return false;
}

simulated function bool DoOverridePrevWeapon()
{
	return false;
}

function DropFrom(vector StartLocation, vector StartVelocity)
{
	if (!CanThrow())
	{
		return;
	}
	ForceEndFire();
	DetachWeapon();
	ClientWeaponThrown();
	Super.DropFrom(StartLocation, StartVelocity);
	GotoState('Inactive');
}

simulated function bool CanThrow()
{
	return bCanThrow;
}

reliable client simulated function ClientWeaponThrown()
{
	ForceEndFire();
	DetachWeapon();
	GotoState('Inactive');
}

simulated event bool IsFiring()
{
	return false;
}

simulated function bool DenyClientWeaponSet()
{
	return false;
}

simulated function DisplayDebug(HUD HUD, out float out_YL, out float out_YPos)
{
	local array<string> DebugInfo;
	local int I;

	GetWeaponDebug(DebugInfo);
	HUD.Canvas.SetDrawColor(0, 255, 0);
	for (I = 0; I < DebugInfo.Length; ++I)
	{
		HUD.Canvas.DrawText("  " @ DebugInfo[I]);
		out_YPos += out_YL;
		HUD.Canvas.SetPos(4, out_YPos);
	}
}

simulated function GetWeaponDebug(out array<string> DebugInfo)
{
	local string T;
	local int I;

	DebugInfo[DebugInfo.Length] = "Weapon:" $ GetItemName(string(self)) @
		"State:" $ string(GetStateName()) @ "Instigator:" $ string(Instigator) @ "Owner:" $ string(Owner);
	DebugInfo[DebugInfo.Length] = "IsFiring():" $ string(IsFiring()) @
		"CurrentFireMode:" $ string(CurrentFireMode) @ "bWeaponPutDown:" $ string(bWeaponPutDown);
	if (Instigator != None)
	{
		DebugInfo[DebugInfo.Length] = "ShotCount:" $ string(Instigator.ShotCount) @
			"FlashCount:" $ string(Instigator.FlashCount) @ "FlashLocation:" $ string(Instigator.FlashLocation);
	}
	T = "PendingFires:";
	for (I = 0; I < InvManager.PendingFire.Length; ++I)
	{
		T = T $ string(PendingFire(I)) $ " ";
	}
	DebugInfo[DebugInfo.Length] = T;
	if (Timers.Length > 0)
	{
		for (I = 0; I < Timers.Length; ++I)
		{
			DebugInfo[DebugInfo.Length] = ("Timer" @ string(Timers[I].FuncName) @
				string(Timers[I].Count) @ string(Timers[I].Rate) @
				string(int(Timers[I].Count / Timers[I].Rate * 100))) $ "%";
		}
	}
}

simulated function DumpWeaponDebugToLog()
{
	local array<string> DebugInfo;
	local int I;

	WeaponLog("Weapon:" @ string(self), string(GetFuncName()));
	GetWeaponDebug(DebugInfo);
	for (I = 0; I < DebugInfo.Length; ++I) {}
}

simulated function WeaponLog(coerce string Msg, coerce string FuncStr) {}

function ConsumeAmmo(byte FireModeNum);
function int AddAmmo(int Amount);

simulated function bool HasAmmo(byte FireModeNum, optional int Amount)
{
	return true;
}

simulated function bool HasAnyAmmo()
{
	return true;
}

simulated function bool PendingFire(int FireMode)
{
	if (InvManager != None)
	{
		return bool(InvManager.PendingFire[FireMode]);
	}
	return false;
}

simulated function SetPendingFire(int FireMode)
{
	if (InvManager != None)
	{
		InvManager.PendingFire[FireMode] = 1;
	}
}

simulated function ClearPendingFire(int FireMode)
{
	if (InvManager != None)
	{
		InvManager.PendingFire[FireMode] = 0;
	}
}

function class<Projectile> GetProjectileClass()
{
	return CurrentFireMode < WeaponProjectiles.Length ? WeaponProjectiles[CurrentFireMode] : None;
}

simulated function rotator AddSpread(rotator BaseAim)
{
	local vector X, Y, Z;
	local float CurrentSpread, RandY, RandZ;

	CurrentSpread = Spread[CurrentFireMode];
	if (CurrentSpread == 0)
	{
		return BaseAim;
	}
	GetAxes(BaseAim, X, Y, Z);
	RandY = FRand() - 0.5;
	RandZ = Sqrt(0.5 - Square(RandY)) * (FRand() - 0.5);
	return rotator(X + (RandY * CurrentSpread) * Y + (RandZ * CurrentSpread) * Z);
}

simulated function float MaxRange()
{
	local int I;

	if (CachedMaxRange > 0)
	{
		return CachedMaxRange;
	}
	if (bInstantHit)
	{
		CachedMaxRange = WeaponRange;
	}
	for (I = 0; I < WeaponProjectiles.Length; ++I)
	{
		if (WeaponProjectiles[I] != None)
		{
			CachedMaxRange = FMax(CachedMaxRange, WeaponProjectiles[I].static.GetRange());
		}
	}
	return CachedMaxRange;
}

function float GetDamageRadius()
{
	local class<Projectile> CurrentProjectileClass;

	CurrentProjectileClass = GetProjectileClass();
	if (CurrentProjectileClass == None)
	{
		return 0;
	}
	return CurrentProjectileClass.default.DamageRadius;
}

function GivenTo(Pawn ThisPawn, optional bool bDoNotActivate)
{
	Super.GivenTo(ThisPawn, bDoNotActivate);
	if (ThisPawn != None)
	{
		AIController = AIController(ThisPawn.Controller);
	}
	if (!bDoNotActivate && ThisPawn != None)
	{
		ClientWeaponSet(true);
	}
}

function float GetAIRating()
{
	return AIRating;
}

simulated function float GetWeaponRating()
{
	if (InvManager != None)
	{
		return InvManager.GetWeaponRatingFor(self);
	}
	if (!HasAnyAmmo())
	{
		return -1;
	}
	return 1;
}

function bool RecommendRangedAttack()
{
	return false;
}

function bool FocusOnLeader(bool bLeaderFiring)
{
	return false;
}

function bool RecommendLongRangedAttack()
{
	return false;
}

function float RangedAttackTime()
{
	return 0;
}

function bool CanAttack(Actor Other)
{
	return true;
}

function float SuggestAttackStyle()
{
	return 0;
}

function float SuggestDefenseStyle()
{
	return 0;
}

function bool FireOnRelease()
{
	return ShouldFireOnRelease.Length > 0 && ShouldFireOnRelease[CurrentFireMode] != 0;
}

simulated function AnimNodeSequence GetWeaponAnimNodeSeq()
{
	local AnimTree Tree;
	local AnimNodeSequence AnimSeq;
	local SkeletalMeshComponent SkelMesh;

	SkelMesh = SkeletalMeshComponent(Mesh);
	if (SkelMesh != None)
	{
		Tree = AnimTree(SkelMesh.Animations);
		if (Tree != None)
		{
			AnimSeq = AnimNodeSequence(Tree.Children[0].Anim);
		}
		else
		{
			AnimSeq = AnimNodeSequence(SkelMesh.Animations);
		}
		return AnimSeq;
	}
	return None;
}

simulated function WeaponPlaySound(SoundCue Sound, optional float NoiseLoudness)
{
	if (Sound == None || Instigator == None)
	{
		return;
	}
	Instigator.PlaySound(Sound, false, true);
}

simulated function PlayWeaponAnimation(name Sequence, float fDesiredDuration, optional bool bLoop,
	optional SkeletalMeshComponent SkelMesh)
{
	local AnimNodeSequence WeapNode;
	local AnimTree Tree;

	if (WorldInfo.NetMode == NM_DedicatedServer)
	{
		return;
	}
	if (SkelMesh == None)
	{
		SkelMesh = SkeletalMeshComponent(Mesh);
	}
	if (SkelMesh == None || GetWeaponAnimNodeSeq() == None)
	{
		return;
	}
	if (fDesiredDuration > 0)
	{
		SkelMesh.PlayAnim(Sequence, fDesiredDuration, bLoop);
	}
	else
	{
		Tree = AnimTree(SkelMesh.Animations);
		if (Tree != None)
		{
			WeapNode = AnimNodeSequence(Tree.Children[0].Anim);
		}
		else
		{
			WeapNode = AnimNodeSequence(SkelMesh.Animations);
		}
		WeapNode.SetAnim(Sequence);
		WeapNode.PlayAnim(bLoop, DefaultAnimSpeed);
	}
}

simulated function StopWeaponAnimation()
{
	local AnimNodeSequence AnimSeq;

	if (WorldInfo.NetMode == NM_DedicatedServer)
	{
		return;
	}
	AnimSeq = GetWeaponAnimNodeSeq();
	if (AnimSeq != None)
	{
		AnimSeq.StopAnim();
	}
}

simulated function PlayFireEffects(byte FireModeNum, optional vector HitLocation);
simulated function StopFireEffects(byte FireModeNum);
simulated function PlayFiringSound();

simulated function float GetFireInterval(byte FireModeNum)
{
	return FireInterval[FireModeNum] > 0 ? FireInterval[FireModeNum] : 0.01;
}

simulated function TimeWeaponFiring(byte FireModeNum)
{
	if (!IsTimerActive('RefireCheckTimer'))
	{
		SetTimer(GetFireInterval(FireModeNum), true, 'RefireCheckTimer');
	}
}

simulated function RefireCheckTimer();

simulated function TimeWeaponPutDown()
{
	SetTimer(PutDownTime > 0 ? PutDownTime : 0.01, false, 'WeaponIsDown');
}

simulated function TimeWeaponEquipping()
{
	SetTimer(EquipTime > 0 ? EquipTime : 0.01, false, 'WeaponEquipped');
}

simulated function Activate()
{
	if (!IsFiring())
	{
		GotoState('WeaponEquipping');
	}
}

simulated function PutDownWeapon()
{
	GotoState('WeaponPuttingDown');
}

function bool DenyPickupQuery(class<Inventory> ItemClass, Actor Pickup)
{
	return ItemClass == Class;
}

simulated function WeaponEmpty();

simulated function IncrementFlashCount()
{
	if (Instigator != None)
	{
		Instigator.IncrementFlashCount(self, CurrentFireMode);
	}
}

simulated function ClearFlashCount()
{
	if (Instigator != None)
	{
		Instigator.ClearFlashCount(self);
	}
}

function SetFlashLocation(vector HitLocation)
{
	if (Instigator != None)
	{
		Instigator.SetFlashLocation(self, CurrentFireMode, HitLocation);
	}
}

function ClearFlashLocation()
{
	if (Instigator != None)
	{
		Instigator.ClearFlashLocation(self);
	}
}

simulated function AttachWeaponTo(SkeletalMeshComponent MeshCpnt, optional name SocketName);
simulated function DetachWeapon();

simulated function GetViewAxes(out vector XAxis, out vector YAxis, out vector ZAxis)
{
	local rotator AimRot;

	AimRot = Instigator.GetBaseAimRotation();
	GetAxes(AimRot, XAxis, YAxis, ZAxis);
}

simulated function float AdjustFOVAngle(float FOVAngle)
{
	return FOVAngle;
}

reliable client simulated function ClientWeaponSet(bool bOptionalSet)
{
	if (Instigator == None || InvManager == None)
	{
		GotoState('PendingClientWeaponSet');
		return;
	}
	InvManager.ClientWeaponSet(self, bOptionalSet);
}

simulated function WeaponCalcCamera(float fDeltaTime, out vector out_CamLoc, out rotator out_CamRot);

simulated function StartFire(byte FireModeNum)
{
	if (Instigator == None || !Instigator.bNoWeaponFiring)
	{
		if (Role < ROLE_Authority)
		{
			ServerStartFire(FireModeNum);
		}
		BeginFire(FireModeNum);
	}
}

reliable server function ServerStartFire(byte FireModeNum)
{
	if (Instigator == None || !Instigator.bNoWeaponFiring)
	{
		BeginFire(FireModeNum);
	}
}

simulated function BeginFire(byte FireModeNum)
{
	SetPendingFire(FireModeNum);
}

simulated function StopFire(byte FireModeNum)
{
	EndFire(FireModeNum);
	if (Role < ROLE_Authority)
	{
		ServerStopFire(FireModeNum);
	}
}

reliable server function ServerStopFire(byte FireModeNum)
{
	EndFire(FireModeNum);
}

simulated function EndFire(byte FireModeNum)
{
	ClearPendingFire(FireModeNum);
}

simulated function ForceEndFire()
{
	local int I;

	for (I = 0; I < InvManager.PendingFire.Length; ++I)
	{
		if (PendingFire(I))
		{
			EndFire(byte(I));
		}
	}
}

simulated function SendToFiringState(byte FireModeNum)
{
	if (FireModeNum >= FiringStatesArray.Length)
	{
		WeaponLog("Invalid FireModeNum", "Weapon::SendToFiringState");
		return;
	}
	if (FiringStatesArray[FireModeNum] == 'None' || WeaponFireTypes[FireModeNum] == EWFT_None)
	{
		return;
	}
	SetCurrentFireMode(FireModeNum);
	GotoState(FiringStatesArray[FireModeNum]);
}

simulated function SetCurrentFireMode(byte FiringModeNum)
{
	CurrentFireMode = FiringModeNum;
	if (Instigator != None)
	{
		Instigator.SetFiringMode(FiringModeNum);
	}
}

simulated function FireModeUpdated(byte FiringMode, bool bViaReplication);

simulated function FireAmmunition()
{
	ConsumeAmmo(CurrentFireMode);
	PlayFiringSound();
	switch (WeaponFireTypes[CurrentFireMode])
	{
	case EWFT_InstantHit:
		InstantFire();
		break;
	case EWFT_Projectile:
		ProjectileFire();
		break;
	case EWFT_Custom:
		CustomFire();
		break;
	}
	NotifyWeaponFired(CurrentFireMode);
}

simulated function rotator GetAdjustedAim(vector StartFireLoc)
{
	local rotator R;

	if (Instigator != None)
	{
		R = Instigator.GetAdjustedAimFor(self, StartFireLoc);
	}
	return AddSpread(R);
}

simulated function float GetTraceRange()
{
	return WeaponRange;
}

simulated function Actor GetTraceOwner()
{
	return Instigator != None ? Instigator : self;
}

simulated function ImpactInfo CalcWeaponFire(vector StartTrace, vector EndTrace, optional out array<ImpactInfo> ImpactList)
{
	local vector HitLocation, HitNormal, Dir;
	local Actor HitActor;
	local TraceHitInfo HitInfo;
	local ImpactInfo CurrentImpact;
	local PortalTeleporter Portal;
	local float HitDist;
	local bool Cached_bProjTarget, Cached_bBlockActors;

	HitActor = GetTraceOwner().Trace(HitLocation, HitNormal, EndTrace, StartTrace, true, vect(0,0,0), HitInfo, TRACEFLAG_Bullet);
	if (HitActor == None)
	{
		HitLocation = EndTrace;
	}
	CurrentImpact.HitActor = HitActor;
	CurrentImpact.HitLocation = HitLocation;
	CurrentImpact.HitNormal = HitNormal;
	CurrentImpact.RayDir = Normal(EndTrace - StartTrace);
	CurrentImpact.HitInfo = HitInfo;
	CurrentImpact.TracedDistance = VSize(HitLocation - StartTrace);
	ImpactList[ImpactList.Length] = CurrentImpact;

	if (HitActor != None)
	{
		if (PassThroughDamage(HitActor, HitInfo))
		{
			Cached_bProjTarget = HitActor.bProjTarget;
			HitActor.bProjTarget = false;
			Cached_bBlockActors = HitActor.bBlockActors;
			HitActor.bBlockActors = false;
			HitDist = CurrentImpact.TracedDistance;
			Dir = Normal(EndTrace - StartTrace);
			CurrentImpact = CalcWeaponFire(HitLocation + 5 * Dir, EndTrace, ImpactList);
			HitActor.bProjTarget = Cached_bProjTarget;
			HitActor.bBlockActors = Cached_bBlockActors;
			CurrentImpact.TracedDistance += HitDist;
		}
		else
		{
			Portal = PortalTeleporter(HitActor);
			if (Portal != None && Portal.SisterPortal != None)
			{
				Dir = EndTrace - StartTrace;
				HitDist = VSize(HitLocation - StartTrace);
				StartTrace = Portal.TransformHitLocation(HitLocation);
				EndTrace = StartTrace + Portal.TransformVectorDir(Normal(Dir) * (VSize(Dir) - HitDist));
				CalcWeaponFire(StartTrace, EndTrace, ImpactList);
			}
		}
	}
	return CurrentImpact;
}

simulated function bool PassThroughDamage(Actor HitActor, optional TraceHitInfo HitInfo)
{
	if (!HitActor.bBlockActors)
	{
		return HitActor.IsA('Trigger') || HitActor.IsA('TriggerVolume');
	}
	return false;
}

simulated function InstantFire()
{
	local vector StartTrace, EndTrace;
	local array<ImpactInfo> ImpactList;
	local int Idx;
	local ImpactInfo RealImpact;

	StartTrace = Instigator.GetWeaponStartTraceLocation();
	EndTrace = StartTrace + vector(GetAdjustedAim(StartTrace)) * GetTraceRange();
	RealImpact = CalcWeaponFire(StartTrace, EndTrace, ImpactList);
	if (Role == ROLE_Authority)
	{
		SetFlashLocation(RealImpact.HitLocation);
	}
	for (Idx = 0; Idx < ImpactList.Length; ++Idx)
	{
		ProcessInstantHit(CurrentFireMode, ImpactList[Idx]);
	}
}

simulated function ProcessInstantHit(byte FiringMode, ImpactInfo Impact)
{
	if (Impact.HitActor != None)
	{
		Impact.HitActor.TakeDamage(int(InstantHitDamage[CurrentFireMode]), Instigator.Controller, Impact.HitLocation,
			InstantHitMomentum[FiringMode] * Impact.RayDir, InstantHitDamageTypes[FiringMode], Impact.HitInfo, self);
	}
}

simulated function Projectile ProjectileFire()
{
	local vector StartTrace, EndTrace, RealStartLoc, AimDir;
	local ImpactInfo TestImpact;
	local Projectile SpawnedProjectile;

	IncrementFlashCount();
	if (Role == ROLE_Authority)
	{
		StartTrace = Instigator.GetWeaponStartTraceLocation();
		AimDir = vector(GetAdjustedAim(StartTrace));
		RealStartLoc = GetPhysicalFireStartLoc(AimDir);
		if (StartTrace != RealStartLoc)
		{
			EndTrace = StartTrace + AimDir * GetTraceRange();
			TestImpact = CalcWeaponFire(StartTrace, EndTrace);
			AimDir = Normal(TestImpact.HitLocation - RealStartLoc);
		}
		SpawnedProjectile = Spawn(GetProjectileClass(), self,, RealStartLoc);
		if (SpawnedProjectile != None && !SpawnedProjectile.bDeleteMe)
		{
			SpawnedProjectile.Init(AimDir);
		}
		return SpawnedProjectile;
	}
	return None;
}

simulated function CustomFire();

simulated event vector GetMuzzleLoc()
{
	if (Instigator != None)
	{
		return Instigator.GetPawnViewLocation() + (FireOffset >> Instigator.GetViewRotation());
	}
	return Location;
}

simulated function vector GetPhysicalFireStartLoc(optional vector AimDir)
{
	local float MuzzleDist;
	local vector MuzzleLoc, PulledInMuzzleLoc, ExtraPullIn;

	MuzzleLoc = GetMuzzleLoc();
	if (Instigator == None || AimDir == vect(0,0,0))
	{
		return MuzzleLoc;
	}
	MuzzleDist = VSize2D(MuzzleLoc - Instigator.Location);
	if (MuzzleDist > Instigator.CylinderComponent.CollisionRadius)
	{
		PulledInMuzzleLoc = MuzzleLoc - MuzzleDist * AimDir;
		MuzzleDist = VSize2D(PulledInMuzzleLoc - Instigator.Location);
		if (MuzzleDist < Instigator.CylinderComponent.CollisionRadius)
		{
			MuzzleLoc = PulledInMuzzleLoc;
		}
		else
		{
			ExtraPullIn = Instigator.Location - PulledInMuzzleLoc;
			ExtraPullIn.Z = 0;
			ExtraPullIn = (2 + MuzzleDist - Instigator.CylinderComponent.CollisionRadius) * Normal(ExtraPullIn);
			MuzzleLoc = PulledInMuzzleLoc + ExtraPullIn;
		}
	}
	return MuzzleLoc;
}

simulated function bool TryPutDown()
{
	bWeaponPutDown = true;
	return true;
}

auto state Inactive
{
	simulated event BeginState(name PreviousStateName);

	reliable server function ServerStartFire(byte FireModeNum)
	{
		if (Instigator != None && Instigator.Weapon == self)
		{
			GotoState('Active');
			Global.ServerStartFire(FireModeNum);
		}
		else if (InvManager != None && InvManager.PendingWeapon == self)
		{
			InvManager.ChangedWeapon();
			SetPendingFire(FireModeNum);
		}
		else if (Instigator != None)
		{
			InvManager.ClientSyncWeapon(Instigator.Weapon);
		}
	}

	reliable server function ServerStopFire(byte FireModeNum)
	{
		ClearPendingFire(FireModeNum);
	}

	simulated function StartFire(byte FireModeNum);

	simulated function bool TryPutDown()
	{
		return false;
	}
}

simulated state Active
{
	simulated event BeginState(name PreviousStateName)
	{
		local int I;

		if (bWeaponPutDown)
		{
			PutDownWeapon();
		}
		else if (!HasAnyAmmo())
		{
			WeaponEmpty();
		}
		else
		{
			for (I = 0; I < InvManager.PendingFire.Length; ++I)
			{
				if (PendingFire(I))
				{
					BeginFire(byte(I));
					break;
				}
			}
		}
	}

	simulated function BeginFire(byte FireModeNum)
	{
		if (!bDeleteMe && Instigator != None)
		{
			Global.BeginFire(FireModeNum);
			if (PendingFire(FireModeNum) && HasAmmo(FireModeNum))
			{
				SendToFiringState(FireModeNum);
			}
		}
	}

	simulated function bool ReadyToFire(bool bFinished)
	{
		return true;
	}

	simulated function Activate();

	simulated function bool TryPutDown()
	{
		PutDownWeapon();
		return true;
	}
}

simulated state WeaponFiring
{
	simulated event bool IsFiring()
	{
		return true;
	}

	simulated function RefireCheckTimer()
	{
		if (bWeaponPutDown)
		{
			PutDownWeapon();
			return;
		}
		if (ShouldRefire())
		{
			FireAmmunition();
			return;
		}
		HandleFinishedFiring();
	}

	simulated event BeginState(name PreviousStateName)
	{
		FireAmmunition();
		TimeWeaponFiring(CurrentFireMode);
	}

	simulated event EndState(name NextStateName)
	{
		ClearFlashCount();
		ClearFlashLocation();
		ClearTimer('RefireCheckTimer');
		NotifyWeaponFinishedFiring(CurrentFireMode);
	}
}

simulated function HandleFinishedFiring()
{
	GotoState('Active');
}

function NotifyWeaponFired(byte FireMode)
{
	if (AIController != None)
	{
		AIController.NotifyWeaponFired(self, FireMode);
	}
}

function NotifyWeaponFinishedFiring(byte FireMode)
{
	if (AIController != None)
	{
		AIController.NotifyWeaponFinishedFiring(self, FireMode);
	}
}

simulated function bool ShouldRefire()
{
	if (!HasAmmo(CurrentFireMode))
	{
		return false;
	}
	return StillFiring(CurrentFireMode);
}

simulated function bool StillFiring(byte FireMode)
{
	return PendingFire(FireMode);
}

simulated state WeaponEquipping
{
	simulated event BeginState(name PreviousStateName)
	{
		TimeWeaponEquipping();
		bWeaponPutDown = false;
	}

	simulated function Activate();

	simulated event EndState(name NextStateName)
	{
		ClearTimer('WeaponEquipped');
	}

	simulated function WeaponEquipped()
	{
		if (bWeaponPutDown)
		{
			PutDownWeapon();
		}
		else
		{
			GotoState('Active');
		}
	}
}

simulated state WeaponPuttingDown
{
	simulated event BeginState(name PreviousStateName)
	{
		TimeWeaponPutDown();
		bWeaponPutDown = false;
		ForceEndFire();
	}

	simulated function WeaponIsDown()
	{
		if (InvManager.CancelWeaponChange())
		{
			return;
		}
		DetachWeapon();
		GotoState('Inactive');
		InvManager.ChangedWeapon();
	}

	simulated function bool TryPutDown()
	{
		return false;
	}

	simulated event EndState(name NextStateName)
	{
		ClearTimer('WeaponIsDown');
	}
}

state PendingClientWeaponSet
{
	simulated function PendingWeaponSetTimer()
	{
		ClientWeaponSet(true);
	}

	simulated event BeginState(name PreviousStateName)
	{
		SetTimer(0.05, true, 'PendingWeaponSetTimer');
	}

	simulated event EndState(name NextStateName)
	{
		ClearTimer('PendingWeaponSetTimer');
	}
}

defaultproperties
{
	EquipTime=0.33
	PutDownTime=0.33
	bCanThrow=True
	WeaponRange=16384
	ClothImpulseRadius=0.5
	ClothImpulseScale=400
	DefaultAnimSpeed=1
	Priority=-1
	AIRating=0.5
	ItemName="Weapon"
	RespawnTime=30
	bReplicateInstigator=True
	bOnlyDirtyReplication=False
	Components.Empty
}
