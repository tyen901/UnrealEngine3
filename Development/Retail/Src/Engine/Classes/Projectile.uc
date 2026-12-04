class Projectile extends Actor
	abstract
	native
	notplaceable;

var float Speed;
var float MaxSpeed;
var bool bSwitchToZeroCollision;
var bool bBlockedByInstigator;
var bool bBegunPlay;
var bool bRotationFollowsVelocity;
var bool bNotBlockedByShield;
var Actor ZeroCollider;
var PrimitiveComponent ZeroColliderComponent;
var float Damage;
var float DamageRadius;
var float MomentumTransfer;
var class<DamageType> MyDamageType;
var SoundCue SpawnSound;
var SoundCue ImpactSound;
var Controller InstigatorController;
var Actor ImpactedActor;
var float NetCullDistanceSquared;
var CylinderComponent CylinderComponent;

cpptext
{
	void BoundProjectileVelocity();
	virtual UBOOL ShrinkCollision(AActor* HitActor, UPrimitiveComponent* HitComponent, const FVector& StartLocation);
	virtual void GrowCollision();
	virtual AProjectile* GetAProjectile() { return this; }
	virtual const AProjectile* GetAProjectile() const { return this; }
	virtual void processHitWall(FCheckResult const& Hit, FLOAT TimeSlice = 0.f);
	virtual UBOOL IsNetRelevantFor(APlayerController* RealViewer, AActor* Viewer, const FVector& SrcLocation);
	virtual FLOAT GetNetPriority(const FVector& ViewPos, const FVector& ViewDir, AActor* Viewer,
		UActorChannel* InChannel, FLOAT Time, UBOOL bLowBandwidth);
	virtual UBOOL IgnoreBlockingBy(const AActor* Other) const;
	virtual void physProjectile(FLOAT DeltaTime, INT Iterations);
}

event bool EncroachingOn(Actor Other)
{
	if (Brush(Other) != None)
	{
		return true;
	}
	return false;
}

event PreBeginPlay()
{
	if (Instigator != None)
	{
		InstigatorController = Instigator.Controller;
	}
	Super.PreBeginPlay();
	if (!bDeleteMe && InstigatorController != None &&
		InstigatorController.ShotTarget != None && InstigatorController.ShotTarget.Controller != None)
	{
		InstigatorController.ShotTarget.Controller.ReceiveProjectileWarning(self);
	}
}

simulated event PostBeginPlay()
{
	bBegunPlay = true;
}

function Init(vector Direction)
{
	SetRotation(rotator(Direction));
	Velocity = Speed * Direction;
}

simulated native function byte GetTeamNum();

simulated function bool CanSplash()
{
	return bBegunPlay;
}

function Reset()
{
	Destroy();
}

simulated function bool HurtRadius(float DamageAmount, float InDamageRadius, class<DamageType> DamageType,
	float Momentum, vector HurtOrigin, optional Actor IgnoredActor,
	optional Controller InstigatedByController = Instigator != None ? Instigator.Controller : None,
	optional bool bDoFullDamage)
{
	local bool bCausedDamage, bResult;

	if (bHurtEntry)
	{
		return false;
	}
	bCausedDamage = false;
	if (InstigatedByController == None)
	{
		InstigatedByController = InstigatorController;
	}
	if (ImpactedActor != None && ImpactedActor != self)
	{
		ImpactedActor.TakeRadiusDamage(InstigatedByController, DamageAmount, InDamageRadius,
			DamageType, Momentum, HurtOrigin, true, self);
		bCausedDamage = ImpactedActor.bProjTarget;
	}
	bResult = Super.HurtRadius(DamageAmount, InDamageRadius, DamageType, Momentum, HurtOrigin,
		ImpactedActor, InstigatedByController, bDoFullDamage);
	return bResult || bCausedDamage;
}

simulated singular event Touch(Actor Other, PrimitiveComponent OtherComp, vector HitLocation, vector HitNormal)
{
	if (Other == None || Other.bDeleteMe)
	{
		return;
	}
	if (Other.StopsProjectile(self) && (Role == ROLE_Authority || bBegunPlay) &&
		(bBlockedByInstigator || Other != Instigator))
	{
		ImpactedActor = Other;
		ProcessTouch(Other, HitLocation, HitNormal);
		ImpactedActor = None;
	}
}

simulated function ProcessTouch(Actor Other, vector HitLocation, vector HitNormal)
{
	if (Other != Instigator)
	{
		Explode(HitLocation, HitNormal);
	}
}

simulated singular event HitWall(vector HitNormal, Actor Wall, PrimitiveComponent WallComp)
{
	ImpactedActor = Wall;
	if (!Wall.bStatic && !Wall.bWorldGeometry && DamageRadius == 0)
	{
		Wall.TakeDamage(int(Damage), InstigatorController, Location, MomentumTransfer * Normal(Velocity),
			MyDamageType,, self);
	}
	Explode(Location, HitNormal);
	ImpactedActor = None;
}

simulated event EncroachedBy(Actor Other)
{
	HitWall(Normal(Location - Other.Location), Other, None);
}

simulated function Explode(vector HitLocation, vector HitNormal)
{
	if (Damage > 0 && DamageRadius > 0)
	{
		if (Role == ROLE_Authority)
		{
			MakeNoise(1);
		}
		HurtRadius(Damage, DamageRadius, MyDamageType, MomentumTransfer, HitLocation);
	}
	Destroy();
}

final simulated function RandSpin(float SpinRate)
{
	DesiredRotation = RotRand();
	RotationRate.Yaw = int(SpinRate * 2 * FRand() - SpinRate);
	RotationRate.Pitch = int(SpinRate * 2 * FRand() - SpinRate);
	RotationRate.Roll = int(SpinRate * 2 * FRand() - SpinRate);
}

function bool IsStationary()
{
	return false;
}

simulated event FellOutOfWorld(class<DamageType> DmgType)
{
	Explode(Location, vect(0,0,1));
}

simulated function float GetTimeToLocation(vector TargetLoc)
{
	return VSize(TargetLoc - Location) / Speed;
}

simulated static function float StaticGetTimeToLocation(vector TargetLoc, vector StartLoc, Controller RequestedBy)
{
	return VSize(TargetLoc - StartLoc) / default.Speed;
}

simulated static function float GetRange()
{
	if (default.LifeSpan == 0)
	{
		return 15000;
	}
	return default.MaxSpeed * default.LifeSpan;
}

defaultproperties
{
	Begin Object Class=SpriteComponent Name=Sprite
		HiddenGame=True
		AlwaysLoadOnClient=False
		AlwaysLoadOnServer=False
	End Object
	Begin Object Class=CylinderComponent Name=CollisionCylinder
		CollisionHeight=0
		CollisionRadius=0
	End Object
	Components.Add(Sprite)
	Components.Add(CollisionCylinder)
	CylinderComponent=CollisionCylinder
	CollisionComponent=CollisionCylinder

	Speed=2000
	MaxSpeed=2000
	bBlockedByInstigator=True
	DamageRadius=220
	MyDamageType=class'DamageType'
	NetCullDistanceSquared=400000000
	bNetTemporary=True
	bReplicateInstigator=True
	bGameRelevant=True
	bCanBeDamaged=True
	bCollideActors=True
	bCollideWorld=True
	Physics=PHYS_Projectile
	RemoteRole=ROLE_SimulatedProxy
	NetPriority=2.5
	LifeSpan=14
}
