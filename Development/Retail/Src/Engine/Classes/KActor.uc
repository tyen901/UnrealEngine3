class KActor extends DynamicSMActor
	native
	nativereplication
	placeable;

var() bool bDamageAppliesImpulse;
var() repnotify bool bWakeOnLevelStart;
var bool bCurrentSlide;
var bool bSlideActive;
var(Interaction) const bool LOIUse2DDistance;
var export editinline ParticleSystemComponent ImpactEffectComponent;
var export editinline AudioComponent ImpactSoundComponent;
var export editinline AudioComponent ImpactSoundComponent2;
var float LastImpactTime;
var export editinline ParticleSystemComponent SlideEffectComponent;
var export editinline AudioComponent SlideSoundComponent;
var float LastSlideTime;
var const native Actor.RigidBodyState RBState;
var const native float AngErrorAccumulator;
var repnotify float DrawScaleX;
var repnotify float DrawScaleY;
var repnotify float DrawScaleZ;
var Vector InitialLocation;
var Rotator InitialRotation;
var(Interaction) const float LOILookAtDelay;
var(Interaction) const float LOIProximityDelay;
var(Interaction) const float LOIMinDuration;
var(Interaction) const float LOIDistance;
var(Interaction) const array<name> LOIGroups;
var TdLOIAddOnObject TdLOIAddOn;

cpptext
{
	virtual void physRigidBody(FLOAT DeltaSeconds);
	virtual void TickSpecial(FLOAT DeltaSeconds);
	virtual UBOOL ShouldTrace(UPrimitiveComponent* Primitive, AActor* SourceActor, DWORD TraceFlags);
	virtual void OnRigidBodyCollision(const FRigidBodyCollisionInfo& MyInfo, const FRigidBodyCollisionInfo& OtherInfo, const FCollisionImpactData& CollisionData);
#if WITH_EDITOR
	virtual void CheckForErrors();
#endif
}

replication
{
	if (Role == ROLE_Authority)
		RBState;
	if (bNetInitial && Role == ROLE_Authority)
		bWakeOnLevelStart, DrawScaleX, DrawScaleY, DrawScaleZ;
}

native final function PhysicalMaterial GetKActorPhysMaterial();

native final function ResolveRBState();

simulated event PostBeginPlay()
{
	if (bLOIObject && WorldInfo.IsLOIEnabled())
	{
		InitLOI();
	}
	Super.PostBeginPlay();
	if (bWakeOnLevelStart)
	{
		StaticMeshComponent.WakeRigidBody();
	}
	DrawScaleX = DrawScale3D.X;
	DrawScaleY = DrawScale3D.Y;
	DrawScaleZ = DrawScale3D.Z;
	if (StaticMeshComponent.bNotifyRigidBodyCollision)
	{
		SetPhysicalCollisionProperties();
	}
	InitialLocation = Location;
	InitialRotation = Rotation;
}

simulated event FellOutOfWorld(class<DamageType> dmgType)
{
	ShutDown();
	Super.FellOutOfWorld(dmgType);
}

simulated function SetPhysicalCollisionProperties()
{
	local PhysicalMaterial PhysMat;

	PhysMat = GetKActorPhysMaterial();
	if (PhysMat.ImpactEffect != None)
	{
		ImpactEffectComponent = new(Outer) class'ParticleSystemComponent';
		AttachComponent(ImpactEffectComponent);
		ImpactEffectComponent.bAutoActivate = false;
		ImpactEffectComponent.SetTemplate(PhysMat.ImpactEffect);
	}
	if (PhysMat.ImpactSound != None)
	{
		ImpactSoundComponent = new(Outer) class'AudioComponent';
		ImpactSoundComponent.bAutoDestroy = true;
		AttachComponent(ImpactSoundComponent);
		ImpactSoundComponent.SoundCue = PhysMat.ImpactSound;
		ImpactSoundComponent2 = new(Outer) class'AudioComponent';
		ImpactSoundComponent2.bAutoDestroy = true;
		AttachComponent(ImpactSoundComponent2);
		ImpactSoundComponent2.SoundCue = PhysMat.ImpactSound;
	}
	if (PhysMat.SlideEffect != None)
	{
		SlideEffectComponent = new(Outer) class'ParticleSystemComponent';
		AttachComponent(SlideEffectComponent);
		SlideEffectComponent.bAutoActivate = false;
		SlideEffectComponent.SetTemplate(PhysMat.SlideEffect);
	}
	if (PhysMat.SlideSound != None)
	{
		SlideSoundComponent = new(Outer) class'AudioComponent';
		SlideSoundComponent.bAutoDestroy = true;
		AttachComponent(SlideSoundComponent);
		SlideSoundComponent.SoundCue = PhysMat.SlideSound;
	}
}

