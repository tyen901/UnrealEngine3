class ParticleModuleRequired extends ParticleModule
	native
	editinlinenew
	hidecategories(Object, Cascade);

var(Emitter) MaterialInterface Material;
var(Emitter) ParticleSpriteEmitter.EParticleScreenAlignment ScreenAlignment;
var ParticleEmitter.EParticleBurstMethod ParticleBurstMethod;
var(SubUV) ParticleEmitter.EParticleSubUVInterpMethod InterpolationMethod;
var(Cascade) ParticleEmitter.EEmitterRenderMode EmitterRenderMode;
var(Emitter) bool bUseLocalSpace;
var(Emitter) bool bKillOnDeactivate;
var(Emitter) bool bKillOnCompleted;
var(Emitter) bool bRequiresSorting;
var(Duration) bool bEmitterDurationUseRange;
var(Duration) bool bDurationRecalcEachLoop;
var(delay) bool bDelayFirstLoopOnly;
var(SubUV) bool bScaleUV;
var bool bDirectUV;
var(Rendering) bool bUseMaxDrawCount;
var(Duration) float EmitterDuration;
var(Duration) float EmitterDurationLow;
var(Duration) int EmitterLoops;
var DistributionFloat.RawDistributionFloat SpawnRate;
var noclear export array<export ParticleBurst> BurstList;
var(delay) float EmitterDelay;
var(SubUV) int SubImages_Horizontal;
var(SubUV) int SubImages_Vertical;
var float RandomImageTime;
var(SubUV) int RandomImageChanges;
var(Rendering) int MaxDrawCount;
var(Cascade) Color EmitterEditorColor;

defaultproperties
{
	begin object name="RequiredDistributionSpawnRate" class=Engine.DistributionFloatConstant
	end object
	bUseMaxDrawCount=true
	EmitterDuration=1.0000000
	SpawnRate=(Distribution=Distribution=RequiredDistributionSpawnRate,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=1,LookupTable=(0.0000000,0.0000000,0.0000000,0.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	SubImages_Horizontal=1
	SubImages_Vertical=1
	MaxDrawCount=500
	bSpawnModule=true
	bUpdateModule=true
	IdenticalIgnoreProperties(0)="bSpawnModule"
	IdenticalIgnoreProperties(1)="bUpdateModule"
	IdenticalIgnoreProperties(2)="bCurvesAsColor"
	IdenticalIgnoreProperties(3)="b3DDrawMode"
	IdenticalIgnoreProperties(4)="bSupported3DDrawMode"
	IdenticalIgnoreProperties(5)="bEditable"
	IdenticalIgnoreProperties(6)="ModuleEditorColor"
	IdenticalIgnoreProperties(7)="IdenticalIgnoreProperties"
	IdenticalIgnoreProperties(8)="LODValidity"
	IdenticalIgnoreProperties(9)="SpawnRate"
	IdenticalIgnoreProperties(10)="ParticleBurstMethod"
	IdenticalIgnoreProperties(11)="BurstList"
}
