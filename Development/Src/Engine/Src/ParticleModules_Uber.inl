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

