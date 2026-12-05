/*=============================================================================
	UnParticleModules.cpp: Particle module implementation.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineParticleClasses.h"
#include "EnginePhysicsClasses.h"
#include "EngineAnimClasses.h"

/*-----------------------------------------------------------------------------
	Abstract base modules used for categorization.
-----------------------------------------------------------------------------*/

#if !UE3_RETAIL_TD
IMPLEMENT_CLASS(UParticleModuleSubUVBase);
#endif
#if !UE3_RETAIL_NATIVE_LOOKUP
IMPLEMENT_CLASS(UParticleModuleUberBase);
#endif


/*-----------------------------------------------------------------------------
	Helper functions.
-----------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------------
	UParticleModuleSourceMovement implementation.
-----------------------------------------------------------------------------*/
IMPLEMENT_CLASS(UParticleModuleSourceMovement);

/**
 *	Called on an emitter when all other update operations have taken place
 *	INCLUDING bounding box calculations!
 *	
 *	@param	Owner		The FParticleEmitterInstance that 'owns' the particle.
 *	@param	Offset		The modules offset into the data payload of the particle.
 *	@param	DeltaTime	The time since the last update.
 */
void UParticleModuleSourceMovement::FinalUpdate(FParticleEmitterInstance* Owner, INT Offset, FLOAT DeltaTime)
{
	Super::FinalUpdate(Owner, Offset, DeltaTime);
	// If enabled, update the source offset translation for all particles...
	if (Owner && Owner->Component)
	{
		FVector FrameDiff = Owner->Component->LocalToWorld.GetOrigin() - Owner->Component->OldPosition;
		BEGIN_UPDATE_LOOP;
		{
			// Rough estimation of the particle being alive for more than a frame
			if (Particle.RelativeTime > (2.0f * DeltaTime * Particle.OneOverMaxLifetime))
			{
				FVector	Scale = SourceMovementScale.GetValue(Particle.RelativeTime, Owner->Component);
				Particle.Location += (Scale * FrameDiff);
			}
		}
		END_UPDATE_LOOP;
	}
}

/*-----------------------------------------------------------------------------
	UParticleModuleMeshRotation_Seeded implementation.
-----------------------------------------------------------------------------*/
IMPLEMENT_CLASS(UParticleModuleMeshRotation_Seeded);
/**
 *	Called on a particle when it is spawned.
 *
 *	@param	Owner			The emitter instance that spawned the particle
 *	@param	Offset			The payload data offset for this module
 *	@param	SpawnTime		The spawn time of the particle
 */
void UParticleModuleMeshRotation_Seeded::Spawn(FParticleEmitterInstance* Owner, INT Offset, FLOAT SpawnTime)
{
	FParticleRandomSeedInstancePayload* Payload = (FParticleRandomSeedInstancePayload*)(Owner->GetModuleInstanceData(this));
	SpawnEx(Owner, Offset, SpawnTime, (Payload != NULL) ? &(Payload->RandomStream) : NULL);
}

/**
 *	Returns the number of bytes the module requires in the emitters 'per-instance' data block.
 *	
 *	@param	Owner		The FParticleEmitterInstance that 'owns' the particle.
 *
 *	@return UINT		The number of bytes the module needs per emitter instance.
 */
UINT UParticleModuleMeshRotation_Seeded::RequiredBytesPerInstance(FParticleEmitterInstance* Owner)
{
	return RandomSeedInfo.GetInstancePayloadSize();
}

/**
 *	Allows the module to prep its 'per-instance' data block.
 *	
 *	@param	Owner		The FParticleEmitterInstance that 'owns' the particle.
 *	@param	InstData	Pointer to the data block for this module.
 */
UINT UParticleModuleMeshRotation_Seeded::PrepPerInstanceBlock(FParticleEmitterInstance* Owner, void* InstData)
{
	return PrepRandomSeedInstancePayload(Owner, (FParticleRandomSeedInstancePayload*)InstData, RandomSeedInfo);
}

/** 
 *	Called when an emitter instance is looping...
 *
 *	@param	Owner	The emitter instance that owns this module
 */
void UParticleModuleMeshRotation_Seeded::EmitterLoopingNotify(FParticleEmitterInstance* Owner)
{
	if (RandomSeedInfo.bResetSeedOnEmitterLooping == TRUE)
	{
		FParticleRandomSeedInstancePayload* Payload = (FParticleRandomSeedInstancePayload*)(Owner->GetModuleInstanceData(this));
		PrepRandomSeedInstancePayload(Owner, Payload, RandomSeedInfo);
	}
}

/*-----------------------------------------------------------------------------
	UParticleModuleMeshRotationRate_Seeded implementation.
-----------------------------------------------------------------------------*/
IMPLEMENT_CLASS(UParticleModuleMeshRotationRate_Seeded);
/**
 *	Called on a particle when it is spawned.
 *
 *	@param	Owner			The emitter instance that spawned the particle
 *	@param	Offset			The payload data offset for this module
 *	@param	SpawnTime		The spawn time of the particle
 */
void UParticleModuleMeshRotationRate_Seeded::Spawn(FParticleEmitterInstance* Owner, INT Offset, FLOAT SpawnTime)
{
	FParticleRandomSeedInstancePayload* Payload = (FParticleRandomSeedInstancePayload*)(Owner->GetModuleInstanceData(this));
	SpawnEx(Owner, Offset, SpawnTime, (Payload != NULL) ? &(Payload->RandomStream) : NULL);
}

/**
 *	Returns the number of bytes the module requires in the emitters 'per-instance' data block.
 *	
 *	@param	Owner		The FParticleEmitterInstance that 'owns' the particle.
 *
 *	@return UINT		The number of bytes the module needs per emitter instance.
 */
UINT UParticleModuleMeshRotationRate_Seeded::RequiredBytesPerInstance(FParticleEmitterInstance* Owner)
{
	return RandomSeedInfo.GetInstancePayloadSize();
}

/**
 *	Allows the module to prep its 'per-instance' data block.
 *	
 *	@param	Owner		The FParticleEmitterInstance that 'owns' the particle.
 *	@param	InstData	Pointer to the data block for this module.
 */
UINT UParticleModuleMeshRotationRate_Seeded::PrepPerInstanceBlock(FParticleEmitterInstance* Owner, void* InstData)
{
	return PrepRandomSeedInstancePayload(Owner, (FParticleRandomSeedInstancePayload*)InstData, RandomSeedInfo);
}

/** 
 *	Called when an emitter instance is looping...
 *
 *	@param	Owner	The emitter instance that owns this module
 */
void UParticleModuleMeshRotationRate_Seeded::EmitterLoopingNotify(FParticleEmitterInstance* Owner)
{
	if (RandomSeedInfo.bResetSeedOnEmitterLooping == TRUE)
	{
		FParticleRandomSeedInstancePayload* Payload = (FParticleRandomSeedInstancePayload*)(Owner->GetModuleInstanceData(this));
		PrepRandomSeedInstancePayload(Owner, Payload, RandomSeedInfo);
	}
}

/*-----------------------------------------------------------------------------
	UParticleModuleMeshRotationRateOverLife implementation.
-----------------------------------------------------------------------------*/
IMPLEMENT_CLASS(UParticleModuleMeshRotationRateOverLife);

/**
 *	Called during the spawning of a particle.
 *	
 *	@param	Owner		The emitter instance that owns the particle.
 *	@param	Offset		The offset into the particle payload for this module.
 *	@param	SpawnTime	The spawn time of the particle.
 */
