/*=============================================================================
    Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineParticleClasses.h"
#include "EnginePhysicsClasses.h"
#include "EngineAnimClasses.h"

IMPLEMENT_CLASS(UParticleModuleOrientationBase);
IMPLEMENT_CLASS(UParticleModuleRotationBase);
IMPLEMENT_CLASS(UParticleModuleRotationRateBase);
IMPLEMENT_CLASS(UParticleModuleAccelerationBase);
IMPLEMENT_CLASS(UParticleModuleKillBase);
IMPLEMENT_CLASS(UParticleModuleLifetimeBase);
IMPLEMENT_CLASS(UParticleModuleAttractorBase);

/*-----------------------------------------------------------------------------
	UParticleModuleOrientationAxisLock implementation.
-----------------------------------------------------------------------------*/
IMPLEMENT_CLASS(UParticleModuleOrientationAxisLock);

//    BYTE LockAxisFlags;
//    FVector LockAxis;
void UParticleModuleOrientationAxisLock::Spawn(FParticleEmitterInstance* Owner, INT Offset, FLOAT SpawnTime)
{
}

void UParticleModuleOrientationAxisLock::Update(FParticleEmitterInstance* Owner, INT Offset, FLOAT DeltaTime)
{
}

void UParticleModuleOrientationAxisLock::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	UObject* OuterObj = GetOuter();
	check(OuterObj);
	UParticleLODLevel* LODLevel = Cast<UParticleLODLevel>(OuterObj);
	if (LODLevel)
	{
		// The outer is incorrect - warn the user and handle it
		warnf(NAME_Warning, TEXT("UParticleModuleOrientationAxisLock has an incorrect outer... run FixupEmitters on package %s"),
			*(OuterObj->GetOutermost()->GetPathName()));
		OuterObj = LODLevel->GetOuter();
		UParticleEmitter* Emitter = Cast<UParticleEmitter>(OuterObj);
		check(Emitter);
		OuterObj = Emitter->GetOuter();
	}
	UParticleSystem* PartSys = PartSys = CastChecked<UParticleSystem>(OuterObj);

	UProperty* PropertyThatChanged = PropertyChangedEvent.Property;
	if (PropertyThatChanged)
	{
		if (PropertyThatChanged->GetFName() == FName(TEXT("LockAxisFlags")))
		{
			PartSys->PostEditChangeProperty(PropertyChangedEvent);
		}
	}
	Super::PostEditChangeProperty(PropertyChangedEvent);
}

void UParticleModuleOrientationAxisLock::SetLockAxis(EParticleAxisLock eLockFlags)
{
	LockAxisFlags = eLockFlags;
}

/*-----------------------------------------------------------------------------
	UParticleModuleMeshRotation implementation.
-----------------------------------------------------------------------------*/
IMPLEMENT_CLASS(UParticleModuleMeshRotation);

void UParticleModuleMeshRotation::Spawn(FParticleEmitterInstance* Owner, INT Offset, FLOAT SpawnTime)
{
	SpawnEx(Owner, Offset, SpawnTime, NULL);
}

/**
 *	Extended version of spawn, allows for using a random stream for distribution value retrieval
 *
 *	@param	Owner				The particle emitter instance that is spawning
 *	@param	Offset				The offset to the modules payload data
 *	@param	SpawnTime			The time of the spawn
 *	@param	InRandomStream		The random stream to use for retrieving random values
 */
void UParticleModuleMeshRotation::SpawnEx(FParticleEmitterInstance* Owner, INT Offset, FLOAT SpawnTime, class FRandomStream* InRandomStream)
{
	SPAWN_INIT;
	{
		FParticleMeshEmitterInstance* MeshInst = CastEmitterInstance<FParticleMeshEmitterInstance>(Owner);
		if (MeshInst)
		{
			FVector Rotation = StartRotation.GetValue(Owner->EmitterTime, Owner->Component, 0, InRandomStream);
			if (bInheritParent)
			{
				FRotator	Rotator	= Owner->Component->LocalToWorld.Rotator();
				FVector		ParentAffectedRotation	= Rotator.Euler();
				Rotation.X	+= ParentAffectedRotation.X / 360.0f;
				Rotation.Y	+= ParentAffectedRotation.Y / 360.0f;
				Rotation.Z	+= ParentAffectedRotation.Z / 360.0f;
			}
			FMeshRotationPayloadData* PayloadData = (FMeshRotationPayloadData*)((BYTE*)&Particle + MeshInst->MeshRotationOffset);
			PayloadData->Rotation.X	+= Rotation.X * 360.0f;
			PayloadData->Rotation.Y	+= Rotation.Y * 360.0f;
			PayloadData->Rotation.Z	+= Rotation.Z * 360.0f;
		}
	}
}

/*-----------------------------------------------------------------------------
	UParticleModuleMeshRotationRate implementation.
-----------------------------------------------------------------------------*/
IMPLEMENT_CLASS(UParticleModuleMeshRotationRate);

void UParticleModuleMeshRotationRate::Spawn(FParticleEmitterInstance* Owner, INT Offset, FLOAT SpawnTime)
{
	SpawnEx(Owner, Offset, SpawnTime, NULL);
}

/**
 *	Extended version of spawn, allows for using a random stream for distribution value retrieval
 *
 *	@param	Owner				The particle emitter instance that is spawning
 *	@param	Offset				The offset to the modules payload data
 *	@param	SpawnTime			The time of the spawn
 *	@param	InRandomStream		The random stream to use for retrieving random values
 */
void UParticleModuleMeshRotationRate::SpawnEx(FParticleEmitterInstance* Owner, INT Offset, FLOAT SpawnTime, class FRandomStream* InRandomStream)
{
	SPAWN_INIT;
	{
		FParticleMeshEmitterInstance* MeshInst = CastEmitterInstance<FParticleMeshEmitterInstance>(Owner);
		if (MeshInst)
		{
			FVector StartRate = StartRotationRate.GetValue(Owner->EmitterTime, Owner->Component, 0, InRandomStream);// * ((FLOAT)PI/180.f);
			FVector StartValue;
			StartValue.X = StartRate.X * 360.0f;
			StartValue.Y = StartRate.Y * 360.0f;
			StartValue.Z = StartRate.Z * 360.0f;

			FMeshRotationPayloadData* PayloadData = (FMeshRotationPayloadData*)((BYTE*)&Particle + MeshInst->MeshRotationOffset);
			PayloadData->RotationRateBase	+= StartValue;
			PayloadData->RotationRate		+= StartValue;
		}
	}
}

/**
 *	Called when the module is created, this function allows for setting values that make
 *	sense for the type of emitter they are being used in.
 *
 *	@param	Owner			The UParticleEmitter that the module is being added to.
 */
void UParticleModuleMeshRotationRate::SetToSensibleDefaults(UParticleEmitter* Owner)
{
	UDistributionVectorUniform* StartRotationRateDist = Cast<UDistributionVectorUniform>(StartRotationRate.Distribution);
	if (StartRotationRateDist)
	{
		StartRotationRateDist->Min = FVector(0.0f,0.0f,0.0f);
		StartRotationRateDist->Max = FVector(1.0f,1.0f,1.0f);
		StartRotationRateDist->bIsDirty = TRUE;
	}
}