simulated event ReplicatedEvent(name VarName)
{
	local Vector NewDrawScale3D;

	if (VarName == 'bWakeOnLevelStart')
	{
		if (bWakeOnLevelStart)
		{
			StaticMeshComponent.WakeRigidBody();
		}
	}
	else if (((VarName == 'DrawScaleX') || (VarName == 'DrawScaleY')) || (VarName == 'DrawScaleZ'))
	{
		NewDrawScale3D.X = DrawScaleX;
		NewDrawScale3D.Y = DrawScaleY;
		NewDrawScale3D.Z = DrawScaleZ;
		SetDrawScale3D(NewDrawScale3D);
	}
	else
	{
		Super.ReplicatedEvent(VarName);
	}
}

function ApplyImpulse(Vector ImpulseDir, float ImpulseMag, Vector HitLocation, optional Actor.TraceHitInfo HitInfo)
{
	local Vector ApplyImpulse;

	ImpulseDir = Normal(ImpulseDir);
	ApplyImpulse = (ImpulseDir * ImpulseMag);
	if (HitInfo.HitComponent != None)
	{
		HitInfo.HitComponent.AddImpulse(ApplyImpulse, HitLocation, HitInfo.BoneName);
	}
	else
	{
		CollisionComponent.AddImpulse(ApplyImpulse, HitLocation);
	}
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
	local Vector ApplyImpulse;

	Super.TakeDamage(Damage, EventInstigator, HitLocation, Momentum, DamageType, HitInfo, DamageCauser);
	if (bDamageAppliesImpulse && (DamageType.default.KDamageImpulse > 0.0))
	{
		if (VSize(Momentum) < 0.001)
		{
			return;
		}
		ApplyImpulse = (Normal(Momentum) * DamageType.default.KDamageImpulse);
		if (HitInfo.HitComponent != None)
		{
			HitInfo.HitComponent.AddImpulse(ApplyImpulse, HitLocation, HitInfo.BoneName);
		}
		else
		{
			CollisionComponent.AddImpulse(ApplyImpulse, HitLocation);
		}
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
	local int Idx;
	local SeqEvent_TakeDamage DmgEvt;

	Idx = 0;
	while (Idx < GeneratedEvents.Length)
	{
		DmgEvt = SeqEvent_TakeDamage(GeneratedEvents[Idx]);
		if (DmgEvt != None)
		{
			DmgEvt.HandleDamage(self, InstigatedBy, DamageType, int(BaseDamage));
		}
		Idx++;
	}
	if ((bDamageAppliesImpulse && (DamageType.default.RadialDamageImpulse > 0.0)) && (Role == ROLE_Authority))
	{
		CollisionComponent.AddRadialImpulse(HurtOrigin, DamageRadius, DamageType.default.RadialDamageImpulse, RIF_Linear, DamageType.default.bRadialDamageVelChange);
	}
}

simulated function OnToggle(SeqAct_Toggle Action)
{
	if (Action.InputLinks[0].bHasImpulse)
	{
		StaticMeshComponent.WakeRigidBody();
	}
}

simulated function OnTeleport(SeqAct_Teleport inAction)
{
	local array<Object> objVars;
	local int Idx;
	local Actor destActor;

	inAction.GetObjectVars(objVars, "Destination");
	Idx = 0;
	while ((Idx < objVars.Length) && (destActor == None))
	{
		destActor = Actor(objVars[Idx]);
		Idx++;
	}
	if (destActor != None)
	{
		StaticMeshComponent.SetRBPosition(destActor.Location);
		StaticMeshComponent.SetRBRotation(destActor.Rotation);
		PlayTeleportEffect(false, true);
	}
}

simulated function Reset()
{
	StaticMeshComponent.SetRBLinearVelocity(vect(0.0, 0.0, 0.0));
	StaticMeshComponent.SetRBAngularVelocity(vect(0.0, 0.0, 0.0));
	StaticMeshComponent.SetRBPosition(InitialLocation);
	StaticMeshComponent.SetRBRotation(InitialRotation);
	if (!bWakeOnLevelStart)
	{
		StaticMeshComponent.PutRigidBodyToSleep();
	}
	else
	{
		StaticMeshComponent.WakeRigidBody();
	}
	ResolveRBState();
	bForceNetUpdate = true;
	Super.Reset();
}

function AssignPlayerToLOI(Actor Player)
{
	if (TdLOIAddOn == None)
	{
		TdLOIAddOn = new(self) class'TdLOIAddOnKActor';
	}
	TdLOIAddOn.InitLOI(Player);
}

event ActivateLOI()
{
	if (TdLOIAddOn == None)
	{
		InitLOI();
	}
	TdLOIAddOn.LookAtActivationAttempt();
}

function OnDeactivateLOI(SeqAct_DeactivateLOI Sender)
{
	if ((!bLOIObject) || (!WorldInfo.IsLOIEnabled()))
	{
		return;
	}
	if (TdLOIAddOn != None)
	{
		TdLOIAddOn.OnDeactivateLOI(Sender);
	}
}

function OnActivateLOI(SeqAct_ActivateLOI Sender)
{
	if ((!bLOIObject) || (!WorldInfo.IsLOIEnabled()))
	{
		return;
	}
	if (TdLOIAddOn == None)
	{
		InitLOI();
	}
	if (TdLOIAddOn != None)
	{
		TdLOIAddOn.OnActivateLOI(Sender);
	}
}

defaultproperties
{
	Begin Object Name=StaticMeshComponent0
		WireframeColor=(B=128,G=255,R=0,A=255)
		LightEnvironment=MyLightEnvironment
		BlockRigidBody=True
		RBChannel=RBCC_GameplayPhysics
		RBCollideWithChannels=(Default=True,GameplayPhysics=True,EffectPhysics=True)
	End Object

	bDamageAppliesImpulse=True
	LOILookAtDelay=-1
	LOIMinDuration=1.5
	LOIDistance=1500
	StaticMeshComponent=StaticMeshComponent0
	LightEnvironment=MyLightEnvironment
	bPawnCanBaseOn=False
	bSafeBaseIfAsleep=True
	bNoDelete=True
	bAlwaysRelevant=True
	bUpdateSimulatedPosition=True
	bNetInitialRotation=True
	bBlocksNavigation=True
	bCollideActors=True
	bBlockActors=True
	bProjTarget=True
	bBlocksTeleport=True
	bNoEncroachCheck=True
	Components(0)=MyLightEnvironment
	Components(1)=StaticMeshComponent0
	Physics=PHYS_RigidBody
	TickGroup=TG_PostAsyncWork
	CollisionComponent=StaticMeshComponent0
	SupportedEvents(0)=class'SeqEvent_Touch'
	SupportedEvents(1)=class'SeqEvent_Destroyed'
	SupportedEvents(2)=class'SeqEvent_TakeDamage'
	SupportedEvents(3)=class'SeqEvent_RigidBodyCollision'
}