void UParticleModuleMeshRotationRateOverLife::Spawn(FParticleEmitterInstance* Owner, INT Offset, FLOAT SpawnTime)
{
	FParticleMeshEmitterInstance* MeshInst = CastEmitterInstance<FParticleMeshEmitterInstance>(Owner);
	if ((MeshInst == NULL) || (MeshInst->MeshRotationOffset == 0))
	{
		return;
	}

	SPAWN_INIT;
	{
		FMeshRotationPayloadData* PayloadData = (FMeshRotationPayloadData*)((BYTE*)&Particle + MeshInst->MeshRotationOffset);
		FVector RateValue = RotRate.GetValue(Particle.RelativeTime, Owner->Component);// * ((FLOAT)PI/180.f);
		RateValue.X = RateValue.X * 360.0f;
		RateValue.Y = RateValue.Y * 360.0f;
		RateValue.Z = RateValue.Z * 360.0f;

		if (bScaleRotRate == FALSE)
		{
			PayloadData->RotationRate += RateValue;
		}
		else
		{
			PayloadData->RotationRate *= RateValue;
		}
	}
}

/**
 *	Called during the spawning of particles in the emitter instance.
 *	
 *	@param	Owner		The emitter instance that owns the particle.
 *	@param	Offset		The offset into the particle payload for this module.
 *	@param	DeltaTime	The time slice for this update.
 */
void UParticleModuleMeshRotationRateOverLife::Update(FParticleEmitterInstance* Owner, INT Offset, FLOAT DeltaTime)
{
	FParticleMeshEmitterInstance* MeshInst = CastEmitterInstance<FParticleMeshEmitterInstance>(Owner);
	if ((MeshInst == NULL) || (MeshInst->MeshRotationOffset == 0))
	{
		return;
	}

	FMeshRotationPayloadData* PayloadData;
	FVector RateValue;
	if (bScaleRotRate == FALSE)
	{
		BEGIN_UPDATE_LOOP;
		{
			PayloadData = (FMeshRotationPayloadData*)((BYTE*)&Particle + MeshInst->MeshRotationOffset);
			RateValue = RotRate.GetValue(Particle.RelativeTime, Owner->Component);// * ((FLOAT)PI/180.f);
			RateValue.X = RateValue.X * 360.0f;
			RateValue.Y = RateValue.Y * 360.0f;
			RateValue.Z = RateValue.Z * 360.0f;
			PayloadData->RotationRate += RateValue;
		}
		END_UPDATE_LOOP;
	}
	else
	{
		BEGIN_UPDATE_LOOP;
		{
			PayloadData = (FMeshRotationPayloadData*)((BYTE*)&Particle + MeshInst->MeshRotationOffset);
			RateValue = RotRate.GetValue(Particle.RelativeTime, Owner->Component);// * ((FLOAT)PI/180.f);
			RateValue.X = RateValue.X * 360.0f;
			RateValue.Y = RateValue.Y * 360.0f;
			RateValue.Z = RateValue.Z * 360.0f;
			PayloadData->RotationRate *= RateValue;
		}
		END_UPDATE_LOOP;
	}
}

/**
 *	Called when the module is created, this function allows for setting values that make
 *	sense for the type of emitter they are being used in.
 *
 *	@param	Owner			The UParticleEmitter that the module is being added to.
 */
void UParticleModuleMeshRotationRateOverLife::SetToSensibleDefaults(UParticleEmitter* Owner)
{
	UDistributionVectorConstantCurve* RotRateDist = Cast<UDistributionVectorConstantCurve>(RotRate.Distribution);
	if (RotRateDist)
	{
		RotRateDist->ConstantCurve.AddPoint(0.0f, FVector(0.0f, 0.0f, 0.0f));
		RotRateDist->ConstantCurve.AddPoint(1.0f, FVector(1.0f, 1.0f, 1.0f));
		RotRateDist->bIsDirty = TRUE;
	}
}

/*-----------------------------------------------------------------------------
	UParticleModuleRotation_Seeded implementation.
-----------------------------------------------------------------------------*/
IMPLEMENT_CLASS(UParticleModuleRotation_Seeded);

/**
 *	Called on a particle when it is spawned.
 *
 *	@param	Owner			The emitter instance that spawned the particle
 *	@param	Offset			The payload data offset for this module
 *	@param	SpawnTime		The spawn time of the particle
 */
void UParticleModuleRotation_Seeded::Spawn(FParticleEmitterInstance* Owner, INT Offset, FLOAT SpawnTime)
{
	FParticleRandomSeedInstancePayload* Payload = (FParticleRandomSeedInstancePayload*)(Owner->GetModuleInstanceData(this));
	SpawnEx(Owner, Offset, SpawnTime, (Payload != NULL) ? &(Payload->RandomStream) : NULL);
}

/**
 *	Returns the number of bytes the module requires in the emitters 'per-instance' data block.
 *	
 *	@param	Owner		The FParticleEmitterInstance that 'owns' the particle.
 *
 *	@return UINT		The number of bytes the module needs per emitter instance.
 */
UINT UParticleModuleRotation_Seeded::RequiredBytesPerInstance(FParticleEmitterInstance* Owner)
{
	return RandomSeedInfo.GetInstancePayloadSize();
}

/**
 *	Allows the module to prep its 'per-instance' data block.
 *	
 *	@param	Owner		The FParticleEmitterInstance that 'owns' the particle.
 *	@param	InstData	Pointer to the data block for this module.
 */
UINT UParticleModuleRotation_Seeded::PrepPerInstanceBlock(FParticleEmitterInstance* Owner, void* InstData)
{
	return PrepRandomSeedInstancePayload(Owner, (FParticleRandomSeedInstancePayload*)InstData, RandomSeedInfo);
}

/** 
 *	Called when an emitter instance is looping...
 *
 *	@param	Owner	The emitter instance that owns this module
 */
void UParticleModuleRotation_Seeded::EmitterLoopingNotify(FParticleEmitterInstance* Owner)
{
	if (RandomSeedInfo.bResetSeedOnEmitterLooping == TRUE)
	{
		FParticleRandomSeedInstancePayload* Payload = (FParticleRandomSeedInstancePayload*)(Owner->GetModuleInstanceData(this));
		PrepRandomSeedInstancePayload(Owner, Payload, RandomSeedInfo);
	}
}

/*-----------------------------------------------------------------------------
	UParticleModuleRotationRate_Seeded implementation.
-----------------------------------------------------------------------------*/
IMPLEMENT_CLASS(UParticleModuleRotationRate_Seeded);

/**
 *	Called on a particle when it is spawned.
 *
 *	@param	Owner			The emitter instance that spawned the particle
 *	@param	Offset			The payload data offset for this module
 *	@param	SpawnTime		The spawn time of the particle
 */
void UParticleModuleRotationRate_Seeded::Spawn(FParticleEmitterInstance* Owner, INT Offset, FLOAT SpawnTime)
{
	FParticleRandomSeedInstancePayload* Payload = (FParticleRandomSeedInstancePayload*)(Owner->GetModuleInstanceData(this));
	SpawnEx(Owner, Offset, SpawnTime, (Payload != NULL) ? &(Payload->RandomStream) : NULL);
}

/**
 *	Returns the number of bytes the module requires in the emitters 'per-instance' data block.
 *	
 *	@param	Owner		The FParticleEmitterInstance that 'owns' the particle.
 *
 *	@return UINT		The number of bytes the module needs per emitter instance.
 */
UINT UParticleModuleRotationRate_Seeded::RequiredBytesPerInstance(FParticleEmitterInstance* Owner)
{
	return RandomSeedInfo.GetInstancePayloadSize();
}