/*-----------------------------------------------------------------------------
	UParticleModuleMeshRotationRateMultiplyLife implementation.
-----------------------------------------------------------------------------*/
IMPLEMENT_CLASS(UParticleModuleMeshRotationRateMultiplyLife);

void UParticleModuleMeshRotationRateMultiplyLife::Spawn(FParticleEmitterInstance* Owner, INT Offset, FLOAT SpawnTime)
{
	FParticleMeshEmitterInstance* MeshInst = CastEmitterInstance<FParticleMeshEmitterInstance>(Owner);
	if ((MeshInst == NULL) || (MeshInst->MeshRotationOffset == 0))
	{
		return;
	}

	SPAWN_INIT;
	{
		FMeshRotationPayloadData* PayloadData = (FMeshRotationPayloadData*)((BYTE*)&Particle + MeshInst->MeshRotationOffset);
		FVector RateScale = LifeMultiplier.GetValue(Particle.RelativeTime, Owner->Component);
		PayloadData->RotationRate *= RateScale;
	}
}

void UParticleModuleMeshRotationRateMultiplyLife::Update(FParticleEmitterInstance* Owner, INT Offset, FLOAT DeltaTime)
{
	FParticleMeshEmitterInstance* MeshInst = CastEmitterInstance<FParticleMeshEmitterInstance>(Owner);
	if ((MeshInst == NULL) || (MeshInst->MeshRotationOffset == 0))
	{
		return;
	}

	BEGIN_UPDATE_LOOP;
	{
		FMeshRotationPayloadData* PayloadData = (FMeshRotationPayloadData*)((BYTE*)&Particle + MeshInst->MeshRotationOffset);
		FVector RateScale = LifeMultiplier.GetValue(Particle.RelativeTime, Owner->Component);
		PayloadData->RotationRate *= RateScale;
	}
	END_UPDATE_LOOP;
}

void UParticleModuleMeshRotationRateMultiplyLife::SetToSensibleDefaults(UParticleEmitter* Owner)
{
	UDistributionVectorUniform* LifeMultiplierDist = Cast<UDistributionVectorUniform>(LifeMultiplier.Distribution);
	if (LifeMultiplierDist)
	{
		LifeMultiplierDist->Min = FVector(0.0f,0.0f,0.0f);
		LifeMultiplierDist->Max = FVector(1.0f,1.0f,1.0f);
		LifeMultiplierDist->bIsDirty = TRUE;
	}
}

/*-----------------------------------------------------------------------------
	UParticleModuleRotation implementation.
-----------------------------------------------------------------------------*/
IMPLEMENT_CLASS(UParticleModuleRotation);

void UParticleModuleRotation::Spawn(FParticleEmitterInstance* Owner, INT Offset, FLOAT SpawnTime)
{
	SpawnEx(Owner, Offset, SpawnTime, NULL);
}

/**
 *	Extended version of spawn, allows for using a random stream for distribution value retrieval
 *
 *	@param	Owner				The particle emitter instance that is spawning
 *	@param	Offset				The offset to the modules payload data
 *	@param	SpawnTime			The time of the spawn
 *	@param	InRandomStream		The random stream to use for retrieving random values
 */
void UParticleModuleRotation::SpawnEx(FParticleEmitterInstance* Owner, INT Offset, FLOAT SpawnTime, class FRandomStream* InRandomStream)
{
	SPAWN_INIT;
	{
		Particle.Rotation += (PI/180.f) * 360.0f * StartRotation.GetValue(Owner->EmitterTime, Owner->Component, InRandomStream);
	}
}

/*-----------------------------------------------------------------------------
	UParticleModuleRotationRate implementation.
-----------------------------------------------------------------------------*/
IMPLEMENT_CLASS(UParticleModuleRotationRate);

void UParticleModuleRotationRate::Spawn(FParticleEmitterInstance* Owner, INT Offset, FLOAT SpawnTime)
{
	SpawnEx(Owner, Offset, SpawnTime, NULL);
}

/**
 *	Extended version of spawn, allows for using a random stream for distribution value retrieval
 *
 *	@param	Owner				The particle emitter instance that is spawning
 *	@param	Offset				The offset to the modules payload data
 *	@param	SpawnTime			The time of the spawn
 *	@param	InRandomStream		The random stream to use for retrieving random values
 */
void UParticleModuleRotationRate::SpawnEx(FParticleEmitterInstance* Owner, INT Offset, FLOAT SpawnTime, class FRandomStream* InRandomStream)
{
	SPAWN_INIT;
	{
		FLOAT StartRotRate = (PI/180.f) * 360.0f * StartRotationRate.GetValue(Owner->EmitterTime, Owner->Component, InRandomStream);
		Particle.RotationRate += StartRotRate;
		Particle.BaseRotationRate += StartRotRate;
	}
}

/**
 *	Called when the module is created, this function allows for setting values that make
 *	sense for the type of emitter they are being used in.
 *
 *	@param	Owner			The UParticleEmitter that the module is being added to.
 */
void UParticleModuleRotationRate::SetToSensibleDefaults(UParticleEmitter* Owner)
{
	StartRotationRate.Distribution = Cast<UDistributionFloatUniform>(StaticConstructObject(UDistributionFloatUniform::StaticClass(), this));
	UDistributionFloatUniform* StartRotationRateDist = Cast<UDistributionFloatUniform>(StartRotationRate.Distribution);
	if (StartRotationRateDist)
	{
		StartRotationRateDist->Min = 0.0f;
		StartRotationRateDist->Max = 1.0f;
		StartRotationRateDist->bIsDirty = TRUE;
	}
}

/*-----------------------------------------------------------------------------
	UParticleModuleRotationOverLifetime implementation.
-----------------------------------------------------------------------------*/
IMPLEMENT_CLASS(UParticleModuleRotationOverLifetime);

void UParticleModuleRotationOverLifetime::Update(FParticleEmitterInstance* Owner, INT Offset, FLOAT DeltaTime)
{
	if (Scale)
	{
		BEGIN_UPDATE_LOOP;
		{
			FLOAT Rotation = RotationOverLife.GetValue(Particle.RelativeTime, Owner->Component);
			// For now, we are just using the X-value
			Particle.Rotation = (Particle.Rotation * (Rotation * (PI/180.f) * 360.0f));
		}
		END_UPDATE_LOOP;
	}
	else
	{
		BEGIN_UPDATE_LOOP;
		{
			FLOAT Rotation = RotationOverLife.GetValue(Particle.RelativeTime, Owner->Component);
			// For now, we are just using the X-value
			Particle.Rotation = (Particle.Rotation + (Rotation * (PI/180.f) * 360.0f));
		}
		END_UPDATE_LOOP;
	}
}

/*-----------------------------------------------------------------------------
	UParticleModuleRotationRateMultiplyLife implementation.
-----------------------------------------------------------------------------*/
IMPLEMENT_CLASS(UParticleModuleRotationRateMultiplyLife);

