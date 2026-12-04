class EmitterPool extends Actor
	native
	config(Game)
	hidecategories(Navigation);

struct native EmitterBaseInfo
{
	var export editinline ParticleSystemComponent PSC;
	var Actor Base;
	var Vector RelativeLocation;
	var Rotator RelativeRotation;
};

var export editinline ParticleSystemComponent PSCTemplate;
var const export editinline array<ParticleSystemComponent> PoolComponents;
var export editinline array<ParticleSystemComponent> ActiveComponents;
var config int MaxActiveEffects;
var globalconfig bool bLogPoolOverflow;
var globalconfig bool bLogPoolOverflowList;
var array<EmitterBaseInfo> RelativePSCs;
var float SMC_MIC_ReductionTime;
var transient float SMC_MIC_CurrentReductionTime;
var int IdealStaticMeshComponents;
var int IdealMaterialInstanceConstants;
var const export editinline array<StaticMeshComponent> FreeSMComponents;
var const array<MaterialInstanceConstant> FreeMatInstConsts;

cpptext
{
	virtual void TickSpecial(FLOAT DeltaTime);
}

function OnParticleSystemFinished(ParticleSystemComponent PSC)
{
	local int I;

	I = ActiveComponents.Find(PSC);
	if (I != -1)
	{
		ActiveComponents.Remove(I, 1);
		I = RelativePSCs.Find('PSC', PSC);
		if (I != -1)
		{
			RelativePSCs.Remove(I, 1);
		}
		ReturnToPool(PSC);
	}
}

native protected final function ReturnToPool(ParticleSystemComponent PSC);

native protected final function FreeStaticMeshComponents(ParticleSystemComponent PSC);

native protected final function StaticMeshComponent GetFreeStaticMeshComponent(optional bool bCreateNewObject);

native protected final function FreeMaterialInstanceConstants(StaticMeshComponent SMC);

native protected final function MaterialInstanceConstant GetFreeMatInstConsts(optional bool bCreateNewObject);

native protected final function ParticleSystemComponent GetPooledComponent(ParticleSystem EmitterTemplate);

function ParticleSystemComponent SpawnEmitter(
	ParticleSystem EmitterTemplate,
	Vector SpawnLocation,
	optional Rotator SpawnRotation,
	optional Actor AttachToActor
)
{
	local int I;
	local ParticleSystemComponent Result;

	if (EmitterTemplate != None)
	{
		if ((AttachToActor != None) && (AttachToActor.bStatic || (!AttachToActor.bMovable)))
		{
			AttachToActor = None;
		}
		Result = GetPooledComponent(EmitterTemplate);
		if (AttachToActor != None)
		{
			I = RelativePSCs.Length;
			RelativePSCs.Length = (I + 1);
			RelativePSCs[I].PSC = Result;
			RelativePSCs[I].Base = AttachToActor;
			RelativePSCs[I].RelativeLocation = (SpawnLocation - AttachToActor.Location);
			RelativePSCs[I].RelativeRotation = (SpawnRotation - AttachToActor.Rotation);
		}
		Result.SetTranslation(SpawnLocation);
		Result.SetRotation(SpawnRotation);
		AttachComponent(Result);
		Result.OnSystemFinished = OnParticleSystemFinished;
		return Result;
	}

	ScriptTrace();
	return None;
}

function ResetPool()
{
	local int Idx;

	Idx = 0;
	while (Idx < ActiveComponents.Length)
	{
		ActiveComponents[Idx].KillParticlesForced();
		ActiveComponents[Idx].DeactivateSystem();
		Idx++;
	}
}

function ParticleSystemComponent SpawnEmitterCustomLifetime(ParticleSystem EmitterTemplate)
{
	return GetPooledComponent(EmitterTemplate);
}

defaultproperties
{
	Begin Object Class=ParticleSystemComponent Name=ParticleSystemComponent0
		AbsoluteTranslation=True
		AbsoluteRotation=True
	End Object

	PSCTemplate=ParticleSystemComponent0
	SMC_MIC_ReductionTime=2.5
	IdealStaticMeshComponents=250
	IdealMaterialInstanceConstants=250
	TickGroup=TG_DuringAsyncWork
}