/**
 *	Allows the module to prep its 'per-instance' data block.
 *	
 *	@param	Owner		The FParticleEmitterInstance that 'owns' the particle.
 *	@param	InstData	Pointer to the data block for this module.
 */
UINT UParticleModuleRotationRate_Seeded::PrepPerInstanceBlock(FParticleEmitterInstance* Owner, void* InstData)
{
	return PrepRandomSeedInstancePayload(Owner, (FParticleRandomSeedInstancePayload*)InstData, RandomSeedInfo);
}

/** 
 *	Called when an emitter instance is looping...
 *
 *	@param	Owner	The emitter instance that owns this module
 */
void UParticleModuleRotationRate_Seeded::EmitterLoopingNotify(FParticleEmitterInstance* Owner)
{
	if (RandomSeedInfo.bResetSeedOnEmitterLooping == TRUE)
	{
		FParticleRandomSeedInstancePayload* Payload = (FParticleRandomSeedInstancePayload*)(Owner->GetModuleInstanceData(this));
		PrepRandomSeedInstancePayload(Owner, Payload, RandomSeedInfo);
	}
}

/*-----------------------------------------------------------------------------
	UParticleModuleSubUV implementation.
-----------------------------------------------------------------------------*/
#if !UE3_RETAIL_TD
IMPLEMENT_CLASS(UParticleModuleSubUV);

void UParticleModuleSubUV::Spawn(FParticleEmitterInstance* Owner, INT Offset, FLOAT SpawnTime)
{
	check(Owner->SpriteTemplate);

	UParticleLODLevel* LODLevel	= Owner->SpriteTemplate->GetCurrentLODLevel(Owner);
	check(LODLevel);
	// Grab the interpolation method...
	EParticleSubUVInterpMethod eMethod = (EParticleSubUVInterpMethod)(LODLevel->RequiredModule->InterpolationMethod);
	if ((eMethod == PSUVIM_None) || (Owner->SubUVDataOffset == 0))
	{
		return;
	}

	UParticleModuleTypeDataBase* TypeDataBase = Cast<UParticleModuleTypeDataBase>(LODLevel->TypeDataModule);
	UBOOL bSpawn = (TypeDataBase == NULL) ? TRUE : TypeDataBase->SupportsSubUV();
	UBOOL bMeshEmitter = (TypeDataBase == NULL) ? FALSE : TypeDataBase->IsAMeshEmitter();
	if (bSpawn == TRUE)
	{
		UParticleLODLevel* HighestLODLevel = Owner->SpriteTemplate->GetLODLevel(0);
		check(HighestLODLevel);

		// This is NOT directUV!
		LODLevel->RequiredModule->bDirectUV = false;

		INT	PayloadOffset	= Owner->SubUVDataOffset;
		INT iTotalSubImages = LODLevel->RequiredModule->SubImages_Horizontal * LODLevel->RequiredModule->SubImages_Vertical;
		EParticleSubUVInterpMethod eMethod = (EParticleSubUVInterpMethod)(LODLevel->RequiredModule->InterpolationMethod);
		if ((eMethod == PSUVIM_None) || (PayloadOffset == 0))
		{
			return;
		}

		FLOAT baseU = 1.0f;
		FLOAT baseV = 1.0f;
		if (bMeshEmitter == TRUE)
		{
			baseU /= LODLevel->RequiredModule->SubImages_Horizontal;
			baseV /= LODLevel->RequiredModule->SubImages_Vertical;
		}

		FLOAT fInterp;
		INT iImageIndex;
		INT iImageH;
		INT iImageV;

		SPAWN_INIT;
		{
			INT	TempOffset	= CurrentOffset;
			CurrentOffset	= PayloadOffset;
			PARTICLE_ELEMENT(FFullSubUVPayload, SubUVPayload);
			CurrentOffset	= TempOffset;

			UBOOL bUpdateImage = DetermineImageIndex(Owner, CurrentOffset, &Particle, eMethod, SubUVPayload, iImageIndex, fInterp, SpawnTime);
			if (bUpdateImage)
			{
				iImageH = iImageIndex % LODLevel->RequiredModule->SubImages_Horizontal;
				iImageV = iImageIndex / LODLevel->RequiredModule->SubImages_Horizontal;

				// Update the payload
				SubUVPayload.ImageHVInterp_UVOffset.X	= baseU * iImageH;
				SubUVPayload.ImageHVInterp_UVOffset.Y	= baseV * iImageV;
			}
		}
	}
}

void UParticleModuleSubUV::Update(FParticleEmitterInstance* Owner, INT Offset, FLOAT DeltaTime)
{
	check(Owner->SpriteTemplate);

	UParticleLODLevel* LODLevel	= Owner->SpriteTemplate->GetCurrentLODLevel(Owner);
	// Grab the interpolation method...
	EParticleSubUVInterpMethod eMethod = 
		(EParticleSubUVInterpMethod)(LODLevel->RequiredModule->InterpolationMethod);
	if ((eMethod == PSUVIM_None) || (Owner->SubUVDataOffset == 0))
	{
		return;
	}

	// Quick-out in case of Random that only uses a single image for the whole lifetime...
	if ((eMethod == PSUVIM_Random) || (eMethod == PSUVIM_Random_Blend))
	{
		if (LODLevel->RequiredModule->RandomImageChanges == 0)
		{
			// Never change the random image...
			return;
		}
	}

	UParticleModuleTypeDataBase* TypeDataBase = Cast<UParticleModuleTypeDataBase>(LODLevel->TypeDataModule);
	UBOOL bUpdate = (TypeDataBase == NULL) ? TRUE : TypeDataBase->SupportsSubUV();
	UBOOL bMeshEmitter = (TypeDataBase == NULL) ? FALSE : TypeDataBase->IsAMeshEmitter();
	if (bUpdate == TRUE)
	{
		UParticleLODLevel* HighestLODLevel = Owner->SpriteTemplate->GetLODLevel(0);
		check(HighestLODLevel);
		// This is NOT directUV!
		LODLevel->RequiredModule->bDirectUV = false;

		INT	PayloadOffset	= Owner->SubUVDataOffset;
		INT iTotalSubImages = LODLevel->RequiredModule->SubImages_Horizontal * LODLevel->RequiredModule->SubImages_Vertical;
		EParticleSubUVInterpMethod eMethod = (EParticleSubUVInterpMethod)(LODLevel->RequiredModule->InterpolationMethod);
		if ((eMethod == PSUVIM_None) || (PayloadOffset == 0))
		{
			return;
		}

		FLOAT baseU = 1.0f;
		FLOAT baseV = 1.0f;
		if (bMeshEmitter == TRUE)
		{
			baseU /= LODLevel->RequiredModule->SubImages_Horizontal;
			baseV /= LODLevel->RequiredModule->SubImages_Vertical;
		}

		FLOAT fInterp;
		INT iImageIndex;
		INT iImageH;
		INT iImageV;
		INT iImage2H;
		INT iImage2V	= 0;

		BEGIN_UPDATE_LOOP;
		if (Particle.RelativeTime > 1.0f)
		{
			CONTINUE_UPDATE_LOOP;
		}

		INT	TempOffset	= CurrentOffset;
		CurrentOffset	= PayloadOffset;
		PARTICLE_ELEMENT(FFullSubUVPayload, SubUVPayload);
		CurrentOffset	= TempOffset;

		UBOOL bUpdateImage = DetermineImageIndex(Owner, CurrentOffset, &Particle, eMethod, SubUVPayload, iImageIndex, fInterp, DeltaTime);
		iImageH = iImageIndex % LODLevel->RequiredModule->SubImages_Horizontal;
		iImageV = iImageIndex / LODLevel->RequiredModule->SubImages_Horizontal;
		if (bUpdateImage)
		{
			if (iImageH == (LODLevel->RequiredModule->SubImages_Horizontal - 1))
			{
				iImage2H = 0;
				if (iImageV == (LODLevel->RequiredModule->SubImages_Vertical - 1))
				{
					iImage2V = 0;
				}
				else
				{
					iImage2V = iImageV + 1;
				}
			}
			else
			{
				iImage2H = iImageH + 1;
				iImage2V = iImageV;
			}
		}
		else
		{
			iImage2H = iImageH;
			iImage2V = iImageV;
		}

		// Update the payload
		SubUVPayload.ImageHVInterp_UVOffset.Z = fInterp;
		SubUVPayload.ImageHVInterp_UVOffset.X = baseU * (FLOAT)iImageH;
		SubUVPayload.ImageHVInterp_UVOffset.Y = baseV * (FLOAT)iImageV;
		SubUVPayload.Image2HV_UV2Offset.X = baseU * (FLOAT)iImage2H;
		SubUVPayload.Image2HV_UV2Offset.Y = baseV * (FLOAT)iImage2V;

		END_UPDATE_LOOP;
	}
}