void UParticleModuleRotationRateMultiplyLife::Spawn(FParticleEmitterInstance* Owner, INT Offset, FLOAT SpawnTime)
{
	SPAWN_INIT;
	FLOAT RateScale = LifeMultiplier.GetValue(Particle.RelativeTime, Owner->Component);
	Particle.RotationRate *= RateScale;
}

void UParticleModuleRotationRateMultiplyLife::Update(FParticleEmitterInstance* Owner, INT Offset, FLOAT DeltaTime)
{
	BEGIN_UPDATE_LOOP;
		FLOAT RateScale = LifeMultiplier.GetValue(Particle.RelativeTime, Owner->Component);
		Particle.RotationRate *= RateScale;
	END_UPDATE_LOOP;
}

/**
 *	Called when the module is created, this function allows for setting values that make
 *	sense for the type of emitter they are being used in.
 *
 *	@param	Owner			The UParticleEmitter that the module is being added to.
 */
void UParticleModuleRotationRateMultiplyLife::SetToSensibleDefaults(UParticleEmitter* Owner)
{
	LifeMultiplier.Distribution = Cast<UDistributionFloatConstantCurve>(StaticConstructObject(UDistributionFloatConstantCurve::StaticClass(), this));
	UDistributionFloatConstantCurve* LifeMultiplierDist = Cast<UDistributionFloatConstantCurve>(LifeMultiplier.Distribution);
	if (LifeMultiplierDist)
	{
		// Add two points, one at time 0.0f and one at 1.0f
		for (INT Key = 0; Key < 2; Key++)
		{
			INT	KeyIndex = LifeMultiplierDist->CreateNewKey(Key * 1.0f);
			LifeMultiplierDist->SetKeyOut(0, KeyIndex, 1.0f);
		}
		LifeMultiplierDist->bIsDirty = TRUE;
	}
}

/*-----------------------------------------------------------------------------
	UParticleModuleAcceleration implementation.
-----------------------------------------------------------------------------*/
#if !UE3_RETAIL_TD
/**
 *	Called when the module is created, this function allows for setting values that make
 *	sense for the type of emitter they are being used in.
 *
 *	@param	Owner			The UParticleEmitter that the module is being added to.
 */
void UParticleModuleAccelerationBase::SetToSensibleDefaults(UParticleEmitter* Owner)
{
	bAlwaysInWorldSpace = TRUE;
	UParticleModule::SetToSensibleDefaults(Owner);
}
#endif
/*-----------------------------------------------------------------------------
	UParticleModuleAcceleration implementation.
-----------------------------------------------------------------------------*/
IMPLEMENT_CLASS(UParticleModuleAcceleration);

void UParticleModuleAcceleration::Spawn(FParticleEmitterInstance* Owner, INT Offset, FLOAT SpawnTime)
{
	SPAWN_INIT;
	PARTICLE_ELEMENT(FVector, UsedAcceleration);
 	UsedAcceleration = Acceleration.GetValue(Owner->EmitterTime, Owner->Component);
#if UE3_RETAIL_TD
	const FVector DeltaVelocity = UsedAcceleration * SpawnTime;
	Particle.Velocity += DeltaVelocity;
	Particle.BaseVelocity += DeltaVelocity;
#else
	if ((bApplyOwnerScale == TRUE) && Owner && Owner->Component)
	{
		FVector Scale = FVector(1.0f, 1.0f, 1.0f);
		Scale *= Owner->Component->Scale * Owner->Component->Scale3D;
		AActor* Actor = Owner->Component->GetOwner();
		if (Actor && !Owner->Component->AbsoluteScale)
		{
			Scale *= Actor->DrawScale * Actor->DrawScale3D;
		}
		UsedAcceleration *= Scale;
	}
 	UParticleLODLevel* LODLevel	= Owner->SpriteTemplate->GetCurrentLODLevel(Owner);
 	check(LODLevel);
 	if (bAlwaysInWorldSpace && LODLevel->RequiredModule->bUseLocalSpace)
 	{
		FMatrix InvMat = Owner->Component->LocalToWorld.Inverse();
 		FVector TempUsedAcceleration = InvMat.TransformNormal(UsedAcceleration);
		Particle.Velocity		+= TempUsedAcceleration * SpawnTime;
		Particle.BaseVelocity	+= TempUsedAcceleration * SpawnTime;
 	}
	else
	{
		Particle.Velocity		+= UsedAcceleration * SpawnTime;
		Particle.BaseVelocity	+= UsedAcceleration * SpawnTime;
	}
#endif
}

void UParticleModuleAcceleration::Update(FParticleEmitterInstance* Owner, INT Offset, FLOAT DeltaTime)
{
#if UE3_RETAIL_TD
	BEGIN_UPDATE_LOOP;
		const FVector& Acceleration = *reinterpret_cast<const FVector*>(ParticleBase + CurrentOffset);
		const FVector DeltaVelocity = Acceleration * DeltaTime;
		Particle.Velocity += DeltaVelocity;
		Particle.BaseVelocity += DeltaVelocity;
	END_UPDATE_LOOP;
#else
	if ((Owner == NULL) || (Owner->ActiveParticles <= 0) || 
		(Owner->ParticleData == NULL) || (Owner->ParticleIndices == NULL))
	{
		return;
	}
	UParticleLODLevel* LODLevel	= Owner->SpriteTemplate->GetCurrentLODLevel(Owner);
	check(LODLevel);
	CONSOLE_PREFETCH(Owner->ParticleData + (Owner->ParticleIndices[0] * Owner->ParticleStride));
	CONSOLE_PREFETCH_NEXT_CACHE_LINE(Owner->ParticleData + (Owner->ParticleIndices[0] * Owner->ParticleStride));
	if (bAlwaysInWorldSpace && LODLevel->RequiredModule->bUseLocalSpace)
	{
		FMatrix InvMat = Owner->Component->LocalToWorld.Inverse();
		BEGIN_UPDATE_LOOP;
		{
			FVector& UsedAcceleration = *((FVector*)(ParticleBase + CurrentOffset));																\
			FVector TransformedUsedAcceleration = InvMat.TransformNormal(UsedAcceleration);
			CONSOLE_PREFETCH(ParticleData + (ParticleIndices[i+1] * ParticleStride));
			CONSOLE_PREFETCH_NEXT_CACHE_LINE(ParticleData + (ParticleIndices[i+1] * ParticleStride));
			Particle.Velocity		+= TransformedUsedAcceleration * DeltaTime;
			Particle.BaseVelocity	+= TransformedUsedAcceleration * DeltaTime;
		}
		END_UPDATE_LOOP;
	}
	else
	{
		BEGIN_UPDATE_LOOP;
		{
			FVector& UsedAcceleration = *((FVector*)(ParticleBase + CurrentOffset));																\
			CONSOLE_PREFETCH(ParticleData + (ParticleIndices[i+1] * ParticleStride));
			CONSOLE_PREFETCH_NEXT_CACHE_LINE(ParticleData + (ParticleIndices[i+1] * ParticleStride));
			Particle.Velocity		+= UsedAcceleration * DeltaTime;
			Particle.BaseVelocity	+= UsedAcceleration * DeltaTime;
		}
		END_UPDATE_LOOP;
	}
#endif
}

