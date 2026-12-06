class ParticleSystemComponent extends PrimitiveComponent
	native
	editinlinenew
	hidecategories(Object, Physics, Collision)
	dependson(ParticleSystem);

enum EParticleSysParamType
{
	PSPT_None,
	PSPT_Scalar,
	PSPT_Vector,
	PSPT_Color,
	PSPT_Actor,
	PSPT_Material
};

struct ParticleEmitterInstance
{
};

struct native ParticleSysParam
{
	var() name Name;
	var() EParticleSysParamType ParamType;
	var() float Scalar;
	var() Vector Vector;
	var() Color Color;
	var() Actor Actor;
	var() MaterialInterface Material;

	structdefaultproperties
	{
		ParamType=PSPT_None
	}
};

var() const ParticleSystem Template;
var const native transient array<Pointer> EmitterInstances{struct FParticleEmitterInstance};
var const export transient duplicatetransient editinline array<StaticMeshComponent> SMComponents;
var const transient duplicatetransient array<MaterialInterface> SMMaterialInterfaces;
var() bool bAutoActivate;
var const bool bWasCompleted;
var const bool bSuppressSpawning;
var const bool bWasDeactivated;
var() bool bResetOnDetach;
var bool bUpdateOnDedicatedServer;
var bool bJustAttached;
var transient bool bIsActive;
var bool bWarmingUp;
var bool bIsCachedInPool;
var(LOD) bool bOverrideLODMethod;
var bool bSkipUpdateDynamicDataDuringTick;
var bool bUpdateComponentInTick;
var bool bDeferredBeamUpdate;
var transient bool bForcedInActive;
var transient bool bIsWarmingUp;
var transient bool bIsViewRelevanceDirty;
var() editinline array<ParticleSysParam> InstanceParameters;
var Vector OldPosition;
var Vector PartSysVelocity;
var float WarmupTime;
var int LODLevel;
var() float SecondsBeforeInactive;
var int EditorLODLevel;
var transient float AccumTickTime;
var(LOD) ParticleSystem.ParticleSystemLODMethod LODMethod;
var const transient array<PrimitiveComponent.MaterialViewRelevance> CachedViewRelevanceFlags;

delegate OnSystemFinished(ParticleSystemComponent PSystem);

native final function SetTemplate(ParticleSystem NewTemplate);

native final function ActivateSystem(optional bool bFlagAsJustAttached);

native final function DeactivateSystem();

native final function KillParticlesForced();

native final function SetSkipUpdateDynamicDataDuringTick(bool bInSkipUpdateDynamicDataDuringTick);

native final function bool GetSkipUpdateDynamicDataDuringTick();

native function SetKillOnDeactivate(int EmitterIndex, bool bKill);

native function SetKillOnCompleted(int EmitterIndex, bool bKill);

native function RewindEmitterInstance(int EmitterIndex);

native function RewindEmitterInstances();

native function SetBeamType(int EmitterIndex, int NewMethod);

native function SetBeamTessellationFactor(int EmitterIndex, float NewFactor);

native function SetBeamEndPoint(int EmitterIndex, Vector NewEndPoint);

native function SetBeamDistance(int EmitterIndex, float Distance);

native function SetBeamSourcePoint(int EmitterIndex, Vector NewSourcePoint, int SourceIndex);

native function SetBeamSourceTangent(int EmitterIndex, Vector NewTangentPoint, int SourceIndex);

native function SetBeamSourceStrength(int EmitterIndex, float NewSourceStrength, int SourceIndex);

native function SetBeamTargetPoint(int EmitterIndex, Vector NewTargetPoint, int TargetIndex);

native function SetBeamTargetTangent(int EmitterIndex, Vector NewTangentPoint, int TargetIndex);

native function SetBeamTargetStrength(int EmitterIndex, float NewTargetStrength, int TargetIndex);

native final function SetLODLevel(int InLODLevel);

native final function SetEditorLODLevel(int InLODLevel);

native final function int GetLODLevel();

native final function int GetEditorLODLevel();

native final function SetFloatParameter(name ParameterName, float Param);

native final function SetVectorParameter(name ParameterName, Vector Param);

native final function SetColorParameter(name ParameterName, Color Param);

native final function SetActorParameter(name ParameterName, Actor Param);

native final function SetMaterialParameter(name ParameterName, MaterialInterface Param);

native function bool GetFloatParameter(const name InName, out float OutFloat);

native function bool GetVectorParameter(const name InName, out Vector OutVector);

native function bool GetColorParameter(const name InName, out Color OutColor);

native function bool GetActorParameter(const name InName, out Actor OutActor);

native function bool GetMaterialParameter(const name InName, out MaterialInterface OutMaterial);

native final function ClearParameter(name ParameterName, optional EParticleSysParamType ParameterType);

native final function SetActive(bool bNowActive);

native final function ResetToDefaults();

defaultproperties
{
	bAutoActivate=True
	bIsViewRelevanceDirty=True
	bTickInEditor=True
}
