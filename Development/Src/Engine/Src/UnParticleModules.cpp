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

IMPLEMENT_CLASS(UParticleModuleSubUVBase);
IMPLEMENT_CLASS(UParticleModuleUberBase);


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
	UParticleModuleRequired implementation.
-----------------------------------------------------------------------------*/
IMPLEMENT_CLASS(UParticleModuleRequired);

void UParticleModuleRequired::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	if (SubImages_Horizontal < 1)
	{
		SubImages_Horizontal = 1;
	}
	if (SubImages_Vertical < 1)
	{
		SubImages_Vertical = 1;
	}

	UProperty* PropertyThatChanged = PropertyChangedEvent.Property;
	if (PropertyThatChanged)
	{
		if (PropertyThatChanged->GetFName() == FName(TEXT("MaxDrawCount")))
		{
			if (MaxDrawCount >= 0)
			{
				bUseMaxDrawCount = TRUE;
			}
			else
			{
				bUseMaxDrawCount = FALSE;
			}
		}
	}

	NearCullDistance = Max( GNearClippingPlane, NearCullDistance );
	NearFadeDistance = Max( NearCullDistance+1.0f, NearFadeDistance );

	FarFadeDistance = Max( NearFadeDistance+1.0f, FarFadeDistance );
	FarCullDistance = Max( FarFadeDistance+1.0f, FarCullDistance );

	// Refresh UI.
	if( PropertyChangedEvent.Property != NULL )
	{
		FString PropertyName = PropertyChangedEvent.Property->GetName();
		if
			( 
			PropertyName == TEXT("NearCullDistance") ||
			PropertyName == TEXT("NearFadeDistance") ||
			PropertyName == TEXT("FarFadeDistance") ||
			PropertyName == TEXT("FarCullDistance")
			)
		{
			PostEditChange();
		}
	}

	Super::PostEditChangeProperty(PropertyChangedEvent);
}

void UParticleModuleRequired::PostLoad()
{
	Super::PostLoad();

	if (SubImages_Horizontal < 1)
	{
		SubImages_Horizontal = 1;
	}
	if (SubImages_Vertical < 1)
	{
		SubImages_Vertical = 1;
	}

	if (GetLinker() && (GetLinker()->Ver() < VER_NEW_PARTICLE_SORT_MODES))
	{
		if (bRequiresSorting_DEPRECATED == TRUE)
		{
			SortMode = PSORTMODE_ViewProjDepth;
		}
	}	
}

/**
 *	Called when the module is created, this function allows for setting values that make
 *	sense for the type of emitter they are being used in.
 *
 *	@param	Owner			The UParticleEmitter that the module is being added to.
 */
void UParticleModuleRequired::SetToSensibleDefaults(UParticleEmitter* Owner)
{
	Super::SetToSensibleDefaults(Owner);
	bUseLegacyEmitterTime = FALSE;
	bAllowImageFlipping = TRUE;
}

UBOOL UParticleModuleRequired::GenerateLODModuleValues(UParticleModule* SourceModule, FLOAT Percentage, UParticleLODLevel* LODLevel)
{
	// Convert the module values
	UParticleModuleRequired*	RequiredSource	= Cast<UParticleModuleRequired>(SourceModule);
	if (!RequiredSource)
	{
		return FALSE;
	}

	UBOOL bResult	= TRUE;

	Material = RequiredSource->Material;
	ScreenAlignment = RequiredSource->ScreenAlignment;

	//bUseLocalSpace
	//bKillOnDeactivate
	//bKillOnCompleted
	//EmitterDuration
	//EmitterLoops
	//SpawnRate
	//InterpolationMethod
	//SubImages_Horizontal
	//SubImages_Vertical
	//bScaleUV
	//RandomImageTime
	//RandomImageChanges
	//bDirectUV
	//SubUVDataOffset
	//EmitterRenderMode
	//EmitterEditorColor

	return bResult;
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

/*-----------------------------------------------------------------------------
	UParticleModuleTypeDataMesh implementation.
-----------------------------------------------------------------------------*/
IMPLEMENT_CLASS(UParticleModuleTypeDataMesh);

FParticleEmitterInstance* UParticleModuleTypeDataMesh::CreateInstance(UParticleEmitter* InEmitterParent, UParticleSystemComponent* InComponent)
{
	SetToSensibleDefaults(InEmitterParent);
	FParticleEmitterInstance* Instance = new FParticleMeshEmitterInstance();
	check(Instance);

	Instance->InitParameters(InEmitterParent, InComponent);

	return Instance;
}

void UParticleModuleTypeDataMesh::SetToSensibleDefaults(UParticleEmitter* Owner)
{
	if ((Mesh == NULL) && (GIsGame == FALSE))
	{
		Mesh = (UStaticMesh*)UObject::StaticLoadObject(UStaticMesh::StaticClass(),NULL,TEXT("EngineMeshes.ParticleCube"),NULL,LOAD_None,NULL);
	}
}

void UParticleModuleTypeDataMesh::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	UProperty* PropertyThatChanged = PropertyChangedEvent.Property;
	if (PropertyThatChanged)
	{
		if (PropertyThatChanged->GetFName() == FName(TEXT("Mesh")))
		{
			UObject* OuterObj = GetOuter();
			check(OuterObj);
			UParticleLODLevel* LODLevel = Cast<UParticleLODLevel>(OuterObj);
			if (LODLevel)
			{
				// The outer is incorrect - warn the user and handle it
				warnf(NAME_Warning, TEXT("UParticleModuleTypeDataMesh has an incorrect outer... run FixupEmitters on package %s"),
					*(OuterObj->GetOutermost()->GetPathName()));
				OuterObj = LODLevel->GetOuter();
				UParticleEmitter* Emitter = Cast<UParticleEmitter>(OuterObj);
				check(Emitter);
				OuterObj = Emitter->GetOuter();
			}
			UParticleSystem* PartSys = CastChecked<UParticleSystem>(OuterObj);

			PartSys->PostEditChangeProperty(PropertyChangedEvent);
		}
	}
	Super::PostEditChangeProperty(PropertyChangedEvent);
}

void UParticleModuleTypeDataMesh::PostLoad()
{
	Super::PostLoad();
	if (GetLinker() && (GetLinker()->Ver() < VER_MESH_EMITTER_CAMERA_FACING_OPTIONS))
	{
		switch (CameraFacingUpAxisOption_DEPRECATED)
		{
		case CameraFacing_ZUp:
			CameraFacingOption = XAxisFacing_ZUp;
			break;
		case CameraFacing_NegativeZUp:
			CameraFacingOption = XAxisFacing_NegativeZUp;
			break;
		case CameraFacing_YUp:
			CameraFacingOption = XAxisFacing_YUp;
			break;
		case CameraFacing_NegativeYUp:
			CameraFacingOption = XAxisFacing_NegativeYUp;
			break;
		}
	}
}

/**
 *	Called on a particle that is freshly spawned by the emitter.
 *	
 *	@param	Owner		The FParticleEmitterInstance that spawned the particle.
 *	@param	Offset		The modules offset into the data payload of the particle.
 *	@param	SpawnTime	The time of the spawn.
 */