UINT UParticleModuleAcceleration::RequiredBytes(FParticleEmitterInstance* Owner)
{
	// FVector UsedAcceleration
	return sizeof(FVector);
}

/*-----------------------------------------------------------------------------
	UParticleModuleAccelerationOverLifetime implementation.
-----------------------------------------------------------------------------*/
IMPLEMENT_CLASS(UParticleModuleAccelerationOverLifetime);

void UParticleModuleAccelerationOverLifetime::Update(FParticleEmitterInstance* Owner, INT Offset, FLOAT DeltaTime)
{
#if UE3_RETAIL_TD
	BEGIN_UPDATE_LOOP;
		const FVector Acceleration = AccelOverLife.GetValue(Particle.RelativeTime, Owner->Component);
		const FVector DeltaVelocity = Acceleration * DeltaTime;
		Particle.Velocity += DeltaVelocity;
		Particle.BaseVelocity += DeltaVelocity;
	END_UPDATE_LOOP;
#else
	UParticleLODLevel* LODLevel	= Owner->SpriteTemplate->GetCurrentLODLevel(Owner);
	check(LODLevel);
	if (bAlwaysInWorldSpace && LODLevel->RequiredModule->bUseLocalSpace)
	{
		FMatrix InvMat = Owner->Component->LocalToWorld.Inverse();
		BEGIN_UPDATE_LOOP;
			// Acceleration should always be in world space...
			FVector Accel = AccelOverLife.GetValue(Particle.RelativeTime, Owner->Component);
			Accel = InvMat.TransformNormal(Accel);
			Particle.Velocity		+= Accel * DeltaTime;
			Particle.BaseVelocity	+= Accel * DeltaTime;
		END_UPDATE_LOOP;
	}
	else
	{
		BEGIN_UPDATE_LOOP;
		// Acceleration should always be in world space...
		FVector Accel = AccelOverLife.GetValue(Particle.RelativeTime, Owner->Component);
		Particle.Velocity		+= Accel * DeltaTime;
		Particle.BaseVelocity	+= Accel * DeltaTime;
		END_UPDATE_LOOP;
	}
#endif
}

/*-----------------------------------------------------------------------------
	UParticleModuleKillBox implementation.
-----------------------------------------------------------------------------*/
IMPLEMENT_CLASS(UParticleModuleKillBox);

	//## BEGIN PROPS ParticleModuleKillBox
//	struct FRawDistributionVector LowerLeftCorner;
//	struct FRawDistributionVector UpperRightCorner;
//	BITFIELD bAbsolute:1;
	//## END PROPS ParticleModuleKillBox

void UParticleModuleKillBox::Update(FParticleEmitterInstance* Owner, INT Offset, FLOAT DeltaTime)
{
	UParticleLODLevel* LODLevel	= Owner->SpriteTemplate->GetCurrentLODLevel(Owner);

	FVector CheckLL = LowerLeftCorner.GetValue(Owner->EmitterTime, Owner->Component);
	FVector CheckUR = UpperRightCorner.GetValue(Owner->EmitterTime, Owner->Component);
	if (bAbsolute == FALSE)
	{
		CheckLL += Owner->Component->LocalToWorld.GetOrigin();
		CheckUR += Owner->Component->LocalToWorld.GetOrigin();
	}
	FBox CheckBox = FBox(CheckLL, CheckUR);

	BEGIN_UPDATE_LOOP;
	{
		FVector Position = Particle.Location;

		if (LODLevel->RequiredModule->bUseLocalSpace)
		{
			Position = Owner->Component->LocalToWorld.TransformNormal(Position);
		}
		else if ((bAxisAlignedAndFixedSize == FALSE) && (bAbsolute == FALSE))
		{
			Position = Owner->Component->LocalToWorld.Inverse().TransformFVector(Position) + Owner->Component->LocalToWorld.GetOrigin();
		}

		// Determine if the particle is inside the box
		UBOOL bIsInside = CheckBox.IsInside(Position);

		// If we are killing on the inside, and it is inside
		//	OR
		// If we are killing on the outside, and it is outside
		// kill the particle
		if (bKillInside == bIsInside)
		{
			// Kill the particle...
			Owner->KillParticle(i);
		}
	}
	END_UPDATE_LOOP;
}

void UParticleModuleKillBox::Render3DPreview(FParticleEmitterInstance* Owner, const FSceneView* View,FPrimitiveDrawInterface* PDI)
{
#if WITH_EDITOR
	FVector CheckLL = LowerLeftCorner.GetValue(Owner->EmitterTime, Owner->Component);
	FVector CheckUR = UpperRightCorner.GetValue(Owner->EmitterTime, Owner->Component);
	
	TArray<FVector> KillboxVerts;
	if (bAxisAlignedAndFixedSize == FALSE)
	{
		KillboxVerts.Add(8);
		KillboxVerts(0).Set(CheckLL.X, CheckLL.Y, CheckLL.Z);
		KillboxVerts(1).Set(CheckLL.X, CheckUR.Y, CheckLL.Z);
		KillboxVerts(2).Set(CheckUR.X, CheckUR.Y, CheckLL.Z);
		KillboxVerts(3).Set(CheckUR.X, CheckLL.Y, CheckLL.Z);
		KillboxVerts(4).Set(CheckLL.X, CheckLL.Y, CheckUR.Z);
		KillboxVerts(5).Set(CheckLL.X, CheckUR.Y, CheckUR.Z);
		KillboxVerts(6).Set(CheckUR.X, CheckUR.Y, CheckUR.Z);
		KillboxVerts(7).Set(CheckUR.X, CheckLL.Y, CheckUR.Z);
	}
	
	if ((bAbsolute == FALSE) && (Owner != NULL) && (Owner->Component != NULL))
	{
		if (bAxisAlignedAndFixedSize == FALSE)
		{
			for (INT i = 0; i < 8; ++i)
			{
				KillboxVerts(i) = Owner->Component->LocalToWorld.TransformFVector(KillboxVerts(i));
			}
		}
		else
		{
			CheckLL += Owner->Component->LocalToWorld.GetOrigin();
			CheckUR += Owner->Component->LocalToWorld.GetOrigin();
		}
	}

	if (bAxisAlignedAndFixedSize == FALSE)
	{
		PDI->DrawLine(KillboxVerts(0), KillboxVerts(1), ModuleEditorColor, SDPG_World);
		PDI->DrawLine(KillboxVerts(1), KillboxVerts(2), ModuleEditorColor, SDPG_World);
		PDI->DrawLine(KillboxVerts(2), KillboxVerts(3), ModuleEditorColor, SDPG_World);
		PDI->DrawLine(KillboxVerts(3), KillboxVerts(0), ModuleEditorColor, SDPG_World);
		PDI->DrawLine(KillboxVerts(4), KillboxVerts(5), ModuleEditorColor, SDPG_World);
		PDI->DrawLine(KillboxVerts(5), KillboxVerts(6), ModuleEditorColor, SDPG_World);
		PDI->DrawLine(KillboxVerts(6), KillboxVerts(7), ModuleEditorColor, SDPG_World);
		PDI->DrawLine(KillboxVerts(7), KillboxVerts(4), ModuleEditorColor, SDPG_World);
		PDI->DrawLine(KillboxVerts(0), KillboxVerts(4), ModuleEditorColor, SDPG_World);
		PDI->DrawLine(KillboxVerts(1), KillboxVerts(5), ModuleEditorColor, SDPG_World);
		PDI->DrawLine(KillboxVerts(2), KillboxVerts(6), ModuleEditorColor, SDPG_World);
		PDI->DrawLine(KillboxVerts(3), KillboxVerts(7), ModuleEditorColor, SDPG_World);
	}
	else
	{
		FBox CheckBox = FBox(CheckLL, CheckUR);

		DrawWireBox(PDI, CheckBox, ModuleEditorColor, SDPG_World);
	}
#endif	//#if WITH_EDITOR
}