/**
 *	Determine the current image index to use...
 *
 *	@param	Owner					The emitter instance being updated.
 *	@param	Offset					The offset to the particle payload for this module.
 *	@param	Particle				The particle that the image index is being determined for.
 *	@param	eMethod					The EParticleSubUVInterpMethod method used to update the subUV.
 *	@param	SubUVPayload			The FFullSubUVPayload for this particle.
 *	@param	ImageIndex		[out]	The image index to use for the particle.
 *	@param	Interp			[out]	The current interpolation value (for blending 2 sub-images).
 *	@param	DeltaTime				The time slice for this update.
 *
 *	@return	UBOOL					TRUE if the image should be updated (index changed), FALSE if not.
 */
UBOOL UParticleModuleSubUV::DetermineImageIndex(FParticleEmitterInstance* Owner, INT Offset, FBaseParticle* Particle, 
	EParticleSubUVInterpMethod eMethod, FFullSubUVPayload& SubUVPayload, 
	INT& ImageIndex, FLOAT& Interp, FLOAT DeltaTime)
{
	UBOOL	bUpdateImage	= TRUE;

	UParticleLODLevel* LODLevel	= Owner->SpriteTemplate->GetCurrentLODLevel(Owner);
	check(LODLevel);
	
	INT TotalSubImages	= LODLevel->RequiredModule->SubImages_Horizontal * LODLevel->RequiredModule->SubImages_Vertical;

	ImageIndex	= appTrunc(SubUVPayload.ImageHVInterp_UVOffset.X + SubUVPayload.ImageHVInterp_UVOffset.Y * LODLevel->RequiredModule->SubImages_Horizontal);

	if ((eMethod == PSUVIM_Linear) || (eMethod == PSUVIM_Linear_Blend))
	{
		if (bUseRealTime == FALSE)
		{
			Interp = SubImageIndex.GetValue(Particle->RelativeTime, Owner->Component);
		}
		else
		{
			if ((GWorld != NULL) && (GWorld->GetWorldInfo() != NULL))
			{
				Interp = SubImageIndex.GetValue(Particle->RelativeTime / GWorld->GetWorldInfo()->TimeDilation, Owner->Component);
			}
			else
			{
				Interp = SubImageIndex.GetValue(Particle->RelativeTime, Owner->Component);
			}
		}
		// Assuming a 0..<# sub images> range here...
		ImageIndex = appTrunc(Interp);
		ImageIndex = Clamp(ImageIndex, 0, TotalSubImages - 1);

		if (Interp > (FLOAT)ImageIndex)
		{
			Interp = Interp - (FLOAT)ImageIndex;
		}
		else
		{
			Interp = (FLOAT)ImageIndex - Interp;
		}

		if (eMethod == PSUVIM_Linear)
		{
			Interp = 0.0f;
		}
	}
	else
	if ((eMethod == PSUVIM_Random) || (eMethod == PSUVIM_Random_Blend))
	{
		if ((LODLevel->RequiredModule->RandomImageTime == 0.0f) ||
			((Particle->RelativeTime - SubUVPayload.RandomImageTime) > LODLevel->RequiredModule->RandomImageTime) ||
			(SubUVPayload.RandomImageTime == 0.0f))
		{
			Interp = appSRand();
			ImageIndex = appTrunc(Interp * TotalSubImages);

			SubUVPayload.RandomImageTime	= Particle->RelativeTime;
		}
		else
		{
			bUpdateImage	= FALSE;
		}
		if (eMethod == PSUVIM_Random)
		{
			Interp = 0.0f;
		}
	}
	else
	{
		Interp		= 0.0f;
		ImageIndex	= 0;
	}

	return bUpdateImage;
}

/**
 *	Called when the module is created, this function allows for setting values that make
 *	sense for the type of emitter they are being used in.
 *
 *	@param	Owner			The UParticleEmitter that the module is being added to.
 */
void UParticleModuleSubUV::SetToSensibleDefaults(UParticleEmitter* Owner)
{
	SubImageIndex.Distribution = Cast<UDistributionFloatConstantCurve>(StaticConstructObject(UDistributionFloatConstantCurve::StaticClass(), this));
	UDistributionFloatConstantCurve* SubImageIndexDist = Cast<UDistributionFloatConstantCurve>(SubImageIndex.Distribution);
	if (SubImageIndexDist)
	{
		// Add two points, one at time 0.0f and one at 1.0f
		for (INT Key = 0; Key < 2; Key++)
		{
			INT	KeyIndex = SubImageIndexDist->CreateNewKey(Key * 1.0f);
			SubImageIndexDist->SetKeyOut(0, KeyIndex, 0.0f);
		}
		SubImageIndexDist->bIsDirty = TRUE;
	}
}

/*-----------------------------------------------------------------------------
	UParticleModuleSubUVMovie implementation.
-----------------------------------------------------------------------------*/
IMPLEMENT_CLASS(UParticleModuleSubUVMovie);

/**
 *	Helper structure for the particle payload of the SubUVMovie module.
 */
struct FSubUVMovieParticlePayload
{
	/** The time the particle has been alive, in realtime (seconds) */
	FLOAT	Time;
	INT		CurrImage;
};