void UParticleModuleTypeDataMesh::Spawn(FParticleEmitterInstance* Owner, INT Offset, FLOAT SpawnTime)
{
	FParticleMeshEmitterInstance* MeshEmitterInstance = CastEmitterInstance<FParticleMeshEmitterInstance>(Owner);
	if (MeshEmitterInstance != NULL)
	{
		FMeshTypeDataInstancePayload* InstanceData = (FMeshTypeDataInstancePayload*)Owner->GetTypeDataModuleInstanceData();
		if (InstanceData != NULL)
		{
			SPAWN_INIT;
			PARTICLE_ELEMENT(FMeshTypeDataPayload, DataPayload);
			// increment instance Id at spawn time so that we have a unique Id for each particle
			DataPayload.ParticleId = InstanceData->ParticleId++;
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
UINT UParticleModuleTypeDataMesh::RequiredBytes(FParticleEmitterInstance* Owner)
{
	return bAllowMotionBlur ? sizeof(FMeshTypeDataPayload) : 0;
}

/**
 *	Returns the number of bytes the module requires in the emitters 'per-instance' data block.
 *	
 *	@param	Owner		The FParticleEmitterInstance that 'owns' the particle.
 *
 *	@return UINT		The number of bytes the module needs per emitter instance.
 */
UINT UParticleModuleTypeDataMesh::RequiredBytesPerInstance(FParticleEmitterInstance* Owner)
{
	UINT Size=0;
	if (bAllowMotionBlur)
	{
		Size += sizeof(FMeshTypeDataInstancePayload);
	}
	return Size;
}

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

/*-----------------------------------------------------------------------------
	UParticleModuleUberBase implementation.
-----------------------------------------------------------------------------*/
/** This function will determine the proper uber-module to utilize.					*/
UParticleModule* UParticleModuleUberBase::DetermineBestUberModule(UParticleEmitter* InputEmitter)
{
	// Check each available uber module to see if it is compatible...
	// Go largest module replacement count to smallest...
	UParticleModuleUberLTISIVCLILIRSSBLIRR* LTISIVCLILIRSSBLIRR = 
		ConstructObject<UParticleModuleUberLTISIVCLILIRSSBLIRR>(
			UParticleModuleUberLTISIVCLILIRSSBLIRR::StaticClass(), 
			InputEmitter->GetOuter());
	if (LTISIVCLILIRSSBLIRR)
	{
		if (LTISIVCLILIRSSBLIRR->IsCompatible(InputEmitter))
		{
			// We've got one...
			return LTISIVCLILIRSSBLIRR;
		}
	}

	UParticleModuleUberLTISIVCLIL* LTISIVCLIL = 
		ConstructObject<UParticleModuleUberLTISIVCLIL>(
			UParticleModuleUberLTISIVCLIL::StaticClass(), 
			InputEmitter->GetOuter());
	if (LTISIVCLIL)
	{
		if (LTISIVCLIL->IsCompatible(InputEmitter))
		{
			// We've got one...
			return LTISIVCLIL;
		}
	}

	UParticleModuleUberLTISIVCL* LTISIVCL = 
		ConstructObject<UParticleModuleUberLTISIVCL>(
			UParticleModuleUberLTISIVCL::StaticClass(), 
			InputEmitter->GetOuter());
	if (LTISIVCL)
	{
		if (LTISIVCL->IsCompatible(InputEmitter))
		{
			// We've got one...
			return LTISIVCL;
		}
	}

	return NULL;
}

/** Used by derived classes to indicate they could be used on the given emitter.	*/
UBOOL UParticleModuleUberBase::IsCompatible(UParticleEmitter* InputEmitter)
{
	return FALSE;
}

/** Copy the contents of the modules to the UberModule								*/
UBOOL UParticleModuleUberBase::ConvertToUberModule(UParticleEmitter* InputEmitter)
{
	return FALSE;
}

/*-----------------------------------------------------------------------------
	UParticleModuleUberLTISIVCL implementation.
-----------------------------------------------------------------------------*/
IMPLEMENT_CLASS(UParticleModuleUberLTISIVCL);

/** Copy the contents of the modules to the UberModule								*/
UBOOL UParticleModuleUberLTISIVCL::ConvertToUberModule(UParticleEmitter* InputEmitter)
{
	return FALSE;
}

/** Spawn - called when spawning particles											*/
#if defined(_PSYS_PASS_PARTICLE_)
void UParticleModuleUberLTISIVCL::Spawn(FParticleEmitterInstance* Owner, FBaseParticle* Particle, 
		const UINT ActiveParticles, const UINT ParticleStride, INT ParticleIndex, 
		INT Offset, FLOAT SpawnTime)
{
	// Lifetime
	FLOAT MaxLifetime = Lifetime.GetValue(Owner->EmitterTime, Owner->Component);
	if(Particle->OneOverMaxLifetime > 0.f)
	{
		// Another module already modified lifetime.
		Particle->OneOverMaxLifetime = 1.f / (MaxLifetime + 1.f / Particle->OneOverMaxLifetime);
	}
	else
	{
		// First module to modify lifetime.
		Particle->OneOverMaxLifetime = MaxLifetime > 0.f ? 1.f / MaxLifetime : 0.f;
	}
	Particle->RelativeTime = SpawnTime * Particle->OneOverMaxLifetime;

	// Size
	FVector Size		 = StartSize.GetValue(Owner->EmitterTime, Owner->Component);
	Particle->Size		+= Size;
	Particle->BaseSize	+= Size;

	// Velocity
	FVector FromOrigin;
	FVector Vel = StartVelocity.GetValue(Owner->EmitterTime, Owner->Component);
	UParticleLODLevel* LODLevel = Owner->SpriteTemplate->GetCurrentLODLevel(Owner);
	check(LODLevel);
	if (LODLevel->RequiredModule->bUseLocalSpace)
	{
		FromOrigin = Particle->Location.SafeNormal();
	}
	else
	{
		FromOrigin = (Particle->Location - Owner->Location).SafeNormal();
		Vel = Owner->Component->LocalToWorld.TransformNormal(Vel);
	}

	Vel += FromOrigin * StartVelocityRadial.GetValue(Owner->EmitterTime, Owner->Component);
	Particle->Velocity		+= Vel;
	Particle->BaseVelocity	+= Vel;

	// ColorOverLife
	FVector ColorVec	= ColorOverLife.GetValue(Particle->RelativeTime, Owner->Component);
	FLOAT	fAlpha		= AlphaOverLife.GetValue(Particle->RelativeTime, Owner->Component);
	Particle_SetColorFromVector(ColorVec, fAlpha, Particle->Color);
}
#else	//#if defined(_PSYS_PASS_PARTICLE_)
void UParticleModuleUberLTISIVCL::Spawn(FParticleEmitterInstance* Owner, INT Offset, FLOAT SpawnTime)
{
	SPAWN_INIT;

	// Lifetime
	FLOAT MaxLifetime = Lifetime.GetValue(Owner->EmitterTime, Owner->Component);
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

	// Size
	FVector Size		 = StartSize.GetValue(Owner->EmitterTime, Owner->Component);
	Particle.Size		+= Size;
	Particle.BaseSize	+= Size;

	// Velocity
	FVector FromOrigin;
	FVector Vel = StartVelocity.GetValue(Owner->EmitterTime, Owner->Component);
	UParticleLODLevel* LODLevel = Owner->SpriteTemplate->GetLODLevel(0);
	check(LODLevel);
	if (LODLevel->RequiredModule->bUseLocalSpace)
	{
		FromOrigin = Particle.Location.SafeNormal();
	}
	else
	{
		FromOrigin = (Particle.Location - Owner->Location).SafeNormal();
		Vel = Owner->Component->LocalToWorld.TransformNormal(Vel);
	}

	Vel += FromOrigin * StartVelocityRadial.GetValue(Owner->EmitterTime, Owner->Component);
	Particle.Velocity		+= Vel;
	Particle.BaseVelocity	+= Vel;

	// ColorOverLife
	FVector ColorVec	= ColorOverLife.GetValue(Particle.RelativeTime, Owner->Component);
	FLOAT	fAlpha		= AlphaOverLife.GetValue(Particle.RelativeTime, Owner->Component);
	Particle_SetColorFromVector(ColorVec, fAlpha, Particle.Color);
}
#endif	//#if defined(_PSYS_PASS_PARTICLE_)

/** Update - called when updating particles											*/
void UParticleModuleUberLTISIVCL::Update(FParticleEmitterInstance* Owner, INT Offset, FLOAT DeltaTime)
{
	BEGIN_UPDATE_LOOP;
	{
		// Lifetime
		//@todo. Remove this commented out code, and in turn, the Update function 
		// of the Lifetime module?
		// Updating of relative time is a common occurance in any emitter, so that 
		// was moved up to the base emitter class. In the Tick function, when 
		// resetting the velocity and size, the following also occurs:
		//     Particle.RelativeTime += Particle.OneOverMaxLifetime * DeltaTime;
		// The killing of particles was moved to a virtual function, KillParticles, 
		// in the UParticleEmitterInstance class. This allows for custom emitters, 
		// such as the MeshEmitter, to properly 'kill' a particle - in that case, 
		// removing the mesh from the scene.

		// Size
		// No Update operation required

		// Velocity
		// No Update operation required

		// ColorOverLife
		FVector ColorVec	= ColorOverLife.GetValue(Particle.RelativeTime, Owner->Component);
		FLOAT	fAlpha		= AlphaOverLife.GetValue(Particle.RelativeTime, Owner->Component);
		Particle_SetColorFromVector(ColorVec, fAlpha, Particle.Color);
	}
	END_UPDATE_LOOP;
}

/*-----------------------------------------------------------------------------
	UParticleModuleUberLTISIVCLIL implementation.
-----------------------------------------------------------------------------*/
IMPLEMENT_CLASS(UParticleModuleUberLTISIVCLIL);

/** Copy the contents of the modules to the UberModule								*/
UBOOL UParticleModuleUberLTISIVCLIL::ConvertToUberModule(UParticleEmitter* InputEmitter)
{
	return FALSE;
}

/** Spawn - called when spawning particles											*/
#if defined(_PSYS_PASS_PARTICLE_)
void UParticleModuleUberLTISIVCLIL::Spawn(FParticleEmitterInstance* Owner, FBaseParticle* Particle, 
		const UINT ActiveParticles, const UINT ParticleStride, INT ParticleIndex, 
		INT Offset, FLOAT SpawnTime)
{
	// Lifetime
	FLOAT MaxLifetime = Lifetime.GetValue(Owner->EmitterTime, Owner->Component);
	if(Particle->OneOverMaxLifetime > 0.f)
	{
		// Another module already modified lifetime.
		Particle->OneOverMaxLifetime = 1.f / (MaxLifetime + 1.f / Particle->OneOverMaxLifetime);
	}
	else
	{
		// First module to modify lifetime.
		Particle->OneOverMaxLifetime = MaxLifetime > 0.f ? 1.f / MaxLifetime : 0.f;
	}
	Particle->RelativeTime = SpawnTime * Particle->OneOverMaxLifetime;

	// Location
	UParticleLODLevel* LODLevel = Owner->SpriteTemplate->GetLODLevel(0);
	check(LODLevel);
	if (LODLevel->RequiredModule->bUseLocalSpace)
	{
		Particle->Location += StartLocation.GetValue(Owner->EmitterTime, Owner->Component);
	}
	else
	{
		FVector StartLoc = StartLocation.GetValue(Owner->EmitterTime, Owner->Component);
		StartLoc = Owner->Component->LocalToWorld.TransformNormal(StartLoc);
		Particle->Location += StartLoc;
	}

	// Size
	FVector Size		 = StartSize.GetValue(Owner->EmitterTime, Owner->Component);
	Particle->Size		+= Size;
	Particle->BaseSize	+= Size;

	// Velocity
	FVector FromOrigin;
	FVector Vel = StartVelocity.GetValue(Owner->EmitterTime, Owner->Component);
	UParticleLODLevel* LODLevel = Owner->SpriteTemplate->GetLODLevel(0);
	check(LODLevel);
	if (LODLevel->RequiredModule->bUseLocalSpace)
	{
		FromOrigin = Particle->Location.SafeNormal();
	}
	else
	{
		FromOrigin = (Particle->Location - Owner->Location).SafeNormal();
		Vel = Owner->Component->LocalToWorld.TransformNormal(Vel);
	}

	Vel += FromOrigin * StartVelocityRadial.GetValue(Owner->EmitterTime, Owner->Component);
	Particle->Velocity		+= Vel;
	Particle->BaseVelocity	+= Vel;

	// ColorOverLife
	FVector ColorVec	= ColorOverLife.GetValue(Particle->RelativeTime, Owner->Component);
	FLOAT	fAlpha		= AlphaOverLife.GetValue(Particle->RelativeTime, Owner->Component);
	Particle_SetColorFromVector(ColorVec, fAlpha, Particle->Color);
}
#else	//#if defined(_PSYS_PASS_PARTICLE_)
void UParticleModuleUberLTISIVCLIL::Spawn(FParticleEmitterInstance* Owner, INT Offset, FLOAT SpawnTime)
{
	SPAWN_INIT;

	// Lifetime
	FLOAT MaxLifetime = Lifetime.GetValue(Owner->EmitterTime, Owner->Component);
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

	// Location
	UParticleLODLevel* LODLevel = Owner->SpriteTemplate->GetLODLevel(0);
	check(LODLevel);
	if (LODLevel->RequiredModule->bUseLocalSpace)
	{
		Particle.Location += StartLocation.GetValue(Owner->EmitterTime, Owner->Component);
	}
	else
	{
		FVector StartLoc = StartLocation.GetValue(Owner->EmitterTime, Owner->Component);
		StartLoc = Owner->Component->LocalToWorld.TransformNormal(StartLoc);
		Particle.Location += StartLoc;
	}

	// Size
	FVector Size		 = StartSize.GetValue(Owner->EmitterTime, Owner->Component);
	Particle.Size		+= Size;
	Particle.BaseSize	+= Size;

	// Velocity
	FVector FromOrigin;
	FVector Vel = StartVelocity.GetValue(Owner->EmitterTime, Owner->Component);
	if (LODLevel->RequiredModule->bUseLocalSpace)
	{
		FromOrigin = Particle.Location.SafeNormal();
	}
	else
	{
		FromOrigin = (Particle.Location - Owner->Location).SafeNormal();
		Vel = Owner->Component->LocalToWorld.TransformNormal(Vel);
	}

	Vel += FromOrigin * StartVelocityRadial.GetValue(Owner->EmitterTime, Owner->Component);
	Particle.Velocity		+= Vel;
	Particle.BaseVelocity	+= Vel;

	// ColorOverLife
	FVector ColorVec	= ColorOverLife.GetValue(Particle.RelativeTime, Owner->Component);
	FLOAT	fAlpha		= AlphaOverLife.GetValue(Particle.RelativeTime, Owner->Component);
	Particle_SetColorFromVector(ColorVec, fAlpha, Particle.Color);
}
#endif	//#if defined(_PSYS_PASS_PARTICLE_)

/** Update - called when updating particles											*/
void UParticleModuleUberLTISIVCLIL::Update(FParticleEmitterInstance* Owner, INT Offset, FLOAT DeltaTime)
{
	BEGIN_UPDATE_LOOP;
	{
		// Lifetime
		//@todo. Remove this commented out code, and in turn, the Update function 
		// of the Lifetime module?
		// Updating of relative time is a common occurance in any emitter, so that 
		// was moved up to the base emitter class. In the Tick function, when 
		// resetting the velocity and size, the following also occurs:
		//     Particle.RelativeTime += Particle.OneOverMaxLifetime * DeltaTime;
		// The killing of particles was moved to a virtual function, KillParticles, 
		// in the UParticleEmitterInstance class. This allows for custom emitters, 
		// such as the MeshEmitter, to properly 'kill' a particle - in that case, 
		// removing the mesh from the scene.

		// Location
		// No Update operation required

		// Size
		// No Update operation required

		// Velocity
		// No Update operation required

		// ColorOverLife
		FVector ColorVec	= ColorOverLife.GetValue(Particle.RelativeTime, Owner->Component);
		FLOAT	fAlpha		= AlphaOverLife.GetValue(Particle.RelativeTime, Owner->Component);
		Particle_SetColorFromVector(ColorVec, fAlpha, Particle.Color);
	}
	END_UPDATE_LOOP;
}

/*-----------------------------------------------------------------------------
	UParticleModuleUberLTISIVCLILIRSSBLIRR implementation.
-----------------------------------------------------------------------------*/
IMPLEMENT_CLASS(UParticleModuleUberLTISIVCLILIRSSBLIRR);

/** Copy the contents of the modules to the UberModule								*/
UBOOL UParticleModuleUberLTISIVCLILIRSSBLIRR::ConvertToUberModule(UParticleEmitter* InputEmitter)
{
	return FALSE;
}

/** Spawn - called when spawning particles											*/
#if defined(_PSYS_PASS_PARTICLE_)
void UParticleModuleUberLTISIVCLILIRSSBLIRR::Spawn(FParticleEmitterInstance* Owner, FBaseParticle* Particle, 
		const UINT ActiveParticles, const UINT ParticleStride, INT ParticleIndex, 
		INT Offset, FLOAT SpawnTime)
{
	// Lifetime
	FLOAT MaxLifetime = Lifetime.GetValue(Owner->EmitterTime, Owner->Component);
	if(Particle->OneOverMaxLifetime > 0.f)
	{
		// Another module already modified lifetime.
		Particle->OneOverMaxLifetime = 1.f / (MaxLifetime + 1.f / Particle->OneOverMaxLifetime);
	}
	else
	{
		// First module to modify lifetime.
		Particle->OneOverMaxLifetime = MaxLifetime > 0.f ? 1.f / MaxLifetime : 0.f;
	}
	Particle->RelativeTime = SpawnTime * Particle->OneOverMaxLifetime;

	UParticleLODLevel* LODLevel = Owner->SpriteTemplate->GetLODLevel(0);
	check(LODLevel);

	// Location
	if (LODLevel->RequiredModule->bUseLocalSpace)
	{
		Particle->Location += StartLocation.GetValue(Owner->EmitterTime, Owner->Component);
	}
	else
	{
		FVector StartLoc = StartLocation.GetValue(Owner->EmitterTime, Owner->Component);
		StartLoc = Owner->Component->LocalToWorld.TransformNormal(StartLoc);
		Particle->Location += StartLoc;
	}

	// Size
	FVector Size		 = StartSize.GetValue(Owner->EmitterTime, Owner->Component);
	Particle->Size		+= Size;
	Particle->BaseSize	+= Size;

	// Velocity
	FVector FromOrigin;
	FVector Vel = StartVelocity.GetValue(Owner->EmitterTime, Owner->Component);
	if (LODLevel->RequiredModule->bUseLocalSpace)
	{
		FromOrigin = Particle->Location.SafeNormal();
	}
	else
	{
		FromOrigin = (Particle->Location - Owner->Location).SafeNormal();
		Vel = Owner->Component->LocalToWorld.TransformNormal(Vel);
	}

	Vel += FromOrigin * StartVelocityRadial.GetValue(Owner->EmitterTime, Owner->Component);
	Particle->Velocity		+= Vel;
	Particle->BaseVelocity	+= Vel;

	// ColorOverLife
	FVector ColorVec	= ColorOverLife.GetValue(Particle->RelativeTime, Owner->Component);
	FLOAT	fAlpha		= AlphaOverLife.GetValue(Particle->RelativeTime, Owner->Component);
	Particle_SetColorFromVector(ColorVec, fAlpha, Particle->Color);

	// Rotation
	Particle->Rotation += (PI/180.f) * 360.0f * StartRotation.GetValue(Owner->EmitterTime, Owner->Component);

	// SizeMultipleByLife
	FVector SizeScale = LifeMultiplier.GetValue(Particle->RelativeTime, Owner->Component);
	if (MultiplyX)
	{
		Particle->Size.X *= SizeScale.X;
	}
	if (MultiplyY)
	{
		Particle->Size.Y *= SizeScale.Y;
	}
	if (MultiplyZ)
	{
		Particle->Size.Z *= SizeScale.Z;
	}

	// RotationRate
	FLOAT StartRotRate = (PI/180.f) * 360.0f * StartRotationRate.GetValue(Owner->EmitterTime, Owner->Component);
	Particle->RotationRate += StartRotRate;
	Particle->BaseRotationRate += StartRotRate;
}
#else	//#if defined(_PSYS_PASS_PARTICLE_)
void UParticleModuleUberLTISIVCLILIRSSBLIRR::Spawn(FParticleEmitterInstance* Owner, INT Offset, FLOAT SpawnTime)
{
	SPAWN_INIT;

	// Lifetime
	FLOAT MaxLifetime = Lifetime.GetValue(Owner->EmitterTime, Owner->Component);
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

	UParticleLODLevel* LODLevel = Owner->SpriteTemplate->GetLODLevel(0);
	check(LODLevel);

	// Location
	if (LODLevel->RequiredModule->bUseLocalSpace)
	{
		Particle.Location += StartLocation.GetValue(Owner->EmitterTime, Owner->Component);
	}
	else
	{
		FVector StartLoc = StartLocation.GetValue(Owner->EmitterTime, Owner->Component);
		StartLoc = Owner->Component->LocalToWorld.TransformNormal(StartLoc);
		Particle.Location += StartLoc;
	}

	// Size
	FVector Size		 = StartSize.GetValue(Owner->EmitterTime, Owner->Component);
	Particle.Size		+= Size;
	Particle.BaseSize	+= Size;

	// Velocity
	FVector FromOrigin;
	FVector Vel = StartVelocity.GetValue(Owner->EmitterTime, Owner->Component);
	if (LODLevel->RequiredModule->bUseLocalSpace)
	{
		FromOrigin = Particle.Location.SafeNormal();
	}
	else
	{
		FromOrigin = (Particle.Location - Owner->Location).SafeNormal();
		Vel = Owner->Component->LocalToWorld.TransformNormal(Vel);
	}

	Vel += FromOrigin * StartVelocityRadial.GetValue(Owner->EmitterTime, Owner->Component);
	Particle.Velocity		+= Vel;
	Particle.BaseVelocity	+= Vel;

	// ColorOverLife
	FVector ColorVec	= ColorOverLife.GetValue(Particle.RelativeTime, Owner->Component);
	FLOAT	fAlpha		= AlphaOverLife.GetValue(Particle.RelativeTime, Owner->Component);
	Particle_SetColorFromVector(ColorVec, fAlpha, Particle.Color);

	// Rotation
	Particle.Rotation += (PI/180.f) * 360.0f * StartRotation.GetValue(Owner->EmitterTime, Owner->Component);

	// SizeMultipleByLife
	FVector SizeScale = SizeLifeMultiplier.GetValue(Particle.RelativeTime, Owner->Component);
	if (SizeMultiplyX)
	{
		Particle.Size.X *= SizeScale.X;
	}
	if (SizeMultiplyY)
	{
		Particle.Size.Y *= SizeScale.Y;
	}
	if (SizeMultiplyZ)
	{
		Particle.Size.Z *= SizeScale.Z;
	}

	// RotationRate
	FLOAT StartRotRate = (PI/180.f) * 360.0f * StartRotationRate.GetValue(Owner->EmitterTime, Owner->Component);
	Particle.RotationRate += StartRotRate;
	Particle.BaseRotationRate += StartRotRate;
}
#endif	//#if defined(_PSYS_PASS_PARTICLE_)

/** Update - called when updating particles											*/
void UParticleModuleUberLTISIVCLILIRSSBLIRR::Update(FParticleEmitterInstance* Owner, INT Offset, FLOAT DeltaTime)
{
	BEGIN_UPDATE_LOOP;
	{
		// Lifetime
		//@todo. Remove this commented out code, and in turn, the Update function 
		// of the Lifetime module?
		// Updating of relative time is a common occurance in any emitter, so that 
		// was moved up to the base emitter class. In the Tick function, when 
		// resetting the velocity and size, the following also occurs:
		//     Particle.RelativeTime += Particle.OneOverMaxLifetime * DeltaTime;
		// The killing of particles was moved to a virtual function, KillParticles, 
		// in the UParticleEmitterInstance class. This allows for custom emitters, 
		// such as the MeshEmitter, to properly 'kill' a particle - in that case, 
		// removing the mesh from the scene.

		// Location
		// No Update operation required

		// Size
		// No Update operation required

		// Velocity
		// No Update operation required

		// ColorOverLife
		FVector ColorVec	= ColorOverLife.GetValue(Particle.RelativeTime, Owner->Component);
		FLOAT	fAlpha		= AlphaOverLife.GetValue(Particle.RelativeTime, Owner->Component);
		Particle_SetColorFromVector(ColorVec, fAlpha, Particle.Color);

		// Rotation
		// No Update operation required

		// SizeMultipleLife
		FVector SizeScale = SizeLifeMultiplier.GetValue(Particle.RelativeTime, Owner->Component);
		if (SizeMultiplyX)
		{
			Particle.Size.X *= SizeScale.X;
		}
		if (SizeMultiplyY)
		{
			Particle.Size.Y *= SizeScale.Y;
		}
		if (SizeMultiplyZ)
		{
			Particle.Size.Z *= SizeScale.Z;
		}

		// RotationRate
		// No Update operation required
	}
	END_UPDATE_LOOP;
}

/*-----------------------------------------------------------------------------
	UParticleModuleUberRainDrops implementation.
-----------------------------------------------------------------------------*/
IMPLEMENT_CLASS(UParticleModuleUberRainDrops);

void UParticleModuleUberRainDrops::PostLoad()
{
	Super::PostLoad();
}

void UParticleModuleUberRainDrops::Spawn(FParticleEmitterInstance* Owner, INT Offset, FLOAT SpawnTime)
{
	UParticleLODLevel* LODLevel	= Owner->SpriteTemplate->GetCurrentLODLevel(Owner);
	check(LODLevel);
	UBOOL	bUseLocalSpace	= LODLevel->RequiredModule->bUseLocalSpace;


	FLOAT	Rand;

	SPAWN_INIT;

	// Lifetime
	Rand = appSRand();
	FLOAT MaxLifetime = (LifetimeMax * Rand) + (LifetimeMin * (1.0f - Rand));
	if (Particle.OneOverMaxLifetime > 0.f)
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

	// Size
	FVector Size;
	Rand = appSRand();
	Size.X		= (StartSizeMax.X * Rand) + (StartSizeMin.X * (1.0f - Rand));
	Rand = appSRand();
	Size.Y		= (StartSizeMax.Y * Rand) + (StartSizeMin.Y * (1.0f - Rand));
	Rand = appSRand();
	Size.Z		= (StartSizeMax.Z * Rand) + (StartSizeMin.Z * (1.0f - Rand));
	Particle.Size		+= Size;
	Particle.BaseSize	+= Size;

	// Velocity
	FVector FromOrigin;
	FVector Vel;

	Rand = appSRand();
	Vel.X = (StartVelocityMax.X * Rand) + (StartVelocityMin.X * (1.0f - Rand));
	Rand = appSRand();
	Vel.Y = (StartVelocityMax.Y * Rand) + (StartVelocityMin.Y * (1.0f - Rand));
	Rand = appSRand();
	Vel.Z = (StartVelocityMax.Z * Rand) + (StartVelocityMin.Z * (1.0f - Rand));

	if (bUseLocalSpace)
	{
		FromOrigin = Particle.Location.SafeNormal();
	}
	else
	{
		FromOrigin = (Particle.Location - Owner->Location).SafeNormal();
		Vel = Owner->Component->LocalToWorld.TransformNormal(Vel);
	}

	Rand = appSRand();
	Vel += FromOrigin * ((StartVelocityRadialMax * Rand) + (StartVelocityRadialMax * (1.0f - Rand)));
	Particle.Velocity		+= Vel;
	Particle.BaseVelocity	+= Vel;

	// ColorOverLife
	Particle_SetColorFromVector(ColorOverLife, AlphaOverLife, Particle.Color);
	Particle.BaseColor	= Particle.Color;

	// Cylinder
	if (bIsUsingCylinder)
	{
		INT	RadialIndex0	= 0;	//X
		INT	RadialIndex1	= 1;	//Y
		INT	HeightIndex		= 2;	//Z

		switch (PC_HeightAxis)
		{
		case PMLPC_HEIGHTAXIS_X:
			RadialIndex0	= 1;	//Y
			RadialIndex1	= 2;	//Z
			HeightIndex		= 0;	//X
			break;
		case PMLPC_HEIGHTAXIS_Y:
			RadialIndex0	= 0;	//X
			RadialIndex1	= 2;	//Z
			HeightIndex		= 1;	//Y
			break;
		case PMLPC_HEIGHTAXIS_Z:
			break;
		}

		// Determine the unit direction
		FVector UnitDir, UnitDirTemp;
		DetermineUnitDirection(Owner, UnitDirTemp);
		UnitDir[RadialIndex0]	= UnitDirTemp[RadialIndex0];
		UnitDir[RadialIndex1]	= UnitDirTemp[RadialIndex1];
		UnitDir[HeightIndex]	= UnitDirTemp[HeightIndex];

		FVector NormalizedDir = UnitDir;
		NormalizedDir.Normalize();

		FVector2D UnitDir2D(UnitDir[RadialIndex0], UnitDir[RadialIndex1]);
		FVector2D NormalizedDir2D = UnitDir2D.SafeNormal();

		// Determine the position
		FVector Offset(0.0f);

		// Always want Z in the [-Height, Height] range
		Offset[HeightIndex] = UnitDir[HeightIndex] * PC_StartHeight;

		NormalizedDir[RadialIndex0] = NormalizedDir2D.X;
		NormalizedDir[RadialIndex1] = NormalizedDir2D.Y;

		if (bSurfaceOnly)
		{
			// Clamp the X,Y to the outer edge...

			if (Abs(Offset[HeightIndex]) == PC_StartHeight)
			{
				// On the caps, it can be anywhere within the 'circle'
				Offset[RadialIndex0] = UnitDir[RadialIndex0] * PC_StartRadius;
				Offset[RadialIndex1] = UnitDir[RadialIndex1] * PC_StartRadius;
			}
			else
			{
				// On the sides, it must be on the 'circle'
				Offset[RadialIndex0] = NormalizedDir[RadialIndex0] * PC_StartRadius;
				Offset[RadialIndex1] = NormalizedDir[RadialIndex1] * PC_StartRadius;
			}
		}
		else
		{
			Offset[RadialIndex0] = UnitDir[RadialIndex0] * PC_StartRadius;
			Offset[RadialIndex1] = UnitDir[RadialIndex1] * PC_StartRadius;
		}

		// Clamp to the radius...
		FVector	Max;
		
		Max[RadialIndex0]	= Abs(NormalizedDir[RadialIndex0]) * PC_StartRadius;
		Max[RadialIndex1]	= Abs(NormalizedDir[RadialIndex1]) * PC_StartRadius;
		Max[HeightIndex]	= PC_StartHeight;

		Offset[RadialIndex0]	= Clamp<FLOAT>(Offset[RadialIndex0], -Max[RadialIndex0], Max[RadialIndex0]);
		Offset[RadialIndex1]	= Clamp<FLOAT>(Offset[RadialIndex1], -Max[RadialIndex1], Max[RadialIndex1]);
		Offset[HeightIndex]		= Clamp<FLOAT>(Offset[HeightIndex],  -Max[HeightIndex],  Max[HeightIndex]);

		// Add in the start location
		Offset[RadialIndex0]	+= PC_StartLocation[RadialIndex0];
		Offset[RadialIndex1]	+= PC_StartLocation[RadialIndex1];
		Offset[HeightIndex]		+= PC_StartLocation[HeightIndex];

		if (bUseLocalSpace == FALSE)
		{
			Offset = Owner->Component->LocalToWorld.TransformNormal(Offset);
		}
		Particle.Location += Offset;

		if (bVelocity)
		{
			FVector Velocity;
			Velocity[RadialIndex0]	= Offset[RadialIndex0]	- PC_StartLocation[RadialIndex0];
			Velocity[RadialIndex1]	= Offset[RadialIndex1]	- PC_StartLocation[RadialIndex1];
			Velocity[HeightIndex]	= Offset[HeightIndex]	- PC_StartLocation[HeightIndex];

			if (bRadialVelocity)
			{
				Velocity[HeightIndex]	= 0.0f;
			}
			Velocity	*= PC_VelocityScale;

			Particle.Velocity		+= Velocity;
			Particle.BaseVelocity	+= Velocity;
		}
	}

	// Location
	FVector	StartLoc;

	Rand	= appSRand();
	StartLoc.X	= (StartLocationMax.X * Rand) + (StartLocationMin.X * (1.0f - Rand));
	Rand	= appSRand();
	StartLoc.Y	= (StartLocationMax.Y * Rand) + (StartLocationMin.Y * (1.0f - Rand));
	Rand	= appSRand();
	StartLoc.Z	= (StartLocationMax.Z * Rand) + (StartLocationMin.Z * (1.0f - Rand));

	if (LODLevel->RequiredModule->bUseLocalSpace == FALSE)
	{
		StartLoc = Owner->Component->LocalToWorld.TransformNormal(StartLoc);
	}
	Particle.Location += StartLoc;
}

void UParticleModuleUberRainDrops::Update(FParticleEmitterInstance* Owner, INT Offset, FLOAT DeltaTime)
{
}

void UParticleModuleUberRainDrops::Render3DPreview(FParticleEmitterInstance* Owner, const FSceneView* View,FPrimitiveDrawInterface* PDI)
{
	// Lifetime

	// Size

	// Velocity

	// ColorOverLife

	// Cylinder

	// Location
}

void UParticleModuleUberRainDrops::DetermineUnitDirection(FParticleEmitterInstance* Owner, FVector& UnitDir)
{
	FVector Rand;

	// Grab 3 random numbers for the axes
	Rand.X = appSRand();
	Rand.Y = appSRand();
	Rand.Z = appSRand();

	// Set the unit dir
	if (bPositive_X && bNegative_X)
	{
		UnitDir.X = Rand.X * 2 - 1;
	}
	else
	if (bPositive_X)
	{
		UnitDir.X = Rand.X;
	}
	else
	if (bNegative_X)
	{
		UnitDir.X = -Rand.X;
	}
	else
	{
		UnitDir.X = 0.0f;
	}

	if (bPositive_Y && bNegative_Y)
	{
		UnitDir.Y = Rand.Y * 2 - 1;
	}
	else
	if (bPositive_Y)
	{
		UnitDir.Y = Rand.Y;
	}
	else
	if (bNegative_Y)
	{
		UnitDir.Y = -Rand.Y;
	}
	else
	{
		UnitDir.Y = 0.0f;
	}

	if (bPositive_Z && bNegative_Z)
	{
		UnitDir.Z = Rand.Z * 2 - 1;
	}
	else
	if (bPositive_Z)
	{
		UnitDir.Z = Rand.Z;
	}
	else
	if (bNegative_Z)
	{
		UnitDir.Z = -Rand.Z;
	}
	else
	{
		UnitDir.Z = 0.0f;
	}
}

UBOOL UParticleModuleUberRainDrops::IsCompatible(UParticleEmitter* InputEmitter)
{
	UBOOL bFoundAll	= FALSE;

	if (InputEmitter)
	{
		UParticleLODLevel* LODLevel	= InputEmitter->LODLevels(0);
		check(LODLevel);

		if (LODLevel->Modules.Num() == 5)
		{
			// They MUST be in this order
			// Lifetime
			// Size
			// Velocity
			// ColorOverLife
			// Location
			if (LODLevel->Modules(0)->IsA(UParticleModuleLifetime::StaticClass())					&&
				LODLevel->Modules(1)->IsA(UParticleModuleSize::StaticClass())						&&
				LODLevel->Modules(2)->IsA(UParticleModuleVelocity::StaticClass())					&&
				LODLevel->Modules(3)->IsA(UParticleModuleColorOverLife::StaticClass())				&&
				LODLevel->Modules(4)->IsA(UParticleModuleLocation::StaticClass()))
			{
				bFoundAll	= TRUE;
			}
		}
		else
		if (LODLevel->Modules.Num() == 6)
		{
			// They MUST be in this order
			// Lifetime
			// Size
			// Velocity
			// ColorOverLife
			// Cylinder
			// Location
			if (LODLevel->Modules(0)->IsA(UParticleModuleLifetime::StaticClass())					&&
				LODLevel->Modules(1)->IsA(UParticleModuleSize::StaticClass())						&&
				LODLevel->Modules(2)->IsA(UParticleModuleVelocity::StaticClass())					&&
				LODLevel->Modules(3)->IsA(UParticleModuleColorOverLife::StaticClass())				&&
				LODLevel->Modules(4)->IsA(UParticleModuleLocationPrimitiveCylinder::StaticClass())	&&
				LODLevel->Modules(5)->IsA(UParticleModuleLocation::StaticClass()))
			{
				bFoundAll	= TRUE;
			}
		}
	}

	return bFoundAll;
}

UBOOL UParticleModuleUberRainDrops::ConvertToUberModule(UParticleEmitter* InputEmitter)
{
	if (InputEmitter->LODLevels.Num() > 2)
	{
		appMsgf(AMT_OK, TEXT("Can't convert an emitter with specific LOD levels!"));
		return FALSE;
	}

	// Lifetime
	// Size
	// Velocity
	// ColorOverLife
	// Cylinder
	// Location
	UParticleModuleLifetime*					LifetimeModule		= NULL;
	UParticleModuleSize*						SizeModule			= NULL;
	UParticleModuleVelocity*					VelocityModule		= NULL;
	UParticleModuleColorOverLife*				ColorOverLifeModule	= NULL;
	UParticleModuleLocationPrimitiveCylinder*	CylinderModule		= NULL;
	UParticleModuleLocation*					LocationModule		= NULL;
	
	bIsUsingCylinder = FALSE;

	// Copy the module data from each module to the new one...
	UParticleLODLevel* LODLevel	= InputEmitter->LODLevels(0);
	check(LODLevel);

	for (INT SourceModuleIndex = 0; SourceModuleIndex < LODLevel->Modules.Num(); SourceModuleIndex++)
	{
		UParticleModule* SourceModule	= LODLevel->Modules(SourceModuleIndex);

		// Lifetime
		if (SourceModule->IsA(UParticleModuleLifetime::StaticClass()))
		{
			// Copy the contents
			if (LifetimeModule == NULL)
			{
				LifetimeModule	= Cast<UParticleModuleLifetime>(SourceModule);
				LifetimeModule->Lifetime.Distribution->GetOutRange(LifetimeMin, LifetimeMax);
			}
		}
		else
		// Size
		if (SourceModule->IsA(UParticleModuleSize::StaticClass()))
		{
			if (SizeModule == NULL)
			{
				SizeModule		= Cast<UParticleModuleSize>(SourceModule);
				SizeModule->StartSize.Distribution->GetRange(StartSizeMin, StartSizeMax);
			}
		}
		else
		// Velocity
		if (SourceModule->IsA(UParticleModuleVelocity::StaticClass()))
		{
			if (VelocityModule == NULL)
			{
				VelocityModule		= Cast<UParticleModuleVelocity>(SourceModule);
				VelocityModule->StartVelocity.Distribution->GetRange(StartVelocityMin, StartVelocityMax);
				VelocityModule->StartVelocityRadial.Distribution->GetOutRange(StartVelocityRadialMin, StartVelocityRadialMax);
			}
		}
		else
		// ColorOverLife
		if (SourceModule->IsA(UParticleModuleColorOverLife::StaticClass()))
		{
			if (ColorOverLifeModule == NULL)
			{
				ColorOverLifeModule	= Cast<UParticleModuleColorOverLife>(SourceModule);
				ColorOverLifeModule->ColorOverLife.Distribution->GetRange(ColorOverLife, ColorOverLife);
				ColorOverLifeModule->AlphaOverLife.Distribution->GetOutRange(AlphaOverLife, AlphaOverLife);
			}
		}
		else
		// PrimitiveCylinder
		if (SourceModule->IsA(UParticleModuleLocationPrimitiveCylinder::StaticClass()))
		{
			if (CylinderModule == NULL)
			{
				CylinderModule	= Cast<UParticleModuleLocationPrimitiveCylinder>(SourceModule);

				bIsUsingCylinder	= TRUE;
				bPositive_X			= CylinderModule->Positive_X;
				bPositive_Y			= CylinderModule->Positive_Y;
				bPositive_Z			= CylinderModule->Positive_Z;
				bNegative_X			= CylinderModule->Negative_X;
				bNegative_Y			= CylinderModule->Negative_Y;
				bNegative_Z			= CylinderModule->Negative_Z;
				bSurfaceOnly		= CylinderModule->SurfaceOnly;
				bVelocity			= CylinderModule->Velocity;
				bRadialVelocity		= CylinderModule->RadialVelocity;
				CylinderModule->VelocityScale.Distribution->GetOutRange(PC_VelocityScale, PC_VelocityScale);
				CylinderModule->StartLocation.Distribution->GetRange(PC_StartLocation, PC_StartLocation);
				CylinderModule->StartRadius.Distribution->GetOutRange(PC_StartRadius, PC_StartRadius);
				CylinderModule->StartHeight.Distribution->GetOutRange(PC_StartHeight, PC_StartHeight);
				PC_HeightAxis		= CylinderModule->HeightAxis;
			}
		}
		else
		// InitialLocation
		if (SourceModule->IsA(UParticleModuleLocation::StaticClass()))
		{
			if (LocationModule == NULL)
			{
				LocationModule	= Cast<UParticleModuleLocation>(SourceModule);
				LocationModule->StartLocation.Distribution->GetRange(StartLocationMin, StartLocationMax);
			}
		}
		else
		{
			// Just leave the module in its place...
		}
	}

	// Ensure that we found all the required modules
	if (LODLevel->Modules.Num() == 5)
	{
		if ((LifetimeModule			== NULL) || 
			(SizeModule				== NULL) || 
			(VelocityModule			== NULL) || 
			(ColorOverLifeModule	== NULL) || 
			(LocationModule			== NULL))
		{
			// Failed the conversion!
			return FALSE;
		}
	}
	else
	if (LODLevel->Modules.Num() == 6)
	{
		if ((LifetimeModule			== NULL) || 
			(SizeModule				== NULL) || 
			(VelocityModule			== NULL) || 
			(ColorOverLifeModule	== NULL) || 
			(CylinderModule			== NULL) || 
			(LocationModule			== NULL))
		{
			// Failed the conversion!
			return FALSE;
		}
	}

	// Remove the modules
	LODLevel->Modules.RemoveItem(LifetimeModule);
	LODLevel->Modules.RemoveItem(SizeModule);
	LODLevel->Modules.RemoveItem(VelocityModule);
	LODLevel->Modules.RemoveItem(ColorOverLifeModule);
	if (CylinderModule)
	{
		LODLevel->Modules.RemoveItem(CylinderModule);
	}
	LODLevel->Modules.RemoveItem(LocationModule);

	// Add the Uber
	LODLevel->Modules.AddItem(this);

	//
	LODLevel->UpdateModuleLists();

	return TRUE;
}

/*-----------------------------------------------------------------------------
	UParticleModuleUberRainImpacts implementation.
-----------------------------------------------------------------------------*/
IMPLEMENT_CLASS(UParticleModuleUberRainImpacts);

void UParticleModuleUberRainImpacts::Spawn(FParticleEmitterInstance* Owner, INT Offset, FLOAT SpawnTime)
{
	FParticleMeshEmitterInstance* MeshInst = CastEmitterInstance<FParticleMeshEmitterInstance>(Owner);

	UParticleLODLevel* LODLevel	= Owner->SpriteTemplate->GetCurrentLODLevel(Owner);
	check(LODLevel);
	UBOOL	bUseLocalSpace	= LODLevel->RequiredModule->bUseLocalSpace;

	SPAWN_INIT;

	// Lifetime
	FLOAT MaxLifetime = Lifetime.GetValue(Owner->EmitterTime, Owner->Component);
	if (Particle.OneOverMaxLifetime > 0.f)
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

	// Size
	FVector Size		 = StartSize.GetValue(Owner->EmitterTime, Owner->Component);
	Particle.Size		+= Size;
	Particle.BaseSize	+= Size;

	// InitialMeshRotation
	if (MeshInst)
	{
		FVector Rotation = StartRotation.GetValue(Owner->EmitterTime, Owner->Component);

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

	// SizeByLife
	FVector SizeScale = LifeMultiplier.GetValue(Particle.RelativeTime, Owner->Component);
	if(MultiplyX)
	{
		Particle.Size.X *= SizeScale.X;
	}
	if(MultiplyY)
	{
		Particle.Size.Y *= SizeScale.Y;
	}
	if(MultiplyZ)
	{
		Particle.Size.Z *= SizeScale.Z;
	}

	// Cylinder
	if (bIsUsingCylinder)
	{
		INT	RadialIndex0	= 0;	//X
		INT	RadialIndex1	= 1;	//Y
		INT	HeightIndex		= 2;	//Z

		switch (PC_HeightAxis)
		{
		case PMLPC_HEIGHTAXIS_X:
			RadialIndex0	= 1;	//Y
			RadialIndex1	= 2;	//Z
			HeightIndex		= 0;	//X
			break;
		case PMLPC_HEIGHTAXIS_Y:
			RadialIndex0	= 0;	//X
			RadialIndex1	= 2;	//Z
			HeightIndex		= 1;	//Y
			break;
		case PMLPC_HEIGHTAXIS_Z:
			break;
		}

		// Determine the start location for the sphere
		FVector StartLoc = PC_StartLocation.GetValue(Owner->EmitterTime, Owner->Component);

		// Determine the unit direction
		FVector UnitDir, UnitDirTemp;
		DetermineUnitDirection(Owner, UnitDirTemp);
		UnitDir[RadialIndex0]	= UnitDirTemp[RadialIndex0];
		UnitDir[RadialIndex1]	= UnitDirTemp[RadialIndex1];
		UnitDir[HeightIndex]	= UnitDirTemp[HeightIndex];

		FVector NormalizedDir = UnitDir;
		NormalizedDir.Normalize();

		FVector2D UnitDir2D(UnitDir[RadialIndex0], UnitDir[RadialIndex1]);
		FVector2D NormalizedDir2D = UnitDir2D.SafeNormal();

		// Determine the position
		FVector Offset(0.0f);
		FLOAT	StartRadius	= PC_StartRadius.GetValue(Owner->EmitterTime, Owner->Component);
		FLOAT	StartHeight	= PC_StartHeight.GetValue(Owner->EmitterTime, Owner->Component) / 2.0f;

		// Always want Z in the [-Height, Height] range
		Offset[HeightIndex] = UnitDir[HeightIndex] * StartHeight;

		NormalizedDir[RadialIndex0] = NormalizedDir2D.X;
		NormalizedDir[RadialIndex1] = NormalizedDir2D.Y;

		if (bSurfaceOnly)
		{
			// Clamp the X,Y to the outer edge...

			if (Abs(Offset[HeightIndex]) == StartHeight)
			{
				// On the caps, it can be anywhere within the 'circle'
				Offset[RadialIndex0] = UnitDir[RadialIndex0] * StartRadius;
				Offset[RadialIndex1] = UnitDir[RadialIndex1] * StartRadius;
			}
			else
			{
				// On the sides, it must be on the 'circle'
				Offset[RadialIndex0] = NormalizedDir[RadialIndex0] * StartRadius;
				Offset[RadialIndex1] = NormalizedDir[RadialIndex1] * StartRadius;
			}
		}
		else
		{
			Offset[RadialIndex0] = UnitDir[RadialIndex0] * StartRadius;
			Offset[RadialIndex1] = UnitDir[RadialIndex1] * StartRadius;
		}

		// Clamp to the radius...
		FVector	Max;
		
		Max[RadialIndex0]	= Abs(NormalizedDir[RadialIndex0]) * StartRadius;
		Max[RadialIndex1]	= Abs(NormalizedDir[RadialIndex1]) * StartRadius;
		Max[HeightIndex]	= StartHeight;

		Offset[RadialIndex0]	= Clamp<FLOAT>(Offset[RadialIndex0], -Max[RadialIndex0], Max[RadialIndex0]);
		Offset[RadialIndex1]	= Clamp<FLOAT>(Offset[RadialIndex1], -Max[RadialIndex1], Max[RadialIndex1]);
		Offset[HeightIndex]		= Clamp<FLOAT>(Offset[HeightIndex],  -Max[HeightIndex],  Max[HeightIndex]);

		// Add in the start location
		Offset[RadialIndex0]	+= StartLoc[RadialIndex0];
		Offset[RadialIndex1]	+= StartLoc[RadialIndex1];
		Offset[HeightIndex]		+= StartLoc[HeightIndex];

		if (bUseLocalSpace == FALSE)
		{
			Offset = Owner->Component->LocalToWorld.TransformNormal(Offset);
		}
		Particle.Location += Offset;

		if (bVelocity)
		{
			FVector Velocity;
			Velocity[RadialIndex0]	= Offset[RadialIndex0]	- StartLoc[RadialIndex0];
			Velocity[RadialIndex1]	= Offset[RadialIndex1]	- StartLoc[RadialIndex1];
			Velocity[HeightIndex]	= Offset[HeightIndex]	- StartLoc[HeightIndex];

			if (bRadialVelocity)
			{
				Velocity[HeightIndex]	= 0.0f;
			}
			Velocity	*= PC_VelocityScale.GetValue(Owner->EmitterTime, Owner->Component);

			Particle.Velocity		+= Velocity;
			Particle.BaseVelocity	+= Velocity;
		}
	}

	// ColorOverLife
	FVector ColorVec	= ColorOverLife.GetValue(Particle.RelativeTime, Owner->Component);
	FLOAT	fAlpha		= AlphaOverLife.GetValue(Particle.RelativeTime, Owner->Component);
	Particle_SetColorFromVector(ColorVec, fAlpha, Particle.Color);
	Particle.BaseColor	= Particle.Color;

}

void UParticleModuleUberRainImpacts::Update(FParticleEmitterInstance* Owner, INT Offset, FLOAT DeltaTime)
{
	BEGIN_UPDATE_LOOP;

		// Lifetime

		// Size

		// InitialMeshRotation

		// SizeByLife
		FVector SizeScale = LifeMultiplier.GetValue(Particle.RelativeTime, Owner->Component);
		if(MultiplyX)
		{
			Particle.Size.X *= SizeScale.X;
		}
		if(MultiplyY)
		{
			Particle.Size.Y *= SizeScale.Y;
		}
		if(MultiplyZ)
		{
			Particle.Size.Z *= SizeScale.Z;
		}

		// Cylinder

		// ColorOverLife
		FVector ColorVec	= ColorOverLife.GetValue(Particle.RelativeTime, Owner->Component);
		FLOAT	fAlpha		= AlphaOverLife.GetValue(Particle.RelativeTime, Owner->Component);
		Particle_SetColorFromVector(ColorVec, fAlpha, Particle.Color);

	END_UPDATE_LOOP;
}

void UParticleModuleUberRainImpacts::Render3DPreview(FParticleEmitterInstance* Owner, const FSceneView* View,FPrimitiveDrawInterface* PDI)
{
	// Lifetime

	// Size

	// InitialMeshRotation

	// SizeByLife

	// Cylinder

	// ColorOverLife
}

void UParticleModuleUberRainImpacts::DetermineUnitDirection(FParticleEmitterInstance* Owner, FVector& UnitDir)
{
	FVector Rand;

	// Grab 3 random numbers for the axes
	Rand.X = appSRand();
	Rand.Y = appSRand();
	Rand.Z = appSRand();

	// Set the unit dir
	if (bPositive_X && bNegative_X)
	{
		UnitDir.X = Rand.X * 2 - 1;
	}
	else
	if (bPositive_X)
	{
		UnitDir.X = Rand.X;
	}
	else
	if (bNegative_X)
	{
		UnitDir.X = -Rand.X;
	}
	else
	{
		UnitDir.X = 0.0f;
	}

	if (bPositive_Y && bNegative_Y)
	{
		UnitDir.Y = Rand.Y * 2 - 1;
	}
	else
	if (bPositive_Y)
	{
		UnitDir.Y = Rand.Y;
	}
	else
	if (bNegative_Y)
	{
		UnitDir.Y = -Rand.Y;
	}
	else
	{
		UnitDir.Y = 0.0f;
	}

	if (bPositive_Z && bNegative_Z)
	{
		UnitDir.Z = Rand.Z * 2 - 1;
	}
	else
	if (bPositive_Z)
	{
		UnitDir.Z = Rand.Z;
	}
	else
	if (bNegative_Z)
	{
		UnitDir.Z = -Rand.Z;
	}
	else
	{
		UnitDir.Z = 0.0f;
	}
}

UBOOL UParticleModuleUberRainImpacts::IsCompatible(UParticleEmitter* InputEmitter)
{
	UBOOL bFoundAll	= FALSE;

	if (InputEmitter)
	{
		UParticleLODLevel* LODLevel	= InputEmitter->LODLevels(0);
		check(LODLevel);

		if (LODLevel->TypeDataModule)
		{
			if (LODLevel->TypeDataModule->IsA(UParticleModuleTypeDataMesh::StaticClass()))
			{
				if (LODLevel->Modules.Num() == 6)
				{
					// They MUST be in this order
					// Lifetime
					// Size
					// InitialMeshRotation
					// SizeByLife
					// Cylinder
					// ColorOverLife
					if (LODLevel->Modules(0)->IsA(UParticleModuleLifetime::StaticClass())					&&
						LODLevel->Modules(1)->IsA(UParticleModuleSize::StaticClass())						&&
						LODLevel->Modules(2)->IsA(UParticleModuleMeshRotation::StaticClass())				&&
						LODLevel->Modules(3)->IsA(UParticleModuleSizeMultiplyLife::StaticClass())			&&
						LODLevel->Modules(4)->IsA(UParticleModuleLocationPrimitiveCylinder::StaticClass())	&&
						LODLevel->Modules(5)->IsA(UParticleModuleColorOverLife::StaticClass()))
					{
						bFoundAll	= TRUE;
					}
				}
			}
		}
	}

	return bFoundAll;
}

UBOOL UParticleModuleUberRainImpacts::ConvertToUberModule(UParticleEmitter* InputEmitter)
{
	if (InputEmitter->LODLevels.Num() > 2)
	{
		appMsgf(AMT_OK, TEXT("Can't convert an emitter with specific LOD levels!"));
		return FALSE;
	}

	// Lifetime
	// Size
	// InitialMeshRotation
	// SizeByLife
	// Cylinder
	// ColorOverLife
	UParticleModuleLifetime*					LifetimeModule		= NULL;
	UParticleModuleSize*						SizeModule			= NULL;
	UParticleModuleMeshRotation*				MeshRotationModule	= NULL;
	UParticleModuleSizeMultiplyLife*			SizeByLifeModule	= NULL;
	UParticleModuleLocationPrimitiveCylinder*	CylinderModule		= NULL;
	UParticleModuleColorOverLife*				ColorOverLifeModule	= NULL;
	UObject*									DupObject;

	bIsUsingCylinder = TRUE;

	// Copy the module data from each module to the new one...
	UParticleLODLevel* LODLevel	= InputEmitter->LODLevels(0);
	check(LODLevel);

	UObject*	DestOuter	= this;

	for (INT SourceModuleIndex = 0; SourceModuleIndex < LODLevel->Modules.Num(); SourceModuleIndex++)
	{
		UParticleModule* SourceModule	= LODLevel->Modules(SourceModuleIndex);

		// Lifetime
		if (SourceModule->IsA(UParticleModuleLifetime::StaticClass()))
		{
			// Copy the contents
			if (LifetimeModule == NULL)
			{
				LifetimeModule	= Cast<UParticleModuleLifetime>(SourceModule);
				DupObject		= StaticDuplicateObject(LifetimeModule->Lifetime.Distribution, LifetimeModule->Lifetime.Distribution, DestOuter, TEXT("None"));
				check(DupObject);
				Lifetime.Distribution		= Cast<UDistributionFloat>(DupObject);
			}
		}
		else
		// Size
		if (SourceModule->IsA(UParticleModuleSize::StaticClass()))
		{
			if (SizeModule == NULL)
			{
				SizeModule		= Cast<UParticleModuleSize>(SourceModule);
				DupObject		= StaticDuplicateObject(SizeModule->StartSize.Distribution, SizeModule->StartSize.Distribution, DestOuter, TEXT("None"));
				check(DupObject);
				StartSize.Distribution		= Cast<UDistributionVector>(DupObject);
			}
		}
		else
		// InitialMeshRotation
		if (SourceModule->IsA(UParticleModuleMeshRotation::StaticClass()))
		{
			if (MeshRotationModule == NULL)
			{
				MeshRotationModule	= Cast<UParticleModuleMeshRotation>(SourceModule);
				DupObject		= StaticDuplicateObject(MeshRotationModule->StartRotation.Distribution, MeshRotationModule->StartRotation.Distribution, DestOuter, TEXT("None"));
				check(DupObject);
				StartRotation.Distribution	= Cast<UDistributionVector>(DupObject);
				bInheritParent	= MeshRotationModule->bInheritParent;
			}
			else
			{
			}
		}
		else
		// SizeByLife
		if (SourceModule->IsA(UParticleModuleSizeMultiplyLife::StaticClass()))
		{
			if (SizeByLifeModule == NULL)
			{
				SizeByLifeModule	= Cast<UParticleModuleSizeMultiplyLife>(SourceModule);
				DupObject		= StaticDuplicateObject(SizeByLifeModule->LifeMultiplier.Distribution, SizeByLifeModule->LifeMultiplier.Distribution, DestOuter, TEXT("None"));
				check(DupObject);
				LifeMultiplier.Distribution	= Cast<UDistributionVector>(DupObject);
				MultiplyX		= SizeByLifeModule->MultiplyX;
				MultiplyY		= SizeByLifeModule->MultiplyY;
				MultiplyZ		= SizeByLifeModule->MultiplyZ;
			}
			else
			{
			}
		}
		else
		// PrimitiveCylinder
		if (SourceModule->IsA(UParticleModuleLocationPrimitiveCylinder::StaticClass()))
		{
			if (CylinderModule == NULL)
			{
				CylinderModule	= Cast<UParticleModuleLocationPrimitiveCylinder>(SourceModule);

				bIsUsingCylinder	= TRUE;
				bPositive_X			= CylinderModule->Positive_X;
				bPositive_Y			= CylinderModule->Positive_Y;
				bPositive_Z			= CylinderModule->Positive_Z;
				bNegative_X			= CylinderModule->Negative_X;
				bNegative_Y			= CylinderModule->Negative_Y;
				bNegative_Z			= CylinderModule->Negative_Z;
				bSurfaceOnly		= CylinderModule->SurfaceOnly;
				bVelocity			= CylinderModule->Velocity;
				DupObject			= StaticDuplicateObject(CylinderModule->VelocityScale.Distribution, CylinderModule->VelocityScale.Distribution, DestOuter, TEXT("None"));
				check(DupObject);
				PC_VelocityScale.Distribution	= Cast<UDistributionFloat>(DupObject);
				DupObject			= StaticDuplicateObject(CylinderModule->StartLocation.Distribution, CylinderModule->StartLocation.Distribution, DestOuter, TEXT("None"));
				check(DupObject);
				PC_StartLocation.Distribution	= Cast<UDistributionVector>(DupObject);
				bRadialVelocity		= CylinderModule->RadialVelocity;
				DupObject			= StaticDuplicateObject(CylinderModule->StartRadius.Distribution, CylinderModule->StartRadius.Distribution, DestOuter, TEXT("None"));
				check(DupObject);
				PC_StartRadius.Distribution		= Cast<UDistributionFloat>(DupObject);
				DupObject			= StaticDuplicateObject(CylinderModule->StartHeight.Distribution, CylinderModule->StartHeight.Distribution, DestOuter, TEXT("None"));
				check(DupObject);
				PC_StartHeight.Distribution		= Cast<UDistributionFloat>(DupObject);
				PC_HeightAxis		= CylinderModule->HeightAxis;
			}
		}
		else
		// ColorOverLife
		if (SourceModule->IsA(UParticleModuleColorOverLife::StaticClass()))
		{
			if (ColorOverLifeModule == NULL)
			{
				ColorOverLifeModule	= Cast<UParticleModuleColorOverLife>(SourceModule);
				DupObject			= StaticDuplicateObject(ColorOverLifeModule->ColorOverLife.Distribution, ColorOverLifeModule->ColorOverLife.Distribution, DestOuter, TEXT("None"));
				check(DupObject);
				ColorOverLife.Distribution		= Cast<UDistributionVector>(DupObject);
				DupObject			= StaticDuplicateObject(ColorOverLifeModule->AlphaOverLife.Distribution, ColorOverLifeModule->AlphaOverLife.Distribution, DestOuter, TEXT("None"));
				check(DupObject);
				AlphaOverLife.Distribution		= Cast<UDistributionFloat>(DupObject);
			}
		}
		else
		{
			// Just leave the module in its place...
		}
	}

	// Ensure that we found all the required modules
	if ((LifetimeModule			== NULL) || 
		(SizeModule				== NULL) || 
		(MeshRotationModule		== NULL) || 
		(SizeByLifeModule		== NULL) || 
		(CylinderModule			== NULL) || 
		(ColorOverLifeModule	== NULL))
	{
		// Failed the conversion!
		return FALSE;
	}

	// Remove the modules
	LODLevel->Modules.RemoveItem(LifetimeModule);
	LODLevel->Modules.RemoveItem(SizeModule);
	LODLevel->Modules.RemoveItem(MeshRotationModule);
	LODLevel->Modules.RemoveItem(SizeByLifeModule);
	LODLevel->Modules.RemoveItem(CylinderModule);
	LODLevel->Modules.RemoveItem(ColorOverLifeModule);

	// Add the Uber
	LODLevel->Modules.AddItem(this);

	//
	LODLevel->UpdateModuleLists();

	return TRUE;
}

/*-----------------------------------------------------------------------------
	UParticleModuleUberRainSplashA implementation.
-----------------------------------------------------------------------------*/
IMPLEMENT_CLASS(UParticleModuleUberRainSplashA);

void UParticleModuleUberRainSplashA::Spawn(FParticleEmitterInstance* Owner, INT Offset, FLOAT SpawnTime)
{
	UParticleLODLevel* LODLevel	= Owner->SpriteTemplate->GetCurrentLODLevel(Owner);
	check(LODLevel);
	UBOOL	bUseLocalSpace	= LODLevel->RequiredModule->bUseLocalSpace;

	SPAWN_INIT;

	// Lifetime
	FLOAT MaxLifetime = Lifetime.GetValue(Owner->EmitterTime, Owner->Component);
	if (Particle.OneOverMaxLifetime > 0.f)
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

	// Size
	FVector Size		 = StartSize.GetValue(Owner->EmitterTime, Owner->Component);
	Particle.Size		+= Size;
	Particle.BaseSize	+= Size;

	// MeshRotation
	FParticleMeshEmitterInstance* MeshInst = CastEmitterInstance<FParticleMeshEmitterInstance>(Owner);
	if (MeshInst)
	{
		FVector Rotation = StartRotation.GetValue(Owner->EmitterTime, Owner->Component);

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

	// SizeByLife
	FVector SizeScale = LifeMultiplier.GetValue(Particle.RelativeTime, Owner->Component);
	if(MultiplyX)
	{
		Particle.Size.X *= SizeScale.X;
	}
	if(MultiplyY)
	{
		Particle.Size.Y *= SizeScale.Y;
	}
	if(MultiplyZ)
	{
		Particle.Size.Z *= SizeScale.Z;
	}

	// ColorOverLife
	FVector ColorVec	= ColorOverLife.GetValue(Particle.RelativeTime, Owner->Component);
	FLOAT	fAlpha		= AlphaOverLife.GetValue(Particle.RelativeTime, Owner->Component);
	Particle_SetColorFromVector(ColorVec, fAlpha, Particle.Color);
	Particle.BaseColor	= Particle.Color;
}

void UParticleModuleUberRainSplashA::Update(FParticleEmitterInstance* Owner, INT Offset, FLOAT DeltaTime)
{
	BEGIN_UPDATE_LOOP;

		// Lifetime

		// Size

		// MeshRotation

		// SizeByLife
		FVector SizeScale = LifeMultiplier.GetValue(Particle.RelativeTime, Owner->Component);
		if(MultiplyX)
		{
			Particle.Size.X *= SizeScale.X;
		}
		if(MultiplyY)
		{
			Particle.Size.Y *= SizeScale.Y;
		}
		if(MultiplyZ)
		{
			Particle.Size.Z *= SizeScale.Z;
		}

		// ColorOverLife
		FVector ColorVec	= ColorOverLife.GetValue(Particle.RelativeTime, Owner->Component);
		FLOAT	fAlpha		= AlphaOverLife.GetValue(Particle.RelativeTime, Owner->Component);
		Particle_SetColorFromVector(ColorVec, fAlpha, Particle.Color);

	END_UPDATE_LOOP;
}

UBOOL UParticleModuleUberRainSplashA::IsCompatible(UParticleEmitter* InputEmitter)
{
	UBOOL bFoundAll	= FALSE;

	if (InputEmitter)
	{
		UParticleLODLevel* LODLevel	= InputEmitter->LODLevels(0);
		check(LODLevel);

		if (LODLevel->Modules.Num() == 5)
		{
			// They MUST be in this order
			// Lifetime
			// Size
			// MeshRotation Module Members
			// SizeByLife Module Members
			// ColorOverLife
			if (LODLevel->Modules(0)->IsA(UParticleModuleLifetime::StaticClass())					&&
				LODLevel->Modules(1)->IsA(UParticleModuleSize::StaticClass())						&&
				LODLevel->Modules(2)->IsA(UParticleModuleMeshRotation::StaticClass())				&&
				LODLevel->Modules(3)->IsA(UParticleModuleSizeMultiplyLife::StaticClass())			&&
				LODLevel->Modules(4)->IsA(UParticleModuleColorOverLife::StaticClass()))
			{
				bFoundAll	= TRUE;
			}
		}
	}

	return bFoundAll;
}

UBOOL UParticleModuleUberRainSplashA::ConvertToUberModule(UParticleEmitter* InputEmitter)
{
	if (InputEmitter->LODLevels.Num() > 2)
	{
		appMsgf(AMT_OK, TEXT("Can't convert an emitter with specific LOD levels!"));
		return FALSE;
	}

	// Lifetime
	// Size
	// ColorOverLife
	UParticleModuleLifetime*					LifetimeModule		= NULL;
	UParticleModuleSize*						SizeModule			= NULL;
	UParticleModuleMeshRotation*				MeshRotationModule	= NULL;
	UParticleModuleSizeMultiplyLife*			SizeByLifeModule	= NULL;
	UParticleModuleColorOverLife*				ColorOverLifeModule	= NULL;
	UObject*									DupObject;

	// Copy the module data from each module to the new one...
	UParticleLODLevel* LODLevel	= InputEmitter->LODLevels(0);
	check(LODLevel);

	UObject*	DestOuter	= this;

	for (INT SourceModuleIndex = 0; SourceModuleIndex < LODLevel->Modules.Num(); SourceModuleIndex++)
	{
		UParticleModule* SourceModule	= LODLevel->Modules(SourceModuleIndex);

		// Lifetime
		if (SourceModule->IsA(UParticleModuleLifetime::StaticClass()))
		{
			// Copy the contents
			if (LifetimeModule == NULL)
			{
				LifetimeModule	= Cast<UParticleModuleLifetime>(SourceModule);
				DupObject		= StaticDuplicateObject(LifetimeModule->Lifetime.Distribution, LifetimeModule->Lifetime.Distribution, DestOuter, TEXT("None"));
				check(DupObject);
				Lifetime.Distribution		= Cast<UDistributionFloat>(DupObject);
			}
		}
		else
		// Size
		if (SourceModule->IsA(UParticleModuleSize::StaticClass()))
		{
			if (SizeModule == NULL)
			{
				SizeModule		= Cast<UParticleModuleSize>(SourceModule);
				DupObject		= StaticDuplicateObject(SizeModule->StartSize.Distribution, SizeModule->StartSize.Distribution, DestOuter, TEXT("None"));
				check(DupObject);
				StartSize.Distribution		= Cast<UDistributionVector>(DupObject);
			}
		}
		else
		// MeshRotation
		if (SourceModule->IsA(UParticleModuleMeshRotation::StaticClass()))
		{
			if (MeshRotationModule == NULL)
			{
				MeshRotationModule	= Cast<UParticleModuleMeshRotation>(SourceModule);
				DupObject			= StaticDuplicateObject(MeshRotationModule->StartRotation.Distribution, MeshRotationModule->StartRotation.Distribution, DestOuter, TEXT("None"));
				check(DupObject);
				StartRotation.Distribution		= Cast<UDistributionVector>(DupObject);
				bInheritParent		= MeshRotationModule->bInheritParent;
			}
		}
		else
		// SizeByLife
		if (SourceModule->IsA(UParticleModuleSizeMultiplyLife::StaticClass()))
		{
			if (SizeByLifeModule == NULL)
			{
				SizeByLifeModule	= Cast<UParticleModuleSizeMultiplyLife>(SourceModule);
				DupObject			= StaticDuplicateObject(SizeByLifeModule->LifeMultiplier.Distribution, SizeByLifeModule->LifeMultiplier.Distribution, DestOuter, TEXT("None"));
				check(DupObject);
				LifeMultiplier.Distribution		= Cast<UDistributionVector>(DupObject);
				MultiplyX			= SizeByLifeModule->MultiplyX;
				MultiplyY			= SizeByLifeModule->MultiplyY;
				MultiplyZ			= SizeByLifeModule->MultiplyZ;
			}
		}
		else
		// ColorOverLife
		if (SourceModule->IsA(UParticleModuleColorOverLife::StaticClass()))
		{
			if (ColorOverLifeModule == NULL)
			{
				ColorOverLifeModule	= Cast<UParticleModuleColorOverLife>(SourceModule);
				DupObject			= StaticDuplicateObject(ColorOverLifeModule->ColorOverLife.Distribution, ColorOverLifeModule->ColorOverLife.Distribution, DestOuter, TEXT("None"));
				check(DupObject);
				ColorOverLife.Distribution		= Cast<UDistributionVector>(DupObject);
				DupObject			= StaticDuplicateObject(ColorOverLifeModule->AlphaOverLife.Distribution, ColorOverLifeModule->AlphaOverLife.Distribution, DestOuter, TEXT("None"));
				check(DupObject);
				AlphaOverLife.Distribution		= Cast<UDistributionFloat>(DupObject);
			}
		}
		else
		{
			// Just leave the module in its place...
		}
	}

	// Ensure that we found all the required modules
	if ((LifetimeModule			== NULL) || 
		(SizeModule				== NULL) || 
		(MeshRotationModule		== NULL) || 
		(SizeByLifeModule		== NULL) || 
		(ColorOverLifeModule	== NULL))
	{
		// Failed the conversion!
		return FALSE;
	}

	// Remove the modules
	LODLevel->Modules.RemoveItem(LifetimeModule);
	LODLevel->Modules.RemoveItem(SizeModule);
	LODLevel->Modules.RemoveItem(MeshRotationModule);
	LODLevel->Modules.RemoveItem(SizeByLifeModule);
	LODLevel->Modules.RemoveItem(ColorOverLifeModule);

	// Add the Uber
	LODLevel->Modules.AddItem(this);

	//
	LODLevel->UpdateModuleLists();

	return TRUE;
}

/*-----------------------------------------------------------------------------
	UParticleModuleUberRainSplashB implementation.
-----------------------------------------------------------------------------*/
IMPLEMENT_CLASS(UParticleModuleUberRainSplashB);

void UParticleModuleUberRainSplashB::Spawn(FParticleEmitterInstance* Owner, INT Offset, FLOAT SpawnTime)
{
	UParticleLODLevel* LODLevel	= Owner->SpriteTemplate->GetCurrentLODLevel(Owner);
	check(LODLevel);
	UBOOL	bUseLocalSpace	= LODLevel->RequiredModule->bUseLocalSpace;

	SPAWN_INIT;

	// Lifetime
	FLOAT MaxLifetime = Lifetime.GetValue(Owner->EmitterTime, Owner->Component);
	if (Particle.OneOverMaxLifetime > 0.f)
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

	// Size
	FVector Size		 = StartSize.GetValue(Owner->EmitterTime, Owner->Component);
	Particle.Size		+= Size;
	Particle.BaseSize	+= Size;

	// ColorOverLife
	FVector ColorVec	= ColorOverLife.GetValue(Particle.RelativeTime, Owner->Component);
	FLOAT	fAlpha		= AlphaOverLife.GetValue(Particle.RelativeTime, Owner->Component);
	Particle_SetColorFromVector(ColorVec, fAlpha, Particle.Color);
	Particle.BaseColor	= Particle.Color;

	// SizeByLife
	FVector SizeScale = LifeMultiplier.GetValue(Particle.RelativeTime, Owner->Component);
	if(MultiplyX)
	{
		Particle.Size.X *= SizeScale.X;
	}
	if(MultiplyY)
	{
		Particle.Size.Y *= SizeScale.Y;
	}
	if(MultiplyZ)
	{
		Particle.Size.Z *= SizeScale.Z;
	}

	// InitialRotRate
}

void UParticleModuleUberRainSplashB::Update(FParticleEmitterInstance* Owner, INT Offset, FLOAT DeltaTime)
{
	BEGIN_UPDATE_LOOP;

		// Lifetime

		// Size

		// ColorOverLife
		FVector ColorVec	= ColorOverLife.GetValue(Particle.RelativeTime, Owner->Component);
		FLOAT	fAlpha		= AlphaOverLife.GetValue(Particle.RelativeTime, Owner->Component);
		Particle_SetColorFromVector(ColorVec, fAlpha, Particle.Color);

		// SizeByLife
		FVector SizeScale = LifeMultiplier.GetValue(Particle.RelativeTime, Owner->Component);
		if(MultiplyX)
		{
			Particle.Size.X *= SizeScale.X;
		}
		if(MultiplyY)
		{
			Particle.Size.Y *= SizeScale.Y;
		}
		if(MultiplyZ)
		{
			Particle.Size.Z *= SizeScale.Z;
		}

		// InitialRotRate
	END_UPDATE_LOOP;
}

UBOOL UParticleModuleUberRainSplashB::IsCompatible(UParticleEmitter* InputEmitter)
{
	UBOOL bFoundAll	= FALSE;

	if (InputEmitter)
	{
		UParticleLODLevel* LODLevel	= InputEmitter->LODLevels(0);
		check(LODLevel);

		if (LODLevel->Modules.Num() == 5)
		{
			// They MUST be in this order
			// Lifetime
			// Size
			// ColorOverLife
			// SizeByLife
			// InitialRotRate
			if (LODLevel->Modules(0)->IsA(UParticleModuleLifetime::StaticClass())					&&
				LODLevel->Modules(1)->IsA(UParticleModuleSize::StaticClass())						&&
				LODLevel->Modules(2)->IsA(UParticleModuleColorOverLife::StaticClass())				&&
				LODLevel->Modules(3)->IsA(UParticleModuleSizeMultiplyLife::StaticClass())			&&
				LODLevel->Modules(4)->IsA(UParticleModuleRotationRate::StaticClass())
				)
			{
				bFoundAll	= TRUE;
			}
		}
	}

	return bFoundAll;
}

UBOOL UParticleModuleUberRainSplashB::ConvertToUberModule(UParticleEmitter* InputEmitter)
{
	if (InputEmitter->LODLevels.Num() > 2)
	{
		appMsgf(AMT_OK, TEXT("Can't convert an emitter with specific LOD levels!"));
		return FALSE;
	}

	// Lifetime
	// Size
	// ColorOverLife
	// SizeByLife
	// InitialRotRate
	UParticleModuleLifetime*					LifetimeModule		= NULL;
	UParticleModuleSize*						SizeModule			= NULL;
	UParticleModuleColorOverLife*				ColorOverLifeModule	= NULL;
	UParticleModuleSizeMultiplyLife*			SizeByLifeModule	= NULL;
	UParticleModuleRotationRate*				InitRotRateModule	= NULL;
	UObject*									DupObject;

	// Copy the module data from each module to the new one...
	UParticleLODLevel* LODLevel	= InputEmitter->LODLevels(0);
	check(LODLevel);

	UObject*	DestOuter	= this;

	for (INT SourceModuleIndex = 0; SourceModuleIndex < LODLevel->Modules.Num(); SourceModuleIndex++)
	{
		UParticleModule* SourceModule	= LODLevel->Modules(SourceModuleIndex);

		// Lifetime
		if (SourceModule->IsA(UParticleModuleLifetime::StaticClass()))
		{
			// Copy the contents
			if (LifetimeModule == NULL)
			{
				LifetimeModule	= Cast<UParticleModuleLifetime>(SourceModule);
				DupObject		= StaticDuplicateObject(LifetimeModule->Lifetime.Distribution, LifetimeModule->Lifetime.Distribution, DestOuter, TEXT("None"));
				check(DupObject);
				Lifetime.Distribution		= Cast<UDistributionFloat>(DupObject);
			}
		}
		else
		// Size
		if (SourceModule->IsA(UParticleModuleSize::StaticClass()))
		{
			if (SizeModule == NULL)
			{
				SizeModule		= Cast<UParticleModuleSize>(SourceModule);
				DupObject		= StaticDuplicateObject(SizeModule->StartSize.Distribution, SizeModule->StartSize.Distribution, DestOuter, TEXT("None"));
				check(DupObject);
				StartSize.Distribution		= Cast<UDistributionVector>(DupObject);
			}
		}
		else
		// ColorOverLife
		if (SourceModule->IsA(UParticleModuleColorOverLife::StaticClass()))
		{
			if (ColorOverLifeModule == NULL)
			{
				ColorOverLifeModule	= Cast<UParticleModuleColorOverLife>(SourceModule);
				DupObject			= StaticDuplicateObject(ColorOverLifeModule->ColorOverLife.Distribution, ColorOverLifeModule->ColorOverLife.Distribution, DestOuter, TEXT("None"));
				check(DupObject);
				ColorOverLife.Distribution		= Cast<UDistributionVector>(DupObject);
				DupObject			= StaticDuplicateObject(ColorOverLifeModule->AlphaOverLife.Distribution, ColorOverLifeModule->AlphaOverLife.Distribution, DestOuter, TEXT("None"));
				check(DupObject);
				AlphaOverLife.Distribution		= Cast<UDistributionFloat>(DupObject);
			}
		}
		else
		// SizeByLife
		if (SourceModule->IsA(UParticleModuleSizeMultiplyLife::StaticClass()))
		{
			if (SizeByLifeModule == NULL)
			{
				SizeByLifeModule	= Cast<UParticleModuleSizeMultiplyLife>(SourceModule);
				DupObject			= StaticDuplicateObject(SizeByLifeModule->LifeMultiplier.Distribution, SizeByLifeModule->LifeMultiplier.Distribution, DestOuter, TEXT("None"));
				check(DupObject);
				LifeMultiplier.Distribution		= Cast<UDistributionVector>(DupObject);
				MultiplyX			= SizeByLifeModule->MultiplyX;
				MultiplyY			= SizeByLifeModule->MultiplyY;
				MultiplyZ			= SizeByLifeModule->MultiplyZ;
			}
		}
		else
		// InitialRotRate
		if (SourceModule->IsA(UParticleModuleRotationRate::StaticClass()))
		{
			if (InitRotRateModule == NULL)
			{
				InitRotRateModule	= Cast<UParticleModuleRotationRate>(SourceModule);
				DupObject			= StaticDuplicateObject(InitRotRateModule->StartRotationRate.Distribution, InitRotRateModule->StartRotationRate.Distribution, DestOuter, TEXT("None"));
				check(DupObject);
				StartRotationRate.Distribution	= Cast<UDistributionFloat>(DupObject);
			}
		}
		else
		{
			// Just leave the module in its place...
		}
	}

	// Ensure that we found all the required modules
	if ((LifetimeModule			== NULL) || 
		(SizeModule				== NULL) || 
		(ColorOverLifeModule	== NULL) || 
		(SizeByLifeModule		== NULL) || 
		(InitRotRateModule		== NULL))
	{
		// Failed the conversion!
		return FALSE;
	}

	// Remove the modules
	LODLevel->Modules.RemoveItem(LifetimeModule);
	LODLevel->Modules.RemoveItem(SizeModule);
	LODLevel->Modules.RemoveItem(ColorOverLifeModule);
	LODLevel->Modules.RemoveItem(SizeByLifeModule);
	LODLevel->Modules.RemoveItem(InitRotRateModule);

	// Add the Uber
	LODLevel->Modules.AddItem(this);

	//
	LODLevel->UpdateModuleLists();

	return TRUE;
}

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