/*-----------------------------------------------------------------------------
	UParticleModuleKillHeight implementation.
-----------------------------------------------------------------------------*/
IMPLEMENT_CLASS(UParticleModuleKillHeight);

	//## BEGIN PROPS ParticleModuleKillHeight
//	struct FRawDistributionFloat Height;
//	BITFIELD bAbsolute:1;
	//## END PROPS ParticleModuleKillHeight
void UParticleModuleKillHeight::Update(FParticleEmitterInstance* Owner, INT Offset, FLOAT DeltaTime)
{
	UParticleLODLevel* LODLevel	= Owner->SpriteTemplate->GetCurrentLODLevel(Owner);

	FLOAT CheckHeight = Height.GetValue(Owner->EmitterTime, Owner->Component);
	if (bApplyPSysScale == TRUE)
	{
		FVector OwnerScale = Owner->Component->LocalToWorld.GetScaleVector();
		CheckHeight *= OwnerScale.Z;
	}

	if (bAbsolute == FALSE)
	{
		CheckHeight += Owner->Component->LocalToWorld.GetOrigin().Z;
	}

	BEGIN_UPDATE_LOOP;
	{
		FVector Position = Particle.Location;

		if (LODLevel->RequiredModule->bUseLocalSpace)
		{
			Position = Owner->Component->LocalToWorld.TransformNormal(Position);
		}

		if ((bFloor == TRUE) && (Position.Z < CheckHeight))
		{
			// Kill the particle...
			Owner->KillParticle(i);
		}
		else if ((bFloor == FALSE) && (Position.Z > CheckHeight))
		{
			// Kill the particle...
			Owner->KillParticle(i);
		}
	}
	END_UPDATE_LOOP;
}

void UParticleModuleKillHeight::Render3DPreview(FParticleEmitterInstance* Owner, const FSceneView* View,FPrimitiveDrawInterface* PDI)
{
#if WITH_EDITOR
	FVector OwnerPosition = FVector(0.0f);
	if ((Owner != NULL) && (Owner->Component != NULL))
	{
		OwnerPosition = Owner->Component->LocalToWorld.GetOrigin();
	}
	FLOAT CheckHeight = Height.GetValue(Owner->EmitterTime, Owner->Component);
	FLOAT ScaleValue = 1.0f;
	if (bApplyPSysScale == TRUE)
	{
		FVector OwnerScale = Owner->Component->LocalToWorld.GetScaleVector();
		ScaleValue = OwnerScale.Z;
	}
	CheckHeight *= ScaleValue;
	if (bAbsolute == FALSE)
	{
		CheckHeight += OwnerPosition.Z;
	}

	FLOAT Offset = 100.0f * ScaleValue;
	FVector Pt1 = FVector(OwnerPosition.X - Offset, OwnerPosition.Y - Offset, CheckHeight);
	FVector Pt2 = FVector(OwnerPosition.X + Offset, OwnerPosition.Y - Offset, CheckHeight);
	FVector Pt3 = FVector(OwnerPosition.X - Offset, OwnerPosition.Y + Offset, CheckHeight);
	FVector Pt4 = FVector(OwnerPosition.X + Offset, OwnerPosition.Y + Offset, CheckHeight);

	PDI->DrawLine(Pt1, Pt2, ModuleEditorColor, SDPG_World);
	PDI->DrawLine(Pt1, Pt3, ModuleEditorColor, SDPG_World);
	PDI->DrawLine(Pt2, Pt4, ModuleEditorColor, SDPG_World);
	PDI->DrawLine(Pt3, Pt4, ModuleEditorColor, SDPG_World);
#endif	//#if WITH_EDITOR
}

/*-----------------------------------------------------------------------------
	UParticleModuleLifetime implementation.
-----------------------------------------------------------------------------*/
IMPLEMENT_CLASS(UParticleModuleLifetime);

void UParticleModuleLifetime::Spawn(FParticleEmitterInstance* Owner, INT Offset, FLOAT SpawnTime)
{
	SpawnEx(Owner, Offset, SpawnTime, NULL);
}

/**
 *	Extended version of spawn, allows for using a random stream for distribution value retrieval
 *
 *	@param	Owner				The particle emitter instance that is spawning
 *	@param	Offset				The offset to the modules payload data
 *	@param	SpawnTime			The time of the spawn
 *	@param	InRandomStream		The random stream to use for retrieving random values
 */
void UParticleModuleLifetime::SpawnEx(FParticleEmitterInstance* Owner, INT Offset, FLOAT SpawnTime, class FRandomStream* InRandomStream)
{
	SPAWN_INIT;
	{
		FLOAT MaxLifetime = Lifetime.GetValue(Owner->EmitterTime, Owner->Component, InRandomStream);
		if(Particle.OneOverMaxLifetime > 0.f)
		{
			// Another module already modified lifetime.
			Particle.OneOverMaxLifetime = 1.f / (MaxLifetime + 1.f / Particle.OneOverMaxLifetime);
		}
		else
		{
			// First module to modify lifetime.
			Particle.OneOverMaxLifetime = MaxLifetime > 0.f ? 1.f / MaxLifetime : 0.f;
		}
		Particle.RelativeTime = SpawnTime * Particle.OneOverMaxLifetime;
	}
}

/**
 *	Called when the module is created, this function allows for setting values that make
 *	sense for the type of emitter they are being used in.
 *
 *	@param	Owner			The UParticleEmitter that the module is being added to.
 */
void UParticleModuleLifetime::SetToSensibleDefaults(UParticleEmitter* Owner)
{
	UDistributionFloatUniform* LifetimeDist = Cast<UDistributionFloatUniform>(Lifetime.Distribution);
	if (LifetimeDist)
	{
		LifetimeDist->Min = 1.0f;
		LifetimeDist->Max = 1.0f;
		LifetimeDist->bIsDirty = TRUE;
	}
}

FLOAT UParticleModuleLifetime::GetMaxLifetime()
{
	// Check the distribution for the max value
	FLOAT Min, Max;
	Lifetime.GetOutRange(Min, Max);
	return Max;
}