void UParticleModuleSubUVMovie::Spawn(FParticleEmitterInstance* Owner, INT Offset, FLOAT SpawnTime)
{
	check(Owner->SpriteTemplate);

	UParticleLODLevel* LODLevel	= Owner->SpriteTemplate->GetCurrentLODLevel(Owner);
	check(LODLevel);
	// Grab the interpolation method...
	EParticleSubUVInterpMethod eMethod = (EParticleSubUVInterpMethod)(LODLevel->RequiredModule->InterpolationMethod);
	if ((eMethod == PSUVIM_None) || (Owner->SubUVDataOffset == 0))
	{
		return;
	}

	// Movies only work w/ Linear modes...
	if ((eMethod != PSUVIM_Linear) && (eMethod != PSUVIM_Linear_Blend))
	{
		return UParticleModuleSubUV::Spawn(Owner, Offset, SpawnTime);
	}

	UParticleModuleTypeDataBase* TypeDataBase = Cast<UParticleModuleTypeDataBase>(LODLevel->TypeDataModule);
	UBOOL bSpawn = (TypeDataBase == NULL) ? TRUE : TypeDataBase->SupportsSubUV();
	UBOOL bMeshEmitter = (TypeDataBase == NULL) ? FALSE : TypeDataBase->IsAMeshEmitter();
	if (bSpawn == TRUE)
	{
		UParticleLODLevel* HighestLODLevel = Owner->SpriteTemplate->GetLODLevel(0);
		check(HighestLODLevel);

		// This is NOT directUV!
		LODLevel->RequiredModule->bDirectUV = false;

		INT	PayloadOffset	= Owner->SubUVDataOffset;
		INT iTotalSubImages = LODLevel->RequiredModule->SubImages_Horizontal * LODLevel->RequiredModule->SubImages_Vertical;
		if (iTotalSubImages == 0)
		{
			iTotalSubImages = 1;
		}

		FLOAT baseU = 1.0f;
		FLOAT baseV = 1.0f;
		if (bMeshEmitter == TRUE)
		{
			baseU /= LODLevel->RequiredModule->SubImages_Horizontal;
			baseV /= LODLevel->RequiredModule->SubImages_Vertical;
		}

		INT iImageIndex;
		INT iImageH;
		INT iImageV;

		SPAWN_INIT;
		{
			INT	TempOffset	= CurrentOffset;
			CurrentOffset	= PayloadOffset;
			PARTICLE_ELEMENT(FFullSubUVPayload, SubUVPayload);
			CurrentOffset	= TempOffset;

			PARTICLE_ELEMENT(FSubUVMovieParticlePayload, MoviePayload);
			MoviePayload.Time = 0.0f;
			if (StartingFrame > 1)
			{
				// Clamp to the max...
				MoviePayload.CurrImage = Clamp<INT>(StartingFrame, 0, iTotalSubImages-1);
			}
			else if (StartingFrame == 0)
			{
				MoviePayload.CurrImage = appTrunc(appSRand() * (iTotalSubImages-1));
			}
			else
			{
				// Catch-all: Default to the first frame...
				MoviePayload.CurrImage = 0;
			}
			iImageIndex = MoviePayload.CurrImage;

			iImageH = iImageIndex % LODLevel->RequiredModule->SubImages_Horizontal;
			iImageV = iImageIndex / LODLevel->RequiredModule->SubImages_Horizontal;

			// Update the payload
			SubUVPayload.ImageHVInterp_UVOffset.X	= baseU * iImageH;
			SubUVPayload.ImageHVInterp_UVOffset.Y	= baseV * iImageV;
			SubUVPayload.Image2HV_UV2Offset.X		= SubUVPayload.ImageHVInterp_UVOffset.X;
			SubUVPayload.Image2HV_UV2Offset.Y		= SubUVPayload.ImageHVInterp_UVOffset.Y;
		}
	}
}

/**
 *	Returns the number of bytes that the module requires in the particle payload block.
 *
 *	@param	Owner		The FParticleEmitterInstance that 'owns' the particle.
 *
 *	@return	UINT		The number of bytes the module needs per particle.
 */
UINT UParticleModuleSubUVMovie::RequiredBytes(FParticleEmitterInstance* Owner)
{
	return sizeof(FSubUVMovieParticlePayload);
}

/**
 *	Determine the current image index to use...
 *
 *	@param	Owner					The emitter instance being updated.
 *	@param	Offset					The offset to the particle payload for this module.
 *	@param	Particle				The particle that the image index is being determined for.
 *	@param	eMethod					The EParticleSubUVInterpMethod method used to update the subUV.
 *	@param	SubUVPayload			The FFullSubUVPayload for this particle.
 *	@param	ImageIndex		[out]	The image index to use for the particle.
 *	@param	Interp			[out]	The current interpolation value (for blending 2 sub-images).
 *	@param	DeltaTime				The time slice for this update.
 *
 *	@return	UBOOL					TRUE if successful, FALSE if not.
 */
UBOOL UParticleModuleSubUVMovie::DetermineImageIndex(FParticleEmitterInstance* Owner, INT Offset, FBaseParticle* Particle, 
	EParticleSubUVInterpMethod eMethod, FFullSubUVPayload& SubUVPayload, 
	INT& ImageIndex, FLOAT& Interp, FLOAT DeltaTime)
{
	UParticleLODLevel* LODLevel	= Owner->SpriteTemplate->GetCurrentLODLevel(Owner);
	check(LODLevel);
	FSubUVMovieParticlePayload& MoviePayload = *((FSubUVMovieParticlePayload*)((BYTE*)Particle + Offset));
	FLOAT UserSetFrameRate = FrameRate.GetValue(bUseEmitterTime ? Owner->EmitterTime : Particle->RelativeTime, Owner->Component);
	if (bUseRealTime == FALSE)
	{
		MoviePayload.Time += DeltaTime;
	}
	else
	{
		if ((GWorld != NULL) && (GWorld->GetWorldInfo() != NULL))
		{
			MoviePayload.Time += DeltaTime / GWorld->GetWorldInfo()->TimeDilation;
		}
		else
		{
			MoviePayload.Time += DeltaTime;
		}
	}
	
	FLOAT FrameRateValue = 1.0f / UserSetFrameRate;

	INT TotalSubImages	= LODLevel->RequiredModule->SubImages_Horizontal * LODLevel->RequiredModule->SubImages_Vertical;
	ImageIndex	= appTrunc(SubUVPayload.ImageHVInterp_UVOffset.X + SubUVPayload.ImageHVInterp_UVOffset.Y * LODLevel->RequiredModule->SubImages_Horizontal);

	UBOOL bImageChanged = FALSE;
	if (MoviePayload.Time > FrameRateValue)
	{
		MoviePayload.CurrImage++;
		if (MoviePayload.CurrImage == TotalSubImages)
		{
			MoviePayload.CurrImage = 0;
		}
		bImageChanged = TRUE;
 		MoviePayload.Time -= FrameRateValue;
	}
	ImageIndex = MoviePayload.CurrImage;
	if (eMethod == PSUVIM_Linear_Blend)
	{
		Interp = Clamp<FLOAT>(MoviePayload.Time / FrameRateValue, 0.0f, 1.0f);
	}
	else
	{
		Interp = 0.0f;
	}
	return TRUE;
}

/**
 *	Called when the module is created, this function allows for setting values that make
 *	sense for the type of emitter they are being used in.
 *
 *	@param	Owner			The UParticleEmitter that the module is being added to.
 */
void UParticleModuleSubUVMovie::SetToSensibleDefaults(UParticleEmitter* Owner)
{
	UParticleModuleSubUV::SetToSensibleDefaults(Owner);
}

/** Fill an array with each Object property that fulfills the FCurveEdInterface interface. */
void UParticleModuleSubUVMovie::GetCurveObjects(TArray<FParticleCurvePair>& OutCurves)
{
	UParticleModule::GetCurveObjects(OutCurves);

	INT RemoveIdx = -1;
	for (INT CurveIdx = 0; CurveIdx < OutCurves.Num(); CurveIdx++)
	{
		FParticleCurvePair& Curve = OutCurves(CurveIdx);
		if (Curve.CurveName == TEXT("SubImageIndex"))
		{
			RemoveIdx = CurveIdx;
			break;
		}
	}

	if (RemoveIdx != -1)
	{
		OutCurves.Remove(RemoveIdx);
	}
}

/*-----------------------------------------------------------------------------
	UParticleModuleSubUVSelect implementation.
-----------------------------------------------------------------------------*/
IMPLEMENT_CLASS(UParticleModuleSubUVSelect);

