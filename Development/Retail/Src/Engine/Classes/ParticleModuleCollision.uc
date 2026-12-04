/**
 * Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
 */
class ParticleModuleCollision extends ParticleModuleCollisionBase
	native(Particle)
	editinlinenew
	hidecategories(Object);

var(Collision) rawdistributionvector DampingFactor;
var(Collision) rawdistributionvector DampingFactorRotation;
var(Collision) rawdistributionfloat MaxCollisions;
var(Collision) EParticleCollisionComplete CollisionCompletionOption;
var(Collision) bool bApplyPhysics;
var(Collision) bool bPawnsDoNotDecrementCount;
var(Collision) bool bOnlyVerticalNormalsDecrementCount;
var(Performance) bool bDropDetail;
var(Collision) rawdistributionfloat ParticleMass;
var(Collision) float DirScalar;
var(Collision) float VerticalFudgeFactor;
var(Collision) rawdistributionfloat DelayAmount;

cpptext
{
	virtual void Spawn(FParticleEmitterInstance* Owner, INT Offset, FLOAT SpawnTime);
	virtual void Update(FParticleEmitterInstance* Owner, INT Offset, FLOAT DeltaTime);
	virtual UINT RequiredBytes(FParticleEmitterInstance* Owner = NULL);
	virtual void SetToSensibleDefaults(UParticleEmitter* Owner);
	virtual UBOOL GenerateLODModuleValues(UParticleModule* SourceModule, FLOAT Percentage, UParticleLODLevel* LODLevel);
	virtual void NotifyCollision(FCheckResult& Hit);
}

defaultproperties
{
	Begin Object Class=DistributionVectorUniform Name=DistributionDampingFactor
	End Object
	DampingFactor=(Distribution=DistributionDampingFactor)

	Begin Object Class=DistributionVectorConstant Name=DistributionDampingFactorRotation
		Constant=(X=1.0,Y=1.0,Z=1.0)
	End Object
	DampingFactorRotation=(Distribution=DistributionDampingFactorRotation)

	Begin Object Class=DistributionFloatUniform Name=DistributionMaxCollisions
	End Object
	MaxCollisions=(Distribution=DistributionMaxCollisions)

	Begin Object Class=DistributionFloatConstant Name=DistributionParticleMass
		Constant=0.1
	End Object
	ParticleMass=(Distribution=DistributionParticleMass)

	Begin Object Class=DistributionFloatConstant Name=DistributionDelayAmount
	End Object
	DelayAmount=(Distribution=DistributionDelayAmount)

	bDropDetail=true
	DirScalar=3.5
	VerticalFudgeFactor=0.1
	bSpawnModule=true
	bUpdateModule=true
	LODDuplicate=false
}