/**
 *	Call to retrieve the lifetime value at the given time.
 *
 *	@param	Owner		The emitter instance that owns this module
 *	@param	InTime		The time input for retrieving the lifetime value
 *	@param	Data		The data associated with the distribution
 *
 *	@return	FLOAT		The Lifetime value
 */
FLOAT UParticleModuleLifetime::GetLifetimeValue(FParticleEmitterInstance* Owner, FLOAT InTime, UObject* Data)
{
	return Lifetime.GetValue(InTime, Data);
}

/*-----------------------------------------------------------------------------
	UParticleModuleAttractorLine implementation.
-----------------------------------------------------------------------------*/
IMPLEMENT_CLASS(UParticleModuleAttractorLine);

void UParticleModuleAttractorLine::Update(FParticleEmitterInstance* Owner, INT Offset, FLOAT DeltaTime)
{
	FVector Line = EndPoint1 - EndPoint0;
	FVector LineNorm = Line;
	LineNorm.Normalize();

	BEGIN_UPDATE_LOOP;
		// Determine the position of the particle projected on the line
		FVector AdjustedLocation = Particle.Location - Owner->Component->LocalToWorld.GetOrigin();
		FVector EP02Particle = AdjustedLocation - EndPoint0;

		FVector ProjectedParticle = Line * (Line | EP02Particle) / (Line | Line);

		// Determine the 'ratio' of the line that has been traveled by the particle
		FLOAT VRatioX = 0.0f;
		FLOAT VRatioY = 0.0f;
		FLOAT VRatioZ = 0.0f;

		if (Line.X)
			VRatioX = (ProjectedParticle.X - EndPoint0.X) / Line.X;
		if (Line.Y)
			VRatioY = (ProjectedParticle.Y - EndPoint0.Y) / Line.Y;
		if (Line.Z)
			VRatioZ = (ProjectedParticle.Z - EndPoint0.Z) / Line.Z;

		bool bProcess = false;
		FLOAT fRatio = 0.0f;

		if (VRatioX || VRatioY || VRatioZ)
		{
			// If there are multiple ratios, they should be the same...
			if (VRatioX)
				fRatio = VRatioX;
			else
			if (VRatioY)
				fRatio = VRatioY;
			else
			if (VRatioZ)
				fRatio = VRatioZ;
		}

		if ((fRatio >= 0.0f) && (fRatio <= 1.0f))
			bProcess = true;

		if (bProcess)
		{
			// Look up the Range and Strength at that position on the line
			FLOAT AttractorRange = Range.GetValue(fRatio, Owner->Component);
	        
			FVector LineToPoint = AdjustedLocation - ProjectedParticle;
    		FLOAT Distance = LineToPoint.Size();

			if ((AttractorRange > 0) && (Distance <= AttractorRange))
			{
				// Adjust the strength based on the range ratio
				FLOAT AttractorStrength = Strength.GetValue((AttractorRange - Distance) / AttractorRange, Owner->Component);
				FVector Direction = LineToPoint^Line;
    			// Adjust the VELOCITY of the particle based on the attractor... 
        		Particle.Velocity += Direction * AttractorStrength * DeltaTime;
			}
		}
	END_UPDATE_LOOP;
}

void UParticleModuleAttractorLine::Render3DPreview(FParticleEmitterInstance* Owner, const FSceneView* View,FPrimitiveDrawInterface* PDI)
{
#if WITH_EDITOR
	PDI->DrawLine(EndPoint0, EndPoint1, ModuleEditorColor, SDPG_World);

	UParticleLODLevel* LODLevel = Owner->SpriteTemplate->GetLODLevel(0);
	check(LODLevel);
	FLOAT CurrRatio = Owner->EmitterTime / LODLevel->RequiredModule->EmitterDuration;
	FLOAT LineRange = Range.GetValue(CurrRatio, Owner->Component);

	// Determine the position of the range at this time.
	FVector LinePos = EndPoint0 + CurrRatio * (EndPoint1 - EndPoint0);

	// Draw a wire star at the position of the range.
	DrawWireStar(PDI,LinePos, 10.0f, ModuleEditorColor, SDPG_World);
	// Draw bounding circle for the current range.
	// This should be oriented such that it appears correctly... ie, as 'open' to the camera as possible
	DrawCircle(PDI,LinePos, FVector(1,0,0), FVector(0,1,0), ModuleEditorColor, LineRange, 32, SDPG_World);
#endif	//#if WITH_EDITOR
}

/*-----------------------------------------------------------------------------
	UParticleModuleAttractorParticle implementation.
-----------------------------------------------------------------------------*/
IMPLEMENT_CLASS(UParticleModuleAttractorParticle);
/**
 *	UParticleModuleAttractorParticle::Spawn
 */
void UParticleModuleAttractorParticle::Spawn(FParticleEmitterInstance* Owner, INT Offset, FLOAT SpawnTime)
{
	// We need to look up the emitter instance...
	// This may not need to be done every Spawn, but in the short term, it will to be safe.
	// (In the editor, the source emitter may be deleted, etc...)
	FParticleEmitterInstance* AttractorEmitterInst = NULL;
	if (EmitterName != NAME_None)
	{
		for (INT ii = 0; ii < Owner->Component->EmitterInstances.Num(); ii++)
		{
			FParticleEmitterInstance* pkEmitInst = Owner->Component->EmitterInstances(ii);
			if (pkEmitInst && (pkEmitInst->SpriteTemplate->EmitterName == EmitterName))
			{
				AttractorEmitterInst = pkEmitInst;
				break;
			}
		}
	}

	if (AttractorEmitterInst == NULL)
	{
		// No source emitter, so we don't spawn??
		return;
	}

	SPAWN_INIT
	{
		PARTICLE_ELEMENT(FAttractorParticlePayload,	Data);
		
		FBaseParticle* Source = AttractorEmitterInst->GetParticle(LastSelIndex);
		if (Source == NULL)
		{
			switch (SelectionMethod)
			{
			case EAPSM_Random:
				LastSelIndex		= appTrunc(appSRand() * AttractorEmitterInst->ActiveParticles);
				Data.SourceIndex	= LastSelIndex;
				break;
			case EAPSM_Sequential:
				{
					for (INT ui = 0; ui < AttractorEmitterInst->ActiveParticles; ui++)
					{
						Source = AttractorEmitterInst->GetParticle(ui);
						if (Source)
						{
							LastSelIndex		= ui;
							Data.SourceIndex	= LastSelIndex;
							break;
						}
					}
				}
				break;
			}
			Data.SourcePointer	= (UINT)(PTRINT)Source;
			if (Source)
			{
				Data.SourceVelocity	= Source->Velocity;
			}
		}
		else
		{
			Data.SourceIndex = LastSelIndex++;
		}
	}
}

/**
 *	UParticleModuleAttractorParticle::Update
 */