void UParticleModuleSubUVSelect::Update(FParticleEmitterInstance* Owner, INT Offset, FLOAT DeltaTime)
{
	check(Owner->SpriteTemplate);

	UParticleLODLevel* LODLevel	= Owner->SpriteTemplate->GetCurrentLODLevel(Owner);
	check(LODLevel);
	// Grab the interpolation method...
	EParticleSubUVInterpMethod eMethod = (EParticleSubUVInterpMethod)(LODLevel->RequiredModule->InterpolationMethod);
	if (eMethod == PSUVIM_None)
	{
		return;
	}

	UParticleModuleTypeDataBase* TypeDataBase = Cast<UParticleModuleTypeDataBase>(LODLevel->TypeDataModule);
	UBOOL bUpdate = (TypeDataBase == NULL) ? TRUE : TypeDataBase->SupportsSubUV();
	UBOOL bMeshEmitter = (TypeDataBase == NULL) ? FALSE : TypeDataBase->IsAMeshEmitter();
	if (bUpdate == TRUE)
	{
		UParticleLODLevel* HighestLODLevel = Owner->SpriteTemplate->GetLODLevel(0);
		check(HighestLODLevel);

		LODLevel->RequiredModule->bDirectUV = false;

		INT	PayloadOffset	= Owner->SubUVDataOffset;
		INT iTotalSubImages = LODLevel->RequiredModule->SubImages_Horizontal * LODLevel->RequiredModule->SubImages_Vertical;

		FLOAT baseU = 1.0f;
		FLOAT baseV = 1.0f;
		if (bMeshEmitter == TRUE)
		{
			baseU /= LODLevel->RequiredModule->SubImages_Horizontal;
			baseV /= LODLevel->RequiredModule->SubImages_Vertical;
		}

		FLOAT	fInterp = 0.0f;
		INT     iImageH;
		INT     iImageV;
		INT     iImage2H;
		INT     iImage2V = 0;

		BEGIN_UPDATE_LOOP;
		{
			if (Particle.RelativeTime > 1.0f)
			{
				CONTINUE_UPDATE_LOOP;
			}

			if ((eMethod == PSUVIM_Linear) || (eMethod == PSUVIM_Linear_Blend))
			{
				FVector vInterp = SubImageSelect.GetValue(Particle.RelativeTime, Owner->Component);
				iImageH = appTrunc(vInterp.X);
				iImageV = appTrunc(vInterp.Y);
			}
			else
			if ((eMethod == PSUVIM_Random) || (eMethod == PSUVIM_Random_Blend))
			{
				iImageH = appTrunc(appSRand() * iTotalSubImages);
				iImageV = appTrunc(appSRand() * iTotalSubImages);
			}
			else
			{
				iImageH = 0;
				iImageV = 0;
			}

			if (iImageH == (LODLevel->RequiredModule->SubImages_Horizontal - 1))
			{
				iImage2H = 0;
				if (iImageV == (LODLevel->RequiredModule->SubImages_Vertical - 1))
				{
					iImage2V = 0;
				}
				else
				{
					iImage2V = iImageV + 1;
				}
			}
			else
			{
				iImage2H = iImageH + 1;
				iImage2V = iImageV;
			}

			// Update the payload
			FFullSubUVPayload* SubUVPayload = (FFullSubUVPayload*)(((BYTE*)&Particle) + PayloadOffset);
			
			SubUVPayload->ImageHVInterp_UVOffset.Z = fInterp;
			SubUVPayload->ImageHVInterp_UVOffset.X = baseU * (FLOAT)iImageH;
			SubUVPayload->ImageHVInterp_UVOffset.Y = baseV * (FLOAT)iImageV;
			SubUVPayload->Image2HV_UV2Offset.X = baseU * (FLOAT)iImage2H;
			SubUVPayload->Image2HV_UV2Offset.Y = baseV * (FLOAT)iImage2V;
		}
		END_UPDATE_LOOP;
	}
}

/*-----------------------------------------------------------------------------
	UParticleModuleSubUVDirect implementation.
-----------------------------------------------------------------------------*/
IMPLEMENT_CLASS(UParticleModuleSubUVDirect);

void UParticleModuleSubUVDirect::Update(FParticleEmitterInstance* Owner, INT Offset, FLOAT DeltaTime)
{
	check(Owner->SpriteTemplate);

	UParticleLODLevel* LODLevel	= Owner->SpriteTemplate->GetCurrentLODLevel(Owner);
	check(LODLevel);
	EParticleSubUVInterpMethod eMethod = 
		(EParticleSubUVInterpMethod)(LODLevel->RequiredModule->InterpolationMethod);
	if (eMethod == PSUVIM_None)
	{
		return;
	}

	if (LODLevel->TypeDataModule)
	{
		// Only do SubUV on MeshEmitters - not trails or beams.
		if (LODLevel->TypeDataModule->IsA(UParticleModuleTypeDataMesh::StaticClass()))
		{
			UpdateMesh(Owner, Offset, DeltaTime);
		}
	}
	else
	{
		UpdateSprite(Owner, Offset, DeltaTime);
	}
}

void UParticleModuleSubUVDirect::UpdateSprite(FParticleEmitterInstance* Owner, INT Offset, FLOAT DeltaTime)
{
	FParticleSpriteSubUVEmitterInstance* Instance = CastEmitterInstanceChecked<FParticleSpriteSubUVEmitterInstance>(Owner);
	UParticleLODLevel* LODLevel	= Owner->SpriteTemplate->GetCurrentLODLevel(Owner);
	check(LODLevel);
	UParticleLODLevel* HighestLODLevel = Owner->SpriteTemplate->GetLODLevel(0);
	check(HighestLODLevel);

	LODLevel->RequiredModule->bDirectUV = true;

	INT	PayloadOffset	= Owner->SubUVDataOffset;
	INT iTotalSubImages = LODLevel->RequiredModule->SubImages_Horizontal * LODLevel->RequiredModule->SubImages_Vertical;
	EParticleSubUVInterpMethod eMethod = 
		(EParticleSubUVInterpMethod)(LODLevel->RequiredModule->InterpolationMethod);
	if ((eMethod == PSUVIM_None) || (PayloadOffset == 0))
	{
		return;
	}

	BEGIN_UPDATE_LOOP;
	{
		if (Particle.RelativeTime > 1.0f)
		{
			CONTINUE_UPDATE_LOOP;
		}

		FVector vPosition = SubUVPosition.GetValue(Particle.RelativeTime, Owner->Component);
		FVector vSize = SubUVSize.GetValue(Particle.RelativeTime, Owner->Component);

		// Update the payload
		FFullSubUVPayload* SubUVPayload = (FFullSubUVPayload*)(((BYTE*)&Particle) + PayloadOffset);
		
		SubUVPayload->ImageHVInterp_UVOffset.Z = 0.0f;
		SubUVPayload->ImageHVInterp_UVOffset.X = vPosition.X;
		SubUVPayload->ImageHVInterp_UVOffset.Y = vPosition.Y;
		SubUVPayload->Image2HV_UV2Offset.X = vSize.X;
		SubUVPayload->Image2HV_UV2Offset.Y = vSize.Y;
	}
	END_UPDATE_LOOP;
}

