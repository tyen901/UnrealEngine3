class PhysicsVolume extends Volume
	native
	nativereplication
	placeable
	hidecategories(Navigation, Object, Movement, Display);

cpptext
{
	INT* GetOptimizedRepList(BYTE* Recent, FPropertyRetirement* Retire, INT* Ptr, UPackageMap* Map, UActorChannel* Channel);
	virtual void SetZone(UBOOL bTest, UBOOL bForceRefresh);
	virtual UBOOL ShouldTrace(UPrimitiveComponent* Primitive, AActor* SourceActor, DWORD TraceFlags);
	virtual UBOOL WillHurt(APawn* Pawn);
	FVector GetZoneVelocityForActor(AActor* Actor);
	FLOAT GetVolumeRBGravityZ() { return GetGravityZ(); }

#if WITH_EDITOR
	virtual void CheckForErrors();
#endif
}

var() interp Vector ZoneVelocity;
var() bool bVelocityAffectsWalking;
var() bool bPainCausing;
var bool BACKUP_bPainCausing;
var() bool bDestructive;
var() bool bNoInventory;
var() bool bMoveProjectiles;
var() bool bBounceVelocity;
var() bool bNeutralZone;
var() bool bCrowdAgentsPlayDeathAnim;
var() bool bPhysicsOnContact;
var bool bWaterVolume;
var() float GroundFriction;
var() float TerminalVelocity;
var() float DamagePerSec;
var() class<DamageType> DamageType<AllowAbstract>;
var() int Priority;
var() float FluidFriction;
var() float RigidBodyDamping;
var() float MaxDampingForce;
var Info PainTimer;
var Controller DamageInstigator;
var PhysicsVolume NextPhysicsVolume;

native noexport function float GetGravityZ();

simulated event PostBeginPlay()
{
	Super.PostBeginPlay();
	BACKUP_bPainCausing = bPainCausing;
	if (Role < ROLE_Authority)
	{
		return;
	}
	if (bPainCausing)
	{
		PainTimer = Spawn(class'VolumeTimer', self);
	}
}

function Reset()
{
	bPainCausing = BACKUP_bPainCausing;
	bForceNetUpdate = true;
}

event PhysicsChangedFor(Actor Other);

event ActorEnteredVolume(Actor Other);

event ActorLeavingVolume(Actor Other);

event PawnEnteredVolume(Pawn Other);

event PawnLeavingVolume(Pawn Other);

simulated function OnToggle(SeqAct_Toggle inAction)
{
	Super.OnToggle(inAction);
	if (inAction.InputLinks[0].bHasImpulse)
	{
		bPainCausing = BACKUP_bPainCausing;
	}
	else if (inAction.InputLinks[1].bHasImpulse)
	{
		bPainCausing = false;
	}
	else if (inAction.InputLinks[2].bHasImpulse)
	{
		bPainCausing = !bPainCausing && BACKUP_bPainCausing;
	}
}

function TimerPop(VolumeTimer T)
{
	local Actor A;

	if (T == PainTimer)
	{
		if (!bPainCausing)
		{
			return;
		}
		foreach TouchingActors(class'Actor', A)
		{
			if (A.bCanBeDamaged && !A.bStatic)
			{
				CausePainTo(A);
			}
		}
	}
}

simulated event Touch(Actor Other, PrimitiveComponent OtherComp, Vector HitLocation, Vector HitNormal)
{
	Super.Touch(Other, OtherComp, HitLocation, HitNormal);
	if (Other == None || Other.bStatic)
	{
		return;
	}
	if (bNoInventory && DroppedPickup(Other) != None && Other.Owner == None)
	{
		Other.LifeSpan = 1.5;
		return;
	}
	if (bMoveProjectiles && (ZoneVelocity != vect(0,0,0)))
	{
		if (Other.Physics == PHYS_Projectile)
		{
			Other.Velocity += ZoneVelocity;
		}
		else if (Other.Base == None && Other.IsA('Emitter') && Other.Physics == PHYS_None)
		{
			Other.SetPhysics(PHYS_Projectile);
			Other.Velocity += ZoneVelocity;
		}
	}
	if (bPainCausing)
	{
		if (Other.bDestroyInPainVolume)
		{
			Other.VolumeBasedDestroy(self);
			return;
		}
		if (Other.bCanBeDamaged)
		{
			CausePainTo(Other);
		}
	}
}

function CausePainTo(Actor Other)
{
	if (DamagePerSec > 0.0)
	{
		if (WorldInfo.bSoftKillZ && (Other.Physics != PHYS_Walking))
		{
			return;
		}
		Other.TakeDamage(int(DamagePerSec), DamageInstigator, Location, vect(0,0,0), DamageType);
	}
	else
	{
		Other.HealDamage(int(DamagePerSec), DamageInstigator, DamageType);
	}
}

function ModifyPlayer(Pawn PlayerPawn);

function NotifyPawnBecameViewTarget(Pawn P, PlayerController PC);

function OnSetDamageInstigator(SeqAct_SetDamageInstigator Action)
{
	DamageInstigator = Action.GetController(Action.DamageInstigator);
}

defaultproperties
{
	Begin Object Name=BrushComponent0
		BlockZeroExtent=True
	End Object

	bVelocityAffectsWalking=True
	GroundFriction=8
	TerminalVelocity=3500
	DamageType=class'DamageType'
	FluidFriction=0.3
	MaxDampingForce=1000000
	BrushComponent=BrushComponent0
	bAlwaysRelevant=True
	bOnlyDirtyReplication=True
	Components(0)=BrushComponent0
	NetUpdateFrequency=0.1
	CollisionComponent=BrushComponent0
}