void UParticleModuleAttractorParticle::Update(FParticleEmitterInstance* Owner, INT Offset, FLOAT DeltaTime)
{
	// We need to look up the emitter instance...
	// This may not need to be done every Spawn, but in the short term, it will to be safe.
	// (In the editor, the source emitter may be deleted, etc...)
	FParticleEmitterInstance* AttractorEmitterInst = NULL;
	if (EmitterName != NAME_None)
	{
		for (INT ii = 0; ii < Owner->Component->EmitterInstances.Num(); ii++)
		{
			FParticleEmitterInstance* pkEmitInst = Owner->Component->EmitterInstances(ii);
			if (pkEmitInst && (pkEmitInst->SpriteTemplate->EmitterName == EmitterName))
			{
				AttractorEmitterInst = pkEmitInst;
				break;
			}
		}
	}

	if (AttractorEmitterInst == NULL)
	{
		// No source emitter, so we don't update??
		return;
	}

	UParticleLODLevel* LODLevel		= Owner->SpriteTemplate->GetCurrentLODLevel(Owner);
	check(LODLevel);
	UParticleLODLevel* SrcLODLevel	= Owner->SpriteTemplate->GetCurrentLODLevel(AttractorEmitterInst);
	check(SrcLODLevel);

	UBOOL bUseLocalSpace = LODLevel->RequiredModule->bUseLocalSpace;
	UBOOL bSrcUseLocalSpace = SrcLODLevel->RequiredModule->bUseLocalSpace;

	BEGIN_UPDATE_LOOP;
	{
		// Find the source particle
		PARTICLE_ELEMENT(FAttractorParticlePayload,	Data);

		if (Data.SourceIndex == 0xffffffff)
		{
#if 1
			if (bInheritSourceVel)
			{
				Particle.Velocity	+= Data.SourceVelocity;
			}
#endif
			CONTINUE_UPDATE_LOOP;
		}

		FBaseParticle* Source = AttractorEmitterInst->GetParticle(Data.SourceIndex);
		if (!Source)
		{
			CONTINUE_UPDATE_LOOP;
		}

		if ((Data.SourcePointer != 0) && 
			(Source != (FBaseParticle*)(PTRINT)(Data.SourcePointer)) && 
			(bRenewSource == FALSE))
		{
			Data.SourceIndex	= 0xffffffff;
			Data.SourcePointer	= 0;
#if 0
			if (bInheritSourceVel)
			{
				Particle.Velocity		+= Data.SourceVelocity;
				Particle.BaseVelocity	+= Data.SourceVelocity;
			}
#endif
			CONTINUE_UPDATE_LOOP;
		}

		FLOAT	AttractorRange		= Range.GetValue(Source->RelativeTime, Owner->Component);
		FVector SrcLocation			= Source->Location;
		FVector	ParticleLocation	= Particle.Location;
		if (bUseLocalSpace != bSrcUseLocalSpace)
		{
			if (bSrcUseLocalSpace)
			{
				SrcLocation = Owner->Component->LocalToWorld.TransformNormal(SrcLocation);
			}
			if (bUseLocalSpace)
			{
				ParticleLocation = Owner->Component->LocalToWorld.TransformNormal(Particle.Location);
			}
		}

		FVector Dir			= SrcLocation - ParticleLocation;
		FLOAT	Distance	= Dir.Size();
		if (Distance <= AttractorRange)
		{
			// Determine the strength
			FLOAT AttractorStrength = 0.0f;

			if (bStrengthByDistance)
			{
				// on actual distance
				AttractorStrength = Strength.GetValue((AttractorRange - Distance) / AttractorRange);
			}
			else
			{
				// on emitter time
				AttractorStrength = Strength.GetValue(Source->RelativeTime, Owner->Component);
			}

			// Adjust the VELOCITY of the particle based on the attractor... 
			Dir.Normalize();
    		Particle.Velocity	+= Dir * AttractorStrength * DeltaTime;
			Data.SourceVelocity	 = Source->Velocity;
			if (bAffectBaseVelocity)
			{
				Particle.BaseVelocity	+= Dir * AttractorStrength * DeltaTime;
			}
		}
	}
	END_UPDATE_LOOP;
}

/**
 *	Retrieve the require number of bytes for the particle payload
 *
 *	@param	Owner		The emitter instance that is inquiring
 *
 *	@return	UINT		The size of the particle payload required
 */
UINT UParticleModuleAttractorParticle::RequiredBytes(FParticleEmitterInstance* Owner)
{
	return sizeof(FAttractorParticlePayload);
}

/*-----------------------------------------------------------------------------
	UParticleModuleAttractorPoint implementation.
-----------------------------------------------------------------------------*/
IMPLEMENT_CLASS(UParticleModuleAttractorPoint);

void UParticleModuleAttractorPoint::Update(FParticleEmitterInstance* Owner, INT Offset, FLOAT DeltaTime)
{
	check(Owner);
	UParticleSystemComponent* Component = Owner->Component;

	// Grab the position of the attractor in Emitter time???
	FVector AttractorPosition = Position.GetValue(Owner->EmitterTime, Component);
	FLOAT AttractorRange = Range.GetValue(Owner->EmitterTime, Component);

	FVector Scale = FVector(1.0f, 1.0f, 1.0f);

	UParticleLODLevel* LODLevel	= Owner->SpriteTemplate->GetCurrentLODLevel(Owner);
	check(LODLevel);
	check(LODLevel->RequiredModule);
	if ( (LODLevel->RequiredModule->bUseLocalSpace == FALSE) && ( bUseWorldSpacePosition == FALSE ) )
	{
		// Transform the attractor into world space
		AttractorPosition = Component->LocalToWorld.TransformFVector(AttractorPosition);

		Scale *= Component->Scale * Component->Scale3D;
		AActor* Actor = Component->GetOwner();
		if (Actor && !Component->AbsoluteScale)
		{
			Scale *= Actor->DrawScale * Actor->DrawScale3D;
		}
	}
	FLOAT ScaleSize = Scale.Size();

	AttractorRange *= ScaleSize;

	BEGIN_UPDATE_LOOP;
		// If the particle is within range...
		FVector Dir = AttractorPosition - Particle.Location;
		FLOAT Distance = Dir.Size();
		if (Distance <= AttractorRange)
		{
			// Determine the strength
			FLOAT AttractorStrength = 0.0f;

			if (StrengthByDistance)
			{
				// on actual distance
				if(AttractorRange == 0.0f)
				{
					AttractorStrength = 0.0f;
				}
				else
				{
					AttractorStrength = Strength.GetValue((AttractorRange - Distance) / AttractorRange);
				}
			}
			else
			{
				// on emitter time
				AttractorStrength = Strength.GetValue(Owner->EmitterTime, Component);
			}
			if ( (LODLevel->RequiredModule->bUseLocalSpace == FALSE) && ( bUseWorldSpacePosition == FALSE ) )
			{
				AttractorStrength *= ScaleSize;
			}

			// Adjust the VELOCITY of the particle based on the attractor... 
			Dir.Normalize();
    		Particle.Velocity	+= Dir * AttractorStrength * DeltaTime;
			if (bAffectBaseVelocity)
			{
				Particle.BaseVelocity	+= Dir * AttractorStrength * DeltaTime;
			}
		}
	END_UPDATE_LOOP;
}