void UParticleModuleSubUVDirect::UpdateMesh(FParticleEmitterInstance* Owner, INT Offset, FLOAT DeltaTime)
{
	UParticleLODLevel* LODLevel	= Owner->SpriteTemplate->GetCurrentLODLevel(Owner);
	check(LODLevel);
	UParticleLODLevel* HighestLODLevel = Owner->SpriteTemplate->GetLODLevel(0);
	check(HighestLODLevel);

	LODLevel->RequiredModule->bDirectUV = true;

	INT	PayloadOffset	= Owner->SubUVDataOffset;
	INT iTotalSubImages = LODLevel->RequiredModule->SubImages_Horizontal * LODLevel->RequiredModule->SubImages_Vertical;
	EParticleSubUVInterpMethod eMethod = 
		(EParticleSubUVInterpMethod)(LODLevel->RequiredModule->InterpolationMethod);
	if ((eMethod == PSUVIM_None) || (PayloadOffset == 0))
	{
		return;
	}

	FLOAT baseU = (1.0f / LODLevel->RequiredModule->SubImages_Horizontal);
	FLOAT baseV = (1.0f / LODLevel->RequiredModule->SubImages_Vertical);

	BEGIN_UPDATE_LOOP;
	{
		if (Particle.RelativeTime > 1.0f)
		{
			CONTINUE_UPDATE_LOOP;
		}

		FVector vPosition = SubUVPosition.GetValue(Particle.RelativeTime, Owner->Component);
		FVector vSize = SubUVSize.GetValue(Particle.RelativeTime, Owner->Component);

		// Update the payload
		FFullSubUVPayload* PayloadData = (FFullSubUVPayload*)(((BYTE*)&Particle) + PayloadOffset);

		PayloadData->ImageHVInterp_UVOffset.X	= baseU * vPosition.X;
		PayloadData->ImageHVInterp_UVOffset.Y	= baseV * vPosition.Y;
		//@todo. How to pass in the size?????
		// There is no simple way to do this without custom shader code!
	}
	END_UPDATE_LOOP;
}

#endif

#if !UE3_RETAIL_TD
/*-----------------------------------------------------------------------------
	UParticleModuleTypeDataTrail implementation.
-----------------------------------------------------------------------------*/
IMPLEMENT_CLASS(UParticleModuleTypeDataTrail);

FParticleEmitterInstance* UParticleModuleTypeDataTrail::CreateInstance(UParticleEmitter* InEmitterParent, UParticleSystemComponent* InComponent)
{
	SetToSensibleDefaults(InEmitterParent);
	FParticleEmitterInstance* Instance = new FParticleTrailEmitterInstance();
	check(Instance);

	Instance->InitParameters(InEmitterParent, InComponent);

	return Instance;
}

void UParticleModuleTypeDataTrail::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
}

/*-----------------------------------------------------------------------------
	UParticleModuleTypeDataBeam implementation.
-----------------------------------------------------------------------------*/
IMPLEMENT_CLASS(UParticleModuleTypeDataBeam);

void UParticleModuleTypeDataBeam::Spawn(FParticleEmitterInstance* Owner, INT Offset, FLOAT SpawnTime)
{
	if (EndPointMethod == PEBEPM_Distribution_Constant)
	{
		SPAWN_INIT;
		PARTICLE_ELEMENT(FVector, Tangent);
		Tangent = EndPointDirection.GetValue(Owner->EmitterTime, Owner->Component);
	}
}

FVector UParticleModuleTypeDataBeam::DetermineEndPointPosition(FParticleEmitterInstance* Owner, FLOAT DeltaTime)
{
	FVector	vPosition	= Owner->Component->LocalToWorld.GetOrigin();
	FLOAT	fLoopTime	= Owner->EmitterTime;

	FParticleBeamEmitterInstance* pkBeamInst = CastEmitterInstance<FParticleBeamEmitterInstance>(Owner);
	check(pkBeamInst);
	return vPosition;
}

FVector UParticleModuleTypeDataBeam::DetermineParticlePosition(FParticleEmitterInstance* Owner, FBaseParticle* pkParticle, FLOAT DeltaTime)
{
	FVector	vPosition	= Owner->Component->LocalToWorld.GetOrigin();
	return vPosition;
}

UINT UParticleModuleTypeDataBeam::RequiredBytes(FParticleEmitterInstance* Owner)
{
	return (EndPointMethod == PEBEPM_Distribution_Constant) ? sizeof(FVector) : 0;
}

FParticleEmitterInstance* UParticleModuleTypeDataBeam::CreateInstance(UParticleEmitter* InEmitterParent, UParticleSystemComponent* InComponent)
{
	SetToSensibleDefaults(InEmitterParent);
	FParticleEmitterInstance* Instance = new FParticleBeamEmitterInstance();
	check(Instance);

	Instance->InitParameters(InEmitterParent, InComponent);

	return Instance;
}

void UParticleModuleTypeDataBeam::PreUpdate(FParticleEmitterInstance* Owner, INT Offset, FLOAT DeltaTime)
{
	check(!TEXT("BeamEmitterInstance deprecated"));
}

void UParticleModuleTypeDataBeam::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
}

#endif

#if !UE3_RETAIL_NATIVE_LOOKUP
#include "ParticleModules_Uber.inl"
#endif

/*-----------------------------------------------------------------------------
	UParticleModuleColorScaleOverDensity implementation.
-----------------------------------------------------------------------------*/
IMPLEMENT_CLASS(UParticleModuleColorScaleOverDensity);

void UParticleModuleColorScaleOverDensity::Spawn(FParticleEmitterInstance* Owner, INT Offset, FLOAT SpawnTime)
{
#if WITH_NOVODEX && !NX_DISABLE_FLUIDS
	FParticleSpritePhysXEmitterInstance* EmitInst = CastEmitterInstance<FParticleSpritePhysXEmitterInstance>(Owner);
	if (EmitInst != NULL)
	{
		SPAWN_INIT;
		{
			FLOAT Density = *((FLOAT*)(ParticleBase + EmitInst->DensityPayloadOffset));
			FVector ColorVec = ColorScaleOverDensity.GetValue(Density, Owner->Component);
			FLOAT	fAlpha = AlphaScaleOverDensity.GetValue(Density, Owner->Component);

			Particle.Color.R *= ColorVec.X;
			Particle.Color.G *= ColorVec.Y;
			Particle.Color.B *= ColorVec.Z;
			Particle.Color.A *= fAlpha;
		}
	}
#endif
}

