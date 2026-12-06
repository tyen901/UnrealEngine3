class GameBreakableActor extends KActor
	native;

struct native BreakableStep
{
	struct native BreakableParticleSystem
	{
		var() ParticleSystem Emitter;
		var() Vector Offset;

		structdefaultproperties
		{
			Emitter=none
			Offset=(X=0.0000000,Y=0.0000000,Z=0.0000000)
		}
	};

	var() float DamageThreshold;
	var() array<BreakableParticleSystem> ParticleEmitters;
	var() StaticMesh BreakMesh;
	var() Actor.EPhysics Physics;
	var() SoundCue BreakSound;

	structdefaultproperties
	{
		DamageThreshold=0.0000000
		ParticleEmitters=()
		BreakMesh=none
		Physics=PHYS_RigidBody
		BreakSound=none
	}
};

var() array< Class<DamageType> > DamageTypes;
var transient Vector ImpactDirection;
var transient Vector ImpactLocation;
var bool bDestroyed;
var() bool bParticlesAcceptLights;
var() bool bParticlesAcceptDynamicLights;
var() array<BreakableStep> BreakableSteps;
var int CurrentBreakableStep;
var() LightComponent.LightingChannelContainer ParticleLightingChannels;

native function Vector GetOffsetToWorld(Vector Offset);

native function SetParticlesLighting(Emitter Emit);

event TakeDamage(int Damage, Controller EventInstigator, Vector HitLocation, Vector Momentum, Class<DamageType> DamageType, optional TraceHitInfo HitInfo, optional Actor DamageCauser)
{
	if(IsValidDamageType(DamageType))
	{
		ImpactDirection = Normal(Momentum);
		ImpactLocation = HitLocation;
		if(CurrentBreakableStep == (BreakableSteps.Length - 1))
		{
			TakeLastDamage(Damage, EventInstigator, false, CurrentBreakableStep);
		}
		else
		{
			TakeStepDamage(Damage, EventInstigator, false, CurrentBreakableStep);
		}
	}
	super.TakeDamage(Damage, EventInstigator, HitLocation, Momentum, DamageType, HitInfo, DamageCauser);
}

function TakeLastDamage(int Damage, Controller EventInstigator, bool bIsBroken, int BrokenStep)
{
	BreakableSteps[CurrentBreakableStep].DamageThreshold -= float(Damage);
	if(BreakableSteps[CurrentBreakableStep].DamageThreshold < float(0))
	{
		BreakLastApart(EventInstigator);
	}
	else
	{
		if(bIsBroken)
		{
			BreakStepApart(BrokenStep);
		}
	}
}

function TakeStepDamage(int Damage, Controller EventInstigator, bool bIsBroken, int BrokenStep)
{
	BreakableSteps[CurrentBreakableStep].DamageThreshold -= float(Damage);
	if(BreakableSteps[CurrentBreakableStep].DamageThreshold < float(0))
	{
		CurrentBreakableStep++;
		if(CurrentBreakableStep < (BreakableSteps.Length - 1))
		{
			TakeStepDamage(int(-BreakableSteps[CurrentBreakableStep - 1].DamageThreshold), EventInstigator, true, CurrentBreakableStep - 1);
		}
		else
		{
			TakeLastDamage(int(-BreakableSteps[CurrentBreakableStep - 1].DamageThreshold), EventInstigator, true, CurrentBreakableStep - 1);
		}
	}
	else
	{
		if(bIsBroken)
		{
			BreakStepApart(BrokenStep);
		}
	}
}

final function bool IsValidDamageType(Class<DamageType> inDamageType)
{
	local bool bValid;

	bValid = true;
	if(DamageTypes.Length > 0)
	{
		bValid = DamageTypes.Find(inDamageType) != -1;
	}
	return bValid;
}

function BreakStepApart(int BrokenStep)
{
	local EmitterSpawnable Emit;
	local int I;
	local Vector SpawnLocation;

	if((int(WorldInfo.NetMode) != int(NM_DedicatedServer)) && BreakableSteps[BrokenStep].ParticleEmitters.Length > 0)
	{
		I = 0;
		while(I < BreakableSteps[BrokenStep].ParticleEmitters.Length)
		{
			SpawnLocation = Location + BreakableSteps[BrokenStep].ParticleEmitters[I].Offset;
			Emit = Spawn(Class'Engine.EmitterSpawnable',,, SpawnLocation, Rotation);
			if(Emit != none)
			{
				SetParticlesLighting(Emit);
				Emit.SetTemplate(BreakableSteps[BrokenStep].ParticleEmitters[I].Emitter);
				Emit.SetBase(self);
				Emit.ParticleSystemComponent.SetVectorParameter('ParticleSystemDirection', ImpactDirection << Rotation);
			}
			I++;
		}
	}
	if(BreakableSteps[BrokenStep].BreakSound != none)
	{
		PlaySound(BreakableSteps[BrokenStep].BreakSound, true,,, CollisionComponent.Bounds.Origin);
	}
	if(BreakableSteps[BrokenStep].BreakMesh != none)
	{
		StaticMeshComponent.SetStaticMesh(BreakableSteps[BrokenStep].BreakMesh);
	}
	SetPhysics(BreakableSteps[BrokenStep].Physics);
	if(int(BreakableSteps[BrokenStep].Physics) == int(10))
	{
		StaticMeshComponent.WakeRigidBody();
	}
}

function BreakLastApart(Controller EventInstigator)
{
	local EmitterSpawnable Emit;
	local int I;
	local Vector SpawnLocation;

	if((int(WorldInfo.NetMode) != int(NM_DedicatedServer)) && BreakableSteps[CurrentBreakableStep].ParticleEmitters.Length > 0)
	{
		I = 0;
		while(I < BreakableSteps[CurrentBreakableStep].ParticleEmitters.Length)
		{
			SpawnLocation = Location + BreakableSteps[CurrentBreakableStep].ParticleEmitters[I].Offset;
			Emit = Spawn(Class'Engine.EmitterSpawnable',,, SpawnLocation, Rotation);
			if(Emit != none)
			{
				SetParticlesLighting(Emit);
				Emit.SetTemplate(BreakableSteps[CurrentBreakableStep].ParticleEmitters[I].Emitter);
				Emit.SetBase(self);
				Emit.ParticleSystemComponent.SetVectorParameter('ParticleSystemDirection', ImpactDirection << Rotation);
			}
			I++;
		}
	}
	SetPhysics(0);
	SetCollision(false, false);
	if(CollisionComponent != none)
	{
		CollisionComponent.SetBlockRigidBody(false);
	}
	SetTimer(0.1000000, false, 'HideAndDestroy');
	TriggerEventClass(Class'Engine.SeqEvent_Destroyed', EventInstigator);
	if(BreakableSteps[CurrentBreakableStep].BreakSound != none)
	{
		PlaySound(BreakableSteps[CurrentBreakableStep].BreakSound, true,,, CollisionComponent.Bounds.Origin);
	}
}

function HideAndDestroy()
{
	bDestroyed = true;
	StaticMeshComponent.SetHidden(true);
	Destroy();
}

event Destroyed()
{
	super(Actor).Destroyed();
}

defaultproperties
{
	Begin Object Name=MyLightEnvironment
	End Object
	Begin Object Name=StaticMeshComponent0
		LightEnvironment=MyLightEnvironment
	End Object
	StaticMeshComponent=StaticMeshComponent0
	LightEnvironment=MyLightEnvironment
	Components=(MyLightEnvironment,StaticMeshComponent0)
	CollisionType=COLLIDE_BlockAll
	CollisionComponent=StaticMeshComponent0
}