void UParticleModuleAttractorPoint::Render3DPreview(FParticleEmitterInstance* Owner, const FSceneView* View,FPrimitiveDrawInterface* PDI)
{
#if WITH_EDITOR
	FVector PointPos = Position.GetValue(Owner->EmitterTime, Owner->Component);
//    FLOAT PointStr = Strength.GetValue(Owner->EmitterTime, Owner->Component);
	FLOAT PointRange = Range.GetValue(Owner->EmitterTime, Owner->Component);

	// Draw a wire star at the position.
	DrawWireStar(PDI,PointPos, 10.0f, ModuleEditorColor, SDPG_World);
	
	// Draw bounding circles for the range.
	DrawCircle(PDI,PointPos, FVector(1,0,0), FVector(0,1,0), ModuleEditorColor, PointRange, 32, SDPG_World);
	DrawCircle(PDI,PointPos, FVector(1,0,0), FVector(0,0,1), ModuleEditorColor, PointRange, 32, SDPG_World);
	DrawCircle(PDI,PointPos, FVector(0,1,0), FVector(0,0,1), ModuleEditorColor, PointRange, 32, SDPG_World);

	// Draw lines showing the path of travel...
	INT	NumKeys = Position.Distribution->GetNumKeys();
	INT	NumSubCurves = Position.Distribution->GetNumSubCurves();

	FVector InitialPosition;
	FVector SamplePosition[2];

	for (INT i = 0; i < NumKeys; i++)
	{
		FLOAT X = Position.Distribution->GetKeyOut(0, i);
		FLOAT Y = Position.Distribution->GetKeyOut(1, i);
		FLOAT Z = Position.Distribution->GetKeyOut(2, i);

		if (i == 0)
		{
			InitialPosition.X = X;
			InitialPosition.Y = Y;
			InitialPosition.Z = Z;
			SamplePosition[1].X = X;
			SamplePosition[1].Y = Y;
			SamplePosition[1].Z = Z;
		}
		else
		{
			SamplePosition[0].X = SamplePosition[1].X;
			SamplePosition[0].Y = SamplePosition[1].Y;
			SamplePosition[0].Z = SamplePosition[1].Z;
			SamplePosition[1].X = X;
			SamplePosition[1].Y = Y;
			SamplePosition[1].Z = Z;

			// Draw a line...
			PDI->DrawLine(SamplePosition[0], SamplePosition[1], ModuleEditorColor, SDPG_World);
		}
	}
#endif	//#if WITH_EDITOR
}

#if UE3_RETAIL_TD
static_assert(sizeof(UParticleModuleAcceleration) == 0x70);
static_assert(sizeof(UParticleModuleAccelerationBase) == 0x54);
static_assert(sizeof(UParticleModuleAccelerationOverLifetime) == 0x70);
static_assert(sizeof(UParticleModuleAttractorBase) == 0x54);
static_assert(sizeof(UParticleModuleAttractorLine) == 0xa4);
static_assert(sizeof(UParticleModuleAttractorParticle) == 0xa0);
static_assert(sizeof(UParticleModuleAttractorPoint) == 0xac);
static_assert(sizeof(UParticleModuleKillBase) == 0x54);
static_assert(sizeof(UParticleModuleKillBox) == 0x90);
static_assert(sizeof(UParticleModuleKillHeight) == 0x74);
static_assert(sizeof(UParticleModuleLifetime) == 0x70);
static_assert(sizeof(UParticleModuleLifetimeBase) == 0x54);
static_assert(sizeof(UParticleModuleMeshRotation) == 0x74);
static_assert(sizeof(UParticleModuleMeshRotationRate) == 0x70);
static_assert(sizeof(UParticleModuleMeshRotationRateMultiplyLife) == 0x70);
static_assert(sizeof(UParticleModuleOrientationAxisLock) == 0x58);
static_assert(sizeof(UParticleModuleOrientationBase) == 0x54);
static_assert(sizeof(UParticleModuleRotation) == 0x70);
static_assert(sizeof(UParticleModuleRotationBase) == 0x54);
static_assert(sizeof(UParticleModuleRotationOverLifetime) == 0x74);
static_assert(sizeof(UParticleModuleRotationRate) == 0x70);
static_assert(sizeof(UParticleModuleRotationRateBase) == 0x54);
static_assert(sizeof(UParticleModuleRotationRateMultiplyLife) == 0x70);
static_assert(offsetof(UParticleModuleAcceleration, Acceleration) == 0x54);
static_assert(offsetof(UParticleModuleAccelerationOverLifetime, AccelOverLife) == 0x54);

namespace UE3::RetailEngine
{
#define UE3_RETAIL_KINEMATIC_MODULE(Name) UClass* StaticClass##Name() { return U##Name::StaticClass(); }
UE3_RETAIL_KINEMATIC_MODULE(ParticleModuleAcceleration)
UE3_RETAIL_KINEMATIC_MODULE(ParticleModuleAccelerationBase)
UE3_RETAIL_KINEMATIC_MODULE(ParticleModuleAccelerationOverLifetime)
UE3_RETAIL_KINEMATIC_MODULE(ParticleModuleAttractorBase)
UE3_RETAIL_KINEMATIC_MODULE(ParticleModuleAttractorLine)
UE3_RETAIL_KINEMATIC_MODULE(ParticleModuleAttractorParticle)
UE3_RETAIL_KINEMATIC_MODULE(ParticleModuleAttractorPoint)
UE3_RETAIL_KINEMATIC_MODULE(ParticleModuleKillBase)
UE3_RETAIL_KINEMATIC_MODULE(ParticleModuleKillBox)
UE3_RETAIL_KINEMATIC_MODULE(ParticleModuleKillHeight)
UE3_RETAIL_KINEMATIC_MODULE(ParticleModuleLifetime)
UE3_RETAIL_KINEMATIC_MODULE(ParticleModuleLifetimeBase)
UE3_RETAIL_KINEMATIC_MODULE(ParticleModuleMeshRotation)
UE3_RETAIL_KINEMATIC_MODULE(ParticleModuleMeshRotationRate)
UE3_RETAIL_KINEMATIC_MODULE(ParticleModuleMeshRotationRateMultiplyLife)
UE3_RETAIL_KINEMATIC_MODULE(ParticleModuleOrientationAxisLock)
UE3_RETAIL_KINEMATIC_MODULE(ParticleModuleOrientationBase)
UE3_RETAIL_KINEMATIC_MODULE(ParticleModuleRotation)
UE3_RETAIL_KINEMATIC_MODULE(ParticleModuleRotationBase)
UE3_RETAIL_KINEMATIC_MODULE(ParticleModuleRotationOverLifetime)
UE3_RETAIL_KINEMATIC_MODULE(ParticleModuleRotationRate)
UE3_RETAIL_KINEMATIC_MODULE(ParticleModuleRotationRateBase)
UE3_RETAIL_KINEMATIC_MODULE(ParticleModuleRotationRateMultiplyLife)
#undef UE3_RETAIL_KINEMATIC_MODULE
}
#endif