void UParticleModuleColorScaleOverDensity::Update(FParticleEmitterInstance* Owner, INT Offset, FLOAT DeltaTime)
{
#if WITH_NOVODEX && !NX_DISABLE_FLUIDS
	FParticleSpritePhysXEmitterInstance* EmitInst = CastEmitterInstance<FParticleSpritePhysXEmitterInstance>(Owner);
	if (EmitInst != NULL)
	{
		const FRawDistribution* FastColorScaleOverDensity = ColorScaleOverDensity.GetFastRawDistribution();
		const FRawDistribution* FastAlphaScaleOverDensity = AlphaScaleOverDensity.GetFastRawDistribution();
		FVector ColorVec;
		FLOAT	fAlpha;
		FLOAT Density;
		if( FastColorScaleOverDensity && FastAlphaScaleOverDensity )
		{
			BEGIN_UPDATE_LOOP;
			{
				Density = *((FLOAT*)(ParticleBase + EmitInst->DensityPayloadOffset));
				FastColorScaleOverDensity->GetValue3None(Density, &ColorVec.X);
				FastAlphaScaleOverDensity->GetValue1None(Density, &fAlpha);
				Particle.Color.R *= ColorVec.X;
				Particle.Color.G *= ColorVec.Y;
				Particle.Color.B *= ColorVec.Z;
				Particle.Color.A *= fAlpha;
			}
			END_UPDATE_LOOP;
		}
		else
		{
			BEGIN_UPDATE_LOOP;
			{
				Density = *((FLOAT*)(ParticleBase + EmitInst->DensityPayloadOffset));
				ColorVec = ColorScaleOverDensity.GetValue(Density, Owner->Component);
				fAlpha = AlphaScaleOverDensity.GetValue(Density, Owner->Component);
				Particle.Color.R *= ColorVec.X;
				Particle.Color.G *= ColorVec.Y;
				Particle.Color.B *= ColorVec.Z;
				Particle.Color.A *= fAlpha;
			}
			END_UPDATE_LOOP;
		}
	}
#endif
}
void UParticleModuleColorScaleOverDensity::SetToSensibleDefaults(UParticleEmitter* Owner)
{
	ColorScaleOverDensity.Distribution = Cast<UDistributionVectorConstantCurve>(StaticConstructObject(UDistributionVectorConstantCurve::StaticClass(), this));
	UDistributionVectorConstantCurve* ColorScaleOverDensityDist = Cast<UDistributionVectorConstantCurve>(ColorScaleOverDensity.Distribution);
	if (ColorScaleOverDensityDist)
	{
		// Add two points, one at time 0.0f and one at 1.0f
		for (INT Key = 0; Key < 2; Key++)
		{
			INT	KeyIndex = ColorScaleOverDensityDist->CreateNewKey(Key * 1.0f);
			for (INT SubIndex = 0; SubIndex < 3; SubIndex++)
			{
				ColorScaleOverDensityDist->SetKeyOut(SubIndex, KeyIndex, 1.0f);
			}
		}
		ColorScaleOverDensityDist->bIsDirty = TRUE;
	}

	AlphaScaleOverDensity.Distribution = Cast<UDistributionFloatConstantCurve>(StaticConstructObject(UDistributionFloatConstantCurve::StaticClass(), this));
	UDistributionFloatConstantCurve* AlphaScaleOverDensityDist = Cast<UDistributionFloatConstantCurve>(AlphaScaleOverDensity.Distribution);
	if (AlphaScaleOverDensityDist)
	{
		// Add two points, one at time 0.0f and one at 1.0f
		for (INT Key = 0; Key < 2; Key++)
		{
			INT	KeyIndex = AlphaScaleOverDensityDist->CreateNewKey(Key * 1.0f);
			AlphaScaleOverDensityDist->SetKeyOut(0, KeyIndex, 1.0f);
		}
		AlphaScaleOverDensityDist->bIsDirty = TRUE;
	}
}

/*-----------------------------------------------------------------------------
	UParticleModuleLifetime_Seeded implementation.
-----------------------------------------------------------------------------*/
IMPLEMENT_CLASS(UParticleModuleLifetime_Seeded);

/**
 *	Called on a particle when it is spawned.
 *
 *	@param	Owner			The emitter instance that spawned the particle
 *	@param	Offset			The payload data offset for this module
 *	@param	SpawnTime		The spawn time of the particle
 */
void UParticleModuleLifetime_Seeded::Spawn(FParticleEmitterInstance* Owner, INT Offset, FLOAT SpawnTime)
{
	FParticleRandomSeedInstancePayload* Payload = (FParticleRandomSeedInstancePayload*)(Owner->GetModuleInstanceData(this));
	SpawnEx(Owner, Offset, SpawnTime, (Payload != NULL) ? &(Payload->RandomStream) : NULL);
}

/**
 *	Returns the number of bytes the module requires in the emitters 'per-instance' data block.
 *	
 *	@param	Owner		The FParticleEmitterInstance that 'owns' the particle.
 *
 *	@return UINT		The number of bytes the module needs per emitter instance.
 */
UINT UParticleModuleLifetime_Seeded::RequiredBytesPerInstance(FParticleEmitterInstance* Owner)
{
	return RandomSeedInfo.GetInstancePayloadSize();
}

/**
 *	Allows the module to prep its 'per-instance' data block.
 *	
 *	@param	Owner		The FParticleEmitterInstance that 'owns' the particle.
 *	@param	InstData	Pointer to the data block for this module.
 */
UINT UParticleModuleLifetime_Seeded::PrepPerInstanceBlock(FParticleEmitterInstance* Owner, void* InstData)
{
	return PrepRandomSeedInstancePayload(Owner, (FParticleRandomSeedInstancePayload*)InstData, RandomSeedInfo);
}

/** 
 *	Called when an emitter instance is looping...
 *
 *	@param	Owner	The emitter instance that owns this module
 */
void UParticleModuleLifetime_Seeded::EmitterLoopingNotify(FParticleEmitterInstance* Owner)
{
	if (RandomSeedInfo.bResetSeedOnEmitterLooping == TRUE)
	{
		FParticleRandomSeedInstancePayload* Payload = (FParticleRandomSeedInstancePayload*)(Owner->GetModuleInstanceData(this));
		PrepRandomSeedInstancePayload(Owner, Payload, RandomSeedInfo);
	}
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
FLOAT UParticleModuleLifetime_Seeded::GetLifetimeValue(FParticleEmitterInstance* Owner, FLOAT InTime, UObject* Data )
{
	FParticleRandomSeedInstancePayload* Payload = (FParticleRandomSeedInstancePayload*)(Owner->GetModuleInstanceData(this));
	if (Payload != NULL)
	{		
		return Lifetime.GetValue(InTime, Data, &(Payload->RandomStream));
	}
	return UParticleModuleLifetime::GetLifetimeValue(Owner, InTime, Data);
}

/**
*	Retrieve the skeletal mesh component source to use for the current emitter instance.
*
*	@param	Owner						The particle emitter instance that is being setup
*	@param	ActorParameterName			The name of the parameter corresponding to the SkeletalMeshComponent
*
*	@return	USkeletalMeshComponent*		The skeletal mesh component to use as the source
*/
USkeletalMeshComponent* FParticleModuleUtils::GetSkeletalMeshComponentSource(FParticleEmitterInstance* Owner, FName ActorParameterName)
{
	if (Owner == NULL)
	{
		return NULL;
	}

	UParticleSystemComponent* PSysComp = Owner->Component;
	if (PSysComp == NULL)
	{
		return NULL;
	}

	AActor* Actor;
	if (PSysComp->GetActorParameter(ActorParameterName, Actor) == TRUE)
	{
		ASkeletalMeshActor* SkelMeshActor = Cast<ASkeletalMeshActor>(Actor);
		if (SkelMeshActor != NULL)
		{
			return SkelMeshActor->SkeletalMeshComponent;
		}
		else
		{
			APawn* PawnActor = Cast<APawn>(Actor);
			if (PawnActor != NULL)
			{
				return PawnActor->Mesh;
			}
			//@todo. Warn about this...
		}
	}
	return NULL;
}

/**
*	Retrieve the static mesh component source to use for the current emitter instance.
*
*	@param	Owner						The particle emitter instance that is being setup
*	@param	ActorParameterName			The name of the parameter corresponding to the SkeletalMeshComponent
*
*	@return	UStaticMeshComponent*		The skeletal mesh component to use as the source
*/
UStaticMeshComponent* FParticleModuleUtils::GetStaticMeshComponentSource(FParticleEmitterInstance* Owner, FName ActorParameterName)
{
	if (Owner == NULL)
	{
		return NULL;
	}

	UParticleSystemComponent* PSysComp = Owner->Component;
	if (PSysComp == NULL)
	{
		return NULL;
	}

	AActor* Actor;
	if (PSysComp->GetActorParameter(ActorParameterName, Actor) == TRUE)
	{
		AStaticMeshActor* StaticMeshActor = Cast<AStaticMeshActor>(Actor);
		if (StaticMeshActor != NULL)
		{
			return StaticMeshActor->StaticMeshComponent;
		}
	}
	return NULL;
}
