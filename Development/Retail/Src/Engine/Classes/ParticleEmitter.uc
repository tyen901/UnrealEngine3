class ParticleEmitter extends Object
	abstract
	native
	editinlinenew
	hidecategories(Object);

enum EParticleBurstMethod
{
	EPBM_Instant,
	EPBM_Interpolated
};

enum EParticleSubUVInterpMethod
{
	PSUVIM_None,
	PSUVIM_Linear,
	PSUVIM_Linear_Blend,
	PSUVIM_Random,
	PSUVIM_Random_Blend
};

enum EEmitterRenderMode
{
	ERM_Normal,
	ERM_Point,
	ERM_Cross,
	ERM_None
};

struct native ParticleBurst
{
	var() int Count;
	var() int CountLow;
	var() float Time;

	structdefaultproperties
	{
		Count=0
		CountLow=-1
		Time=0.0000000
	}
};

var(Particle) name EmitterName;
var deprecated bool UseLocalSpace;
var deprecated bool KillOnDeactivate;
var deprecated bool bKillOnCompleted;
var deprecated bool ScaleUV;
var deprecated bool DirectUV;
var deprecated bool bEnabled;
var bool ConvertedModules;
var deprecated DistributionFloat.RawDistributionFloat SpawnRate;
var deprecated float EmitterDuration;
var deprecated int EmitterLoops;
var deprecated ParticleEmitter.EParticleBurstMethod ParticleBurstMethod;
var deprecated ParticleEmitter.EParticleSubUVInterpMethod InterpolationMethod;
var deprecated ParticleEmitter.EEmitterRenderMode EmitterRenderMode;
var noclear export deprecated array<export ParticleBurst> BurstList;
var deprecated int SubImages_Horizontal;
var deprecated int SubImages_Vertical;
var deprecated float RandomImageTime;
var deprecated int RandomImageChanges;
var transient int SubUVDataOffset;
var deprecated Color EmitterEditorColor;
var export editinline array<export editinline ParticleLODLevel> LODLevels;
var export editinline array<export editinline ParticleModule> Modules;
var export ParticleModule TypeDataModule;
var native array<ParticleModule> SpawnModules;
var native array<ParticleModule> UpdateModules;
var int PeakActiveParticles;
var(Particle) int InitialAllocationCount;

defaultproperties
{
	begin object class=Engine.DistributionFloatConstant name=DistributionSpawnRate
	end object
	EmitterName="Particle Emitter"
	ConvertedModules=true
}
