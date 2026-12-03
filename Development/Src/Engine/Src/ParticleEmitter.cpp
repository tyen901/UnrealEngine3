/*=============================================================================
	ParticleEmitter.cpp: Particle emitter templates.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineParticleClasses.h"
#include "EngineMaterialClasses.h"

IMPLEMENT_CLASS(UParticleEmitter);
IMPLEMENT_CLASS(UParticleSpriteEmitter);

#if UE3_RETAIL_TD && PLATFORM_32BITS
static_assert(sizeof(UParticleEmitter) == 0xd0);
static_assert(sizeof(UParticleSpriteEmitter) == 0xd0);
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
#endif
static_assert(__builtin_offsetof(UParticleEmitter, LODLevels) == 0x94);
#if defined(__clang__)
#pragma clang diagnostic pop
#endif
#endif

/*-----------------------------------------------------------------------------
	UParticleEmitter implementation.
-----------------------------------------------------------------------------*/
FParticleEmitterInstance* UParticleEmitter::CreateInstance(UParticleSystemComponent* InComponent)
{
	appErrorf(TEXT("UParticleEmitter::CreateInstance is pure virtual"));
	return NULL;
}

void UParticleEmitter::UpdateModuleLists()
{
	for (INT LODIndex = 0; LODIndex < LODLevels.Num(); LODIndex++)
	{
		UParticleLODLevel* LODLevel = LODLevels(LODIndex);
		if (LODLevel)
		{
			LODLevel->UpdateModuleLists();
		}
	}
}

/**
 *	Helper function for fixing up LODValidity issues on particle modules...
 *
 *	@param	LODIndex		The index of the LODLevel the module is from.
 *	@param	ModuleIndex		The index of the module being checked.
 *	@param	Emitter			The emitter owner.
 *	@param	CurrModule		The module being checked.
 *
 *	@return	 0		If there was no problem.
 *			 1		If there was a problem and it was fixed.
 *			-1		If there was a problem that couldn't be fixed.
 */
INT ParticleEmitterHelper_FixupModuleLODErrors( INT LODIndex, INT ModuleIndex,
	const UParticleEmitter* Emitter, UParticleModule* CurrModule )
{
	INT Result = 1;
	UBOOL bIsDirty = FALSE;

	UObject* ModuleOuter = CurrModule->GetOuter();
	UObject* EmitterOuter = Emitter->GetOuter();
	if (ModuleOuter != EmitterOuter)
	{
		// Module has an incorrect outer
		CurrModule->Rename(NULL, EmitterOuter, REN_ForceNoResetLoaders|REN_DoNotDirty);
		bIsDirty = TRUE;
	}

	if (CurrModule->LODValidity == 0)
	{
		// Immediately tag it for this lod level...
		CurrModule->LODValidity = (1 << LODIndex);
		bIsDirty = TRUE;
	}
	else
	if (CurrModule->IsUsedInLODLevel(LODIndex) == FALSE)
	{
		// Why was this even called here??
		// The assumption is that it should be called for the module in the given lod level...
		// So, we will tag it with this index.
		CurrModule->LODValidity |= (1 << LODIndex);
		bIsDirty = TRUE;
	}

	if (LODIndex > 0)
	{
		INT CheckIndex = LODIndex - 1;
		while (CheckIndex >= 0)
		{
			if (CurrModule->IsUsedInLODLevel(CheckIndex))
			{
				// Ensure that it is the same as the one it THINKS it is shared with...
				UParticleLODLevel* CheckLODLevel = Emitter->LODLevels(CheckIndex);

				if (CurrModule->IsA(UParticleModuleSpawn::StaticClass()))
				{
					if (CheckLODLevel->SpawnModule != CurrModule)
					{
						// Fix it up... Turn off the higher LOD flag
						CurrModule->LODValidity &= ~(1 << CheckIndex);
						bIsDirty = TRUE;
					}
				}
				else
				if (CurrModule->IsA(UParticleModuleRequired::StaticClass()))
				{
					if (CheckLODLevel->RequiredModule != CurrModule)
					{
						// Fix it up... Turn off the higher LOD flag
						CurrModule->LODValidity &= ~(1 << CheckIndex);
						bIsDirty = TRUE;
					}
				}
				else
				if (CurrModule->IsA(UParticleModuleTypeDataBase::StaticClass()))
				{
					if (CheckLODLevel->TypeDataModule != CurrModule)
					{
						// Fix it up... Turn off the higher LOD flag
						CurrModule->LODValidity &= ~(1 << CheckIndex);
						bIsDirty = TRUE;
					}
				}
				else
				{
					if (ModuleIndex >= CheckLODLevel->Modules.Num())
					{
						warnf(NAME_Log, TEXT("\t\tMismatched module count at %2d in %s"), LODIndex, *(Emitter->GetPathName()));
						Result = -1;
					}
					else
					{
						UParticleModule* CheckModule = CheckLODLevel->Modules(ModuleIndex);
						if (CheckModule != CurrModule)
						{
							// Fix it up... Turn off the higher LOD flag
							CurrModule->LODValidity &= ~(1 << CheckIndex);
							bIsDirty = TRUE;
						}
					}
				}
			}

			CheckIndex--;
		}
	}

	if ((bIsDirty == TRUE) && GIsUCC)
	{
		CurrModule->MarkPackageDirty();
		Emitter->MarkPackageDirty();
	}

	return Result;
}

void UParticleEmitter::PostLoad()
{
	Super::PostLoad();

	for (INT LODIndex = 0; LODIndex < LODLevels.Num(); LODIndex++)
	{
		UParticleLODLevel* LODLevel = LODLevels(LODIndex);
		if (LODLevel)
		{
			LODLevel->ConditionalPostLoad();

			ULinkerLoad* LODLevelLinker = LODLevel->GetLinker();
			if (LODLevel->SpawnModule == NULL)
			{
				// This indicates that the LOD level was not PostLoaded correctly...
				if (LODLevelLinker && (LODLevelLinker->Ver() < VER_PARTICLE_SPAWN_AND_BURST_MOVE))
				{
					warnf(TEXT("Version number indicates SpawnModule conversion should have taken place!"));
				}
				// Force the conversion to SpawnModule
				UParticleSystem* PSys = Cast<UParticleSystem>(GetOuter());
				if (PSys)
				{
					warnf(TEXT("LODLevel %d was not converted to spawn module - forcing: %s"),
						LODLevel->Level, *(PSys->GetPathName()));
				}
				LODLevel->ConvertToSpawnModule();
			}

			check(LODLevel->SpawnModule);
			if (LODLevelLinker && (LODLevelLinker->Ver() < VER_PARTICLE_BURST_LIST_ZERO))
			{
				for (INT BurstIndex = 0; BurstIndex < LODLevel->SpawnModule->BurstList.Num(); BurstIndex++)
				{
					if (LODLevel->SpawnModule->BurstList(BurstIndex).CountLow == 0)
					{
//						warnf(TEXT("Version number indicates BurstList conversion should have taken place!"));
						LODLevel->SpawnModule->BurstList(BurstIndex).CountLow = -1;
						LODLevel->MarkPackageDirty();
					}
				}
			}

			if (LODLevelLinker && (LODLevelLinker->Ver() < VER_MODSHADOWMESHPIXELSHADER_ATTENALLOWED) && (LODIndex > 0))
			{
				UParticleLODLevel* LODLevelZero = LODLevels(0);
				if (LODLevelZero)
				{
					if (LODLevelZero->TypeDataModule)
					{
						if ((LODLevel->TypeDataModule == NULL) ||
							(LODLevel->TypeDataModule->GetClass() != LODLevelZero->TypeDataModule->GetClass()))
						{
							UParticleSystem* PSys = Cast<UParticleSystem>(GetOuter());
							if (PSys)
							{
								warnf(TEXT("LODLevel %d had an invalid type data module - fixing: %s"), LODLevel->Level, *(PSys->GetPathName()));
							}
							LODLevel->TypeDataModule = LODLevelZero->TypeDataModule->GenerateLODModule(LODLevelZero, LODLevel, 100.0f, FALSE);
							LODLevel->MarkPackageDirty();
						}
					}
					else
					{
						if (LODLevel->TypeDataModule != NULL)
						{
							UParticleSystem* PSys = Cast<UParticleSystem>(GetOuter());
							if (PSys)
							{
								warnf(TEXT("LODLevel %d had an invalid type data module - fixing: %s"), LODLevel->Level, *(PSys->GetPathName()));
							}
							LODLevel->TypeDataModule = NULL;
							LODLevel->MarkPackageDirty();
						}
					}
				}
			}
		}
	}

	if (GIsUCCMake == TRUE)
	{
		return;
	}

#if WITH_EDITOR
	if ((GIsEditor == TRUE) && 1)//(GIsUCC == FALSE))
	{
		ConvertedModules = FALSE;
		PeakActiveParticles = 0;

		// Check for improper outers...
		UObject* EmitterOuter = GetOuter();
		UBOOL bWarned = FALSE;
		for (INT LODIndex = 0; (LODIndex < LODLevels.Num()) && !bWarned; LODIndex++)
		{
			UParticleLODLevel* LODLevel = LODLevels(LODIndex);
			if (LODLevel)
			{
				LODLevel->ConditionalPostLoad();

				UParticleModule* Module = LODLevel->TypeDataModule;
				if (Module)
				{
					Module->ConditionalPostLoad();

					UObject* OuterObj = Module->GetOuter();
					check(OuterObj);
					if (OuterObj != EmitterOuter)
					{
						warnf(TEXT("UParticleModule %s has an incorrect outer on %s... run FixupEmitters on package %s (%s)"),
							*(Module->GetPathName()),
							*(EmitterOuter->GetPathName()),
							*(OuterObj->GetOutermost()->GetPathName()),
							*(GetOutermost()->GetPathName()));
						warnf(TEXT("\tModule Outer..............%s"), *(OuterObj->GetPathName()));
						warnf(TEXT("\tModule Outermost..........%s"), *(Module->GetOutermost()->GetPathName()));
						warnf(TEXT("\tEmitter Outer.............%s"), *(EmitterOuter->GetPathName()));
						warnf(TEXT("\tEmitter Outermost.........%s"), *(GetOutermost()->GetPathName()));
						bWarned = TRUE;
					}
				}

				if (!bWarned)
				{
					for (INT ModuleIndex = 0; (ModuleIndex < LODLevel->Modules.Num()) && !bWarned; ModuleIndex++)
					{
						Module = LODLevel->Modules(ModuleIndex);
						if (Module)
						{
							Module->ConditionalPostLoad();

							UObject* OuterObj = Module->GetOuter();
							check(OuterObj);
							if (OuterObj != EmitterOuter)
							{
								warnf(TEXT("UParticleModule %s has an incorrect outer on %s... run FixupEmitters on package %s (%s)"),
									*(Module->GetPathName()),
									*(EmitterOuter->GetPathName()),
									*(OuterObj->GetOutermost()->GetPathName()),
									*(GetOutermost()->GetPathName()));
								warnf(TEXT("\tModule Outer..............%s"), *(OuterObj->GetPathName()));
								warnf(TEXT("\tModule Outermost..........%s"), *(Module->GetOutermost()->GetPathName()));
								warnf(TEXT("\tEmitter Outer.............%s"), *(EmitterOuter->GetPathName()));
								warnf(TEXT("\tEmitter Outermost.........%s"), *(GetOutermost()->GetPathName()));
								bWarned = TRUE;
							}
						}
					}
				}
			}
		}
	}
	else
#endif
	{
		for (INT LODIndex = 0; LODIndex < LODLevels.Num(); LODIndex++)
		{
			UParticleLODLevel* LODLevel = LODLevels(LODIndex);
			if (LODLevel)
			{
				LODLevel->ConditionalPostLoad();
			}
		}
	}

	if (GetLinker() && (GetLinker()->Ver() < VER_PARTICLE_LOD_MODULE_SHARE))
	{
		if (IsTemplate() == FALSE)
		{
			check(LODLevels.Num() >= 2);
			if (LODLevels.Num() == 2)
			{
				// Remove duplicate modules across LOD levels where possible...
				INT HighLODIndex = 0;
				UParticleLODLevel* HighLOD = LODLevels(HighLODIndex);
				if (HighLOD->IsTemplate() == FALSE)
				{
					// Update the bEnabled flag for the high LOD level...
					check(HighLOD->RequiredModule);
					HighLOD->bEnabled = HighLOD->RequiredModule->bEnabled;

					for (INT LODIndex = 1; LODIndex < LODLevels.Num(); LODIndex++)
					{
						UParticleLODLevel* CurrLOD = LODLevels(LODIndex);
						check(CurrLOD);

						UParticleModule* HighModule;
						UParticleModule* CurrModule;

						// Type data
						if (HighLOD->TypeDataModule)
						{
							HighModule = HighLOD->TypeDataModule;
							CurrModule = CurrLOD->TypeDataModule;

							HighModule->LODValidity |= (1 << HighLODIndex);
							if (HighModule->IsIdentical_Deprecated(CurrModule) || (CurrModule == NULL))
							{
								HighModule->LODValidity |= (1 << LODIndex);
								CurrLOD->TypeDataModule = HighLOD->TypeDataModule;
							}
							else
							{
								CurrModule->LODValidity |= (1 << LODIndex);
							}
						}

						// Required
						check(HighLOD->RequiredModule);
						check(CurrLOD->RequiredModule);

						HighModule = HighLOD->RequiredModule;
						CurrModule = CurrLOD->RequiredModule;

						HighModule->LODValidity |= (1 << HighLODIndex);

						// The required module enabled flag WAS being used for LOD enabled...
						CurrLOD->bEnabled = CurrModule->bEnabled;

						// Take the bEnabled out of the comparison... but only for Required modules!
						CurrModule->bEnabled = HighModule->bEnabled;
						if (HighModule->IsIdentical_Deprecated(CurrModule))
						{
							HighModule->LODValidity |= (1 << LODIndex);
							CurrLOD->RequiredModule = HighLOD->RequiredModule;
						}
						else
						{
							CurrModule->LODValidity |= (1 << LODIndex);
						}

						// Spawn
						check(HighLOD->SpawnModule);
						check(CurrLOD->SpawnModule);

						HighModule = HighLOD->SpawnModule;
						CurrModule = CurrLOD->SpawnModule;

						HighModule->LODValidity |= (1 << HighLODIndex);
						if (HighModule->IsIdentical_Deprecated(CurrModule))
						{
							HighModule->LODValidity |= (1 << LODIndex);
							CurrLOD->SpawnModule = HighLOD->SpawnModule;
						}
						else
						{
							CurrModule->LODValidity |= (1 << LODIndex);
						}

						// Remaining modules
						for (INT ModuleIndex = 0; ModuleIndex < HighLOD->Modules.Num(); ModuleIndex++)
						{
							HighModule = HighLOD->Modules(ModuleIndex);
							CurrModule = CurrLOD->Modules(ModuleIndex);

							HighModule->LODValidity |= (1 << HighLODIndex);
							if (HighModule->IsIdentical_Deprecated(CurrModule))
							{
								HighModule->LODValidity |= (1 << LODIndex);
								CurrLOD->Modules(ModuleIndex) = HighModule;
							}
							else
							{
								CurrModule->LODValidity |= (1 << LODIndex);
							}
						}

						HighLOD = CurrLOD;
						HighLODIndex = LODIndex;
					}
				}
			}
			else
			{
				for (INT LODIndex = 0; LODIndex < LODLevels.Num(); LODIndex++)
				{
					UParticleLODLevel* CurrLOD = LODLevels(LODIndex);
					check(CurrLOD);

					UParticleModule* CurrModule;

					// Type data
					if (CurrLOD->TypeDataModule)
					{
						CurrModule = CurrLOD->TypeDataModule;
						CurrModule->LODValidity |= (1 << LODIndex);
					}

					// Spawn
					if (CurrLOD->SpawnModule)
					{
						CurrModule = CurrLOD->SpawnModule;
						CurrModule->LODValidity |= (1 << LODIndex);
					}

					// Remaining modules
					for (INT ModuleIndex = 0; ModuleIndex < CurrLOD->Modules.Num(); ModuleIndex++)
					{
						CurrModule = CurrLOD->Modules(ModuleIndex);
						CurrModule->LODValidity |= (1 << LODIndex);
					}
				}
			}
		}
	}

	// Fix up the TypeData modules...
	if (GetLinker() && (GetLinker()->Ver() < VER_PARTICLE_LOD_MODULE_TYPEDATA_FIXUP))
	{
		if (IsTemplate() == FALSE)
		{
			// Remove duplicate modules across LOD levels where possible...
			INT HighLODIndex = 0;
			UParticleLODLevel* HighLOD = LODLevels(HighLODIndex);
			if (HighLOD->IsTemplate() == FALSE)
			{
				// Update the bEnabled flag for the high LOD level...
				check(HighLOD->RequiredModule);
				for (INT LODIndex = 1; LODIndex < LODLevels.Num(); LODIndex++)
				{
					UParticleLODLevel* CurrLOD = LODLevels(LODIndex);
					check(CurrLOD);

					UParticleModule* HighModule;
					UParticleModule* CurrModule;

					// Type data
					if (HighLOD->TypeDataModule)
					{
						HighModule = HighLOD->TypeDataModule;
						CurrModule = CurrLOD->TypeDataModule;

						HighModule->LODValidity |= (1 << HighLODIndex);
						if (HighModule->IsIdentical_Deprecated(CurrModule))
						{
							HighModule->LODValidity |= (1 << LODIndex);
							CurrLOD->TypeDataModule = HighLOD->TypeDataModule;
						}
						else if (CurrModule == NULL)
						{
							HighModule->LODValidity |= (1 << LODIndex);
							CurrLOD->TypeDataModule = HighLOD->TypeDataModule;

							// Have to resave!
							MarkPackageDirty(TRUE);
						}
						else
						{
							CurrModule->LODValidity |= (1 << LODIndex);
						}
					}

					HighLOD = CurrLOD;
					HighLODIndex = LODIndex;
				}
			}
		}
	}

	if ((GIsEditor || GIsUCC) && (GetLinker() && (GetLinker()->Ver() < VER_EMITTER_LODVALIDITY_FIX2)))
	{
		// Fix up possible '0' validity modules...
		// Fix up invalid LODValidity flags...
		if (IsTemplate() == FALSE)
		{
			// For each LOD level, check the validity flags on the modules and
			// verify 'shared' modules are really shared...
			UParticleLODLevel* PrevLOD = NULL;
			UParticleLODLevel* CurrLOD = NULL;

			for (INT LODIndex = 0; LODIndex < LODLevels.Num(); LODIndex++)
			{
				CurrLOD = LODLevels(LODIndex);
				if (CurrLOD == NULL)
				{
					continue;
				}

				// Check the spawn module
				check(CurrLOD->SpawnModule);
				ParticleEmitterHelper_FixupModuleLODErrors(LODIndex, INDEX_SPAWNMODULE, this, CurrLOD->SpawnModule);

				// Check the required module
				check(CurrLOD->RequiredModule);
				ParticleEmitterHelper_FixupModuleLODErrors(LODIndex, INDEX_REQUIREDMODULE, this, CurrLOD->RequiredModule);

				// Check the type data module (if present)
				if (CurrLOD->TypeDataModule)
				{
					if (PrevLOD)
					{
						if (PrevLOD->TypeDataModule == NULL)
						{
							warnf(NAME_Log, TEXT("\tEmitter: Missing TDM in LOD %2d: %s"), PrevLOD->Level, *(GetPathName()));
						}

						if (PrevLOD->TypeDataModule->IsA(CurrLOD->TypeDataModule->GetClass()) == FALSE)
						{
							warnf(NAME_Log, TEXT("\tEmitter: Mismatched TDM in LOD %2d: %s"), PrevLOD->Level, *(GetPathName()));
						}
					}

					ParticleEmitterHelper_FixupModuleLODErrors(LODIndex, INDEX_TYPEDATAMODULE, this, CurrLOD->TypeDataModule);
				}
				else if (PrevLOD && PrevLOD->TypeDataModule)
				{
					warnf(NAME_Log, TEXT("\tEmitter: Missing TDM in LOD %2d: %s"), LODIndex, *(GetPathName()));
				}

				if (PrevLOD)
				{
					if (PrevLOD->Modules.Num() != CurrLOD->Modules.Num())
					{
						warnf(NAME_Log, TEXT("\tEmitter: Mismatched modules counts in LOD %2d: %s"), LODIndex, *(GetPathName()));
					}
				}

				// Check the remaining modules
				for (INT ModuleIndex = 0; ModuleIndex < CurrLOD->Modules.Num(); ModuleIndex++)
				{
					UParticleModule* CurrModule = CurrLOD->Modules(ModuleIndex);
					if (PrevLOD)
					{
						if (PrevLOD->Modules.Num() <= ModuleIndex)
						{
							warnf(NAME_Log, TEXT("\tEmitter: Missing module %2d in LOD %2d: %s"), ModuleIndex, PrevLOD->Level, *(GetPathName()));
						}
					}
					ParticleEmitterHelper_FixupModuleLODErrors(LODIndex, ModuleIndex, this, CurrModule);
				}

				PrevLOD = CurrLOD;
			}
		}
	}

	ConvertedModules = TRUE;

	// this will look at all of the emitters and then remove ones that some how have become NULL (e.g. from a removal of an Emitter where content
	// is still referencing it)
	for (INT LODIndex = 0; LODIndex < LODLevels.Num(); LODIndex++)
	{
		UParticleLODLevel* LODLevel = LODLevels(LODIndex);
		if (LODLevel)
		{
			for (INT ModuleIndex = LODLevel->Modules.Num()-1; ModuleIndex >= 0; ModuleIndex--)
			{
				UParticleModule* ParticleModule = LODLevel->Modules(ModuleIndex);
				if( ParticleModule == NULL )
				{
					LODLevel->Modules.Remove(ModuleIndex);
					MarkPackageDirty( TRUE );
				}
			}
		}
	}


	UObject* MyOuter = GetOuter();
	UParticleSystem* PSysOuter = Cast<UParticleSystem>(MyOuter);
	UBOOL bRegenDup = FALSE;
	if (PSysOuter)
	{
		bRegenDup = PSysOuter->bRegenerateLODDuplicate;
	}

#if WITH_EDITORONLY_DATA
	if ((GIsEditor || GIsUCC) && (GetLinker() && (GetLinker()->Ver() < VER_FIXING_PARTICLE_EMITTEREDITORCOLOR)))
	{
		// Fix for 'missing' alpha value
		EmitterEditorColor = FColor::MakeRandomColor();
		EmitterEditorColor.A = 255;
	}
#endif // WITH_EDITORONLY_DATA

#if !UE3_RETAIL_TD
	MediumDetailSpawnRateScale = Clamp<FLOAT>(MediumDetailSpawnRateScale, 0.0f, 1.0f);
#endif

	UpdateModuleLists();
}

FLOAT UParticleEmitter::GetMaxLifespan(FLOAT InComponentDelay)
{
	FLOAT MaxLifespan = 0.0f;
	for (INT LODIdx = 0; LODIdx < LODLevels.Num(); LODIdx++)
	{
		UParticleLODLevel* LODLevel = LODLevels(LODIdx);
		if (LODLevel != NULL)
		{
			UParticleModuleRequired* RequiredModule = LODLevel->RequiredModule;
			check(RequiredModule != NULL);

			// This is an over-estimation as we are not checking the 'delay first time only' field, etc.
			FLOAT DurationTime = (InComponentDelay + RequiredModule->EmitterDelay + RequiredModule->EmitterDuration) * RequiredModule->EmitterLoops;
			if (DurationTime == 0.0f)
			{
				// Infinitely looping emitter...
				return 0.0f;
			}

			FLOAT Lifetime = 0.0f;
			// Find all the lifetime modules and sum up the total max lifetime
			for (INT ModuleIdx = 0; ModuleIdx < LODLevel->Modules.Num(); ModuleIdx++)
			{
				UParticleModuleLifetime* LifetimeModule = Cast<UParticleModuleLifetime>(LODLevel->Modules(ModuleIdx));
				if (LifetimeModule != NULL)
				{
					Lifetime += LifetimeModule->GetMaxLifetime();
				}
			}

			if (Lifetime == 0.0f)
			{
				// If the lifetime is zero, that is an infinite particle... system will never die.
				return 0.0f;
			}

			// The longest time for this LODLevel will be the DurationTime + the max lifetime of
			// a single particle (assumed spawned on the last frame of the duration)
			MaxLifespan = Max<FLOAT>(MaxLifespan, DurationTime + Lifetime);
		}
	}
	return MaxLifespan;
}

void UParticleEmitter::PreEditChange(UProperty* PropertyThatWillChange)
{
	Super::PreEditChange(PropertyThatWillChange);
}

void UParticleEmitter::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	check(GIsEditor);

	// Reset the peak active particle counts.
	// This could check for changes to SpawnRate and Burst and only reset then,
	// but since we reset the particle system after any edited property, it
	// may as well just autoreset the peak counts.
	for (INT LODIndex = 0; LODIndex < LODLevels.Num(); LODIndex++)
	{
		UParticleLODLevel* LODLevel = LODLevels(LODIndex);
		if (LODLevel)
		{
			LODLevel->PeakActiveParticles	= 1;
		}
	}

	UpdateModuleLists();

	for (TObjectIterator<UParticleSystemComponent> It;It;++It)
	{
		if (It->Template)
		{
			INT i;

			for (i=0; i<It->Template->Emitters.Num(); i++)
			{
				if (It->Template->Emitters(i) == this)
				{
					It->UpdateInstances();
				}
			}
		}
	}

	Super::PostEditChangeProperty(PropertyChangedEvent);

	if (CalculateMaxActiveParticleCount() == FALSE)
	{
		//
	}

#if !UE3_RETAIL_TD
	MediumDetailSpawnRateScale = Clamp<FLOAT>(MediumDetailSpawnRateScale, 0.0f, 1.0f);
#endif
}

void UParticleEmitter::SetEmitterName(FName Name)
{
	EmitterName = Name;
}

FName& UParticleEmitter::GetEmitterName()
{
	return EmitterName;
}

void UParticleEmitter::SetLODCount(INT LODCount)
{
	//
}

void UParticleEmitter::AddEmitterCurvesToEditor(UInterpCurveEdSetup* EdSetup)
{
	debugf(TEXT("UParticleEmitter::AddEmitterCurvesToEditor> Should no longer be called..."));
	return;
}

void UParticleEmitter::RemoveEmitterCurvesFromEditor(UInterpCurveEdSetup* EdSetup)
{
	for (INT LODIndex = 0; LODIndex < LODLevels.Num(); LODIndex++)
	{
		UParticleLODLevel* LODLevel = LODLevels(LODIndex);
		// Remove the typedata curves...
		if (LODLevel->TypeDataModule && LODLevel->TypeDataModule->IsDisplayedInCurveEd(EdSetup))
		{
			LODLevel->TypeDataModule->RemoveModuleCurvesFromEditor(EdSetup);
		}

		// Remove the spawn module curves...
		if (LODLevel->SpawnModule && LODLevel->SpawnModule->IsDisplayedInCurveEd(EdSetup))
		{
			LODLevel->SpawnModule->RemoveModuleCurvesFromEditor(EdSetup);
		}

		// Remove each modules curves as well.
		for (INT ii = 0; ii < LODLevel->Modules.Num(); ii++)
		{
			if (LODLevel->Modules(ii)->IsDisplayedInCurveEd(EdSetup))
			{
				// Remove it from the curve editor!
				LODLevel->Modules(ii)->RemoveModuleCurvesFromEditor(EdSetup);
			}
		}
	}
}

void UParticleEmitter::ChangeEditorColor(FColor& Color, UInterpCurveEdSetup* EdSetup)
{
#if WITH_EDITORONLY_DATA
	UParticleLODLevel* LODLevel = LODLevels(0);
	EmitterEditorColor = Color;
	for (INT TabIndex = 0; TabIndex < EdSetup->Tabs.Num(); TabIndex++)
	{
		FCurveEdTab*	Tab = &(EdSetup->Tabs(TabIndex));
		for (INT CurveIndex = 0; CurveIndex < Tab->Curves.Num(); CurveIndex++)
		{
			FCurveEdEntry* Entry	= &(Tab->Curves(CurveIndex));
			if (LODLevel->SpawnModule->Rate.Distribution == Entry->CurveObject)
			{
				Entry->CurveColor	= Color;
			}
		}
	}
#endif // WITH_EDITORONLY_DATA
}

void UParticleEmitter::AutoPopulateInstanceProperties(UParticleSystemComponent* PSysComp)
{
	for (INT LODIndex = 0; LODIndex < LODLevels.Num(); LODIndex++)
	{
		UParticleLODLevel* LODLevel	= LODLevels(LODIndex);
		for (INT ModuleIndex = 0; ModuleIndex < LODLevel->Modules.Num(); ModuleIndex++)
		{
			UParticleModule* Module = LODLevel->Modules(ModuleIndex);
			Module->AutoPopulateInstanceProperties(PSysComp);
		}
	}
}

/** CreateLODLevel
 *	Creates the given LOD level.
 *	Intended for editor-time usage.
 *	Assumes that the given LODLevel will be in the [0..100] range.
 *
 *	@return The index of the created LOD level
 */
INT UParticleEmitter::CreateLODLevel(INT LODLevel, UBOOL bGenerateModuleData)
{
	INT					LevelIndex		= -1;
	UParticleLODLevel*	CreatedLODLevel	= NULL;

	if (LODLevels.Num() == 0)
	{
		LODLevel = 0;
	}

	// Is the requested index outside a viable range?
	if ((LODLevel < 0) || (LODLevel > LODLevels.Num()))
	{
		return -1;
	}

	// NextHighestLODLevel is the one that will be 'copied'
	UParticleLODLevel*	NextHighestLODLevel	= NULL;
	INT NextHighIndex = -1;
	// NextLowestLODLevel is the one (and all ones lower than it) that will have their LOD indices updated
	UParticleLODLevel*	NextLowestLODLevel	= NULL;
	INT NextLowIndex = -1;

	// Grab the two surrounding LOD levels...
	if (LODLevel == 0)
	{
		// It is being added at the front of the list... (highest)
		if (LODLevels.Num() > 0)
		{
			NextHighestLODLevel = LODLevels(0);
			NextHighIndex = 0;
			NextLowestLODLevel = NextHighestLODLevel;
			NextLowIndex = 0;
		}
	}
	else
	if (LODLevel > 0)
	{
		NextHighestLODLevel = LODLevels(LODLevel - 1);
		NextHighIndex = LODLevel - 1;
		if (LODLevel < LODLevels.Num())
		{
			NextLowestLODLevel = LODLevels(LODLevel);
			NextLowIndex = LODLevel;
		}
	}

	// Update the LODLevel index for the lower levels and
	// offset the LOD validity flags for the modules...
	if (NextLowestLODLevel)
	{
		for (INT LowIndex = LODLevels.Num() - 1; LowIndex >= NextLowIndex; LowIndex--)
		{
			UParticleLODLevel* LowRemapLevel = LODLevels(LowIndex);
			if (LowRemapLevel)
			{
				LowRemapLevel->SetLevelIndex(LowIndex + 1);
			}
		}
	}

	// Create a ParticleLODLevel
	CreatedLODLevel = ConstructObject<UParticleLODLevel>(UParticleLODLevel::StaticClass(), this);
	check(CreatedLODLevel);

	CreatedLODLevel->Level = LODLevel;
	CreatedLODLevel->bEnabled = TRUE;
	CreatedLODLevel->ConvertedModules = TRUE;
	CreatedLODLevel->PeakActiveParticles = 0;

	// Determine where to place it...
	if (LODLevels.Num() == 0)
	{
		LODLevels.InsertZeroed(0, 1);
		LODLevels(0) = CreatedLODLevel;
		CreatedLODLevel->Level	= 0;
	}
	else
	{
		LODLevels.InsertZeroed(LODLevel, 1);
		LODLevels(LODLevel) = CreatedLODLevel;
		CreatedLODLevel->Level = LODLevel;
	}

	if (NextHighestLODLevel)
	{
		// Generate from the higher LOD level
		if (CreatedLODLevel->GenerateFromLODLevel(NextHighestLODLevel, 100.0, bGenerateModuleData) == FALSE)
		{
			warnf(TEXT("Failed to generate LOD level %d from level %d"), LODLevel, NextHighestLODLevel->Level);
		}
	}
	else
	{
		// Create the RequiredModule
		UParticleModuleRequired* RequiredModule	= ConstructObject<UParticleModuleRequired>(UParticleModuleRequired::StaticClass(), GetOuter());
		check(RequiredModule);
		RequiredModule->SetToSensibleDefaults(this);
		CreatedLODLevel->RequiredModule	= RequiredModule;

		// The SpawnRate for the required module
		RequiredModule->bUseLocalSpace			= FALSE;
		RequiredModule->bKillOnDeactivate		= FALSE;
		RequiredModule->bKillOnCompleted		= FALSE;
		RequiredModule->EmitterDuration			= 1.0f;
		RequiredModule->EmitterLoops			= 0;
		RequiredModule->ParticleBurstMethod		= EPBM_Instant;
#if WITH_EDITORONLY_DATA
		RequiredModule->ModuleEditorColor		= FColor::MakeRandomColor();
#endif // WITH_EDITORONLY_DATA
		RequiredModule->InterpolationMethod		= PSUVIM_None;
		RequiredModule->SubImages_Horizontal	= 1;
		RequiredModule->SubImages_Vertical		= 1;
		RequiredModule->bScaleUV				= FALSE;
		RequiredModule->RandomImageTime			= 0.0f;
		RequiredModule->RandomImageChanges		= 0;
		RequiredModule->bDirectUV				= FALSE;
		RequiredModule->bEnabled				= TRUE;

		RequiredModule->LODValidity = (1 << LODLevel);

		// There must be a spawn module as well...
		UParticleModuleSpawn* SpawnModule = ConstructObject<UParticleModuleSpawn>(UParticleModuleSpawn::StaticClass(), GetOuter());
		check(SpawnModule);
		CreatedLODLevel->SpawnModule = SpawnModule;
		SpawnModule->LODValidity = (1 << LODLevel);
		UDistributionFloatConstant* ConstantSpawn	= Cast<UDistributionFloatConstant>(SpawnModule->Rate.Distribution);
		ConstantSpawn->Constant					= 10;
		ConstantSpawn->bIsDirty					= TRUE;
		SpawnModule->BurstList.Empty();

		// Copy the TypeData module
		CreatedLODLevel->TypeDataModule			= NULL;
	}

	LevelIndex	= CreatedLODLevel->Level;

	MarkPackageDirty();

	return LevelIndex;
}

/** IsLODLevelValid
 *	Returns TRUE if the given LODLevel is one of the array entries.
 *	Intended for editor-time usage.
 *	Assumes that the given LODLevel will be in the [0..(NumLODLevels - 1)] range.
 *
 *	@return FALSE if the requested LODLevel is not valid.
 *			TRUE if the requested LODLevel is valid.
 */
UBOOL UParticleEmitter::IsLODLevelValid(INT LODLevel)
{
	for (INT LODIndex = 0; LODIndex < LODLevels.Num(); LODIndex++)
	{
		UParticleLODLevel* CheckLODLevel	= LODLevels(LODIndex);
		if (CheckLODLevel->Level == LODLevel)
		{
			return TRUE;
		}
	}

	return FALSE;
}

/**
 * This will update the LOD of the particle in the editor.
 *
 * @see GetCurrentLODLevel(FParticleEmitterInstance* Instance)
 **/
#if !UE3_RETAIL_TD
extern UBOOL GbEnableEditorPSysRealtimeLOD;
#endif

void UParticleEmitter::EditorUpdateCurrentLOD(FParticleEmitterInstance* Instance)
{
#if UE3_RETAIL_TD
	UParticleLODLevel* Current = LODLevels(0);
	if (Instance->Component && Instance->Component->Template)
	{
		const INT Desired = Instance->Component->Template->EditorLODSetting;
		for (INT Index = 0; Index < LODLevels.Num(); ++Index)
		{
			if (LODLevels(Index)->Level == Desired)
			{
				Current = LODLevels(Index);
				break;
			}
		}
	}
	Instance->CurrentLODLevel = Current;
	Instance->CurrentLODLevelIndex = Current->Level;
	Instance->EmitterDuration = Instance->EmitterDurations(Current->Level);
#elif WITH_EDITORONLY_DATA
	UParticleLODLevel*	CurrentLODLevel	= NULL;
	UParticleLODLevel*	Higher			= NULL;

	INT SetLODLevel = -1;
	if (Instance->Component && Instance->Component->Template)
	{
		INT DesiredLODLevel = Instance->Component->Template->EditorLODSetting;
		if (GIsEditor && GbEnableEditorPSysRealtimeLOD)
		{
			DesiredLODLevel = Instance->Component->GetCurrentLODIndex();
		}

		for (INT LevelIndex = 0; LevelIndex < LODLevels.Num(); LevelIndex++)
		{
			Higher	= LODLevels(LevelIndex);
			if (Higher && (Higher->Level == DesiredLODLevel))
			{
				SetLODLevel = LevelIndex;
				break;
			}
		}
	}

	if (SetLODLevel == -1)
	{
		SetLODLevel = 0;
	}
	Instance->SetCurrentLODIndex(SetLODLevel, FALSE);
#endif // WITH_EDITORONLY_DATA
}


/** GetLODLevel
 *	Returns the given LODLevel. Intended for game-time usage.
 *	Assumes that the given LODLevel will be in the [0..# LOD levels] range.
 *
 *	@param	LODLevel - the requested LOD level in the range [0..# LOD levels].
 *
 *	@return NULL if the requested LODLevel is not valid.
 *			The pointer to the requested UParticleLODLevel if valid.
 */
UParticleLODLevel* UParticleEmitter::GetLODLevel(INT LODLevel)
{
	if (LODLevel >= LODLevels.Num())
	{
		return NULL;
	}

	return LODLevels(LODLevel);
}

/**
 *	Autogenerate the lowest LOD level...
 *
 *	@param	bDuplicateHighest	If TRUE, make the level an exact copy of the highest
 *
 *	@return	UBOOL				TRUE if successful, FALSE if not.
 */
UBOOL UParticleEmitter::AutogenerateLowestLODLevel(UBOOL bDuplicateHighest)
{
	// Didn't find it?
	if (LODLevels.Num() == 1)
	{
		// We need to generate it...
		LODLevels.InsertZeroed(1, 1);
		UParticleLODLevel* LODLevel = ConstructObject<UParticleLODLevel>(UParticleLODLevel::StaticClass(), this);
		check(LODLevel);
		LODLevels(1)					= LODLevel;
		LODLevel->Level					= 1;
		LODLevel->ConvertedModules		= TRUE;
		LODLevel->PeakActiveParticles	= 0;

		// Grab LODLevel 0 for creation
		UParticleLODLevel* SourceLODLevel	= LODLevels(0);

		LODLevel->bEnabled				= SourceLODLevel->bEnabled;

		FLOAT Percentage	= 10.0f;
		if (SourceLODLevel->TypeDataModule)
		{
			UParticleModuleTypeDataTrail2*	Trail2TD	= Cast<UParticleModuleTypeDataTrail2>(SourceLODLevel->TypeDataModule);
			UParticleModuleTypeDataBeam2*	Beam2TD		= Cast<UParticleModuleTypeDataBeam2>(SourceLODLevel->TypeDataModule);

			if (Trail2TD || Beam2TD)
			{
				// For now, don't support LOD on beams and trails
				Percentage	= 100.0f;
			}
		}

		if (bDuplicateHighest == TRUE)
		{
			Percentage = 100.0f;
		}

		if (LODLevel->GenerateFromLODLevel(SourceLODLevel, Percentage) == FALSE)
		{
			warnf(TEXT("Failed to generate LOD level %d from LOD level 0"), 1);
			return FALSE;
		}

		MarkPackageDirty();
		return TRUE;
	}

	return TRUE;
}

/**
 *	CalculateMaxActiveParticleCount
 *	Determine the maximum active particles that could occur with this emitter.
 *	This is to avoid reallocation during the life of the emitter.
 *
 *	@return	TRUE	if the number was determined
 *			FALSE	if the number could not be determined
 */
UBOOL UParticleEmitter::CalculateMaxActiveParticleCount()
{
	INT	CurrMaxAPC = 0;

	INT MaxCount = 0;

	for (INT LODIndex = 0; LODIndex < LODLevels.Num(); LODIndex++)
	{
		UParticleLODLevel* LODLevel = LODLevels(LODIndex);
		if (LODLevel && LODLevel->bEnabled)
		{
			UBOOL bForceMaxCount = FALSE;
			// Check for beams or trails
			if ((LODLevel->Level == 0) && (LODLevel->TypeDataModule != NULL))
			{
				UParticleModuleTypeDataBeam2* BeamTD = Cast<UParticleModuleTypeDataBeam2>(LODLevel->TypeDataModule);
				UParticleModuleTypeDataTrail2* TrailTD = Cast<UParticleModuleTypeDataTrail2>(LODLevel->TypeDataModule);
				if (BeamTD || TrailTD)
				{
					if (BeamTD)
					{
						bForceMaxCount = TRUE;
						MaxCount = BeamTD->MaxBeamCount + 2;
					}
					if (TrailTD)
					{
						for (INT ModuleIdx = 0; ModuleIdx < LODLevel->Modules.Num(); ModuleIdx++)
						{
							bForceMaxCount |= (Cast<UParticleModuleSpawnPerUnit>(LODLevel->Modules(ModuleIdx)) != NULL);
						}
						MaxCount = TrailTD->MaxTrailCount * 100; //(TrailTD->MaxTrailCount * TrailTD->MaxParticleInTrailCount) + 2;
					}
				}
			}

			INT LODMaxAPC = LODLevel->CalculateMaxActiveParticleCount();
			if (bForceMaxCount == TRUE)
			{
				LODLevel->PeakActiveParticles = MaxCount;
				LODMaxAPC = MaxCount;
			}

			if (LODMaxAPC > CurrMaxAPC)
			{
				if (LODIndex > 0)
				{
					// Check for a ridiculous difference in counts...
					if ((CurrMaxAPC > 0) && (LODMaxAPC / CurrMaxAPC) > 2)
					{
						debugfSlow(TEXT("MaxActiveParticleCount Discrepancy?\n\tLOD %2d, Emitter %16s"), LODIndex, *GetName());
					}
				}
				CurrMaxAPC = LODMaxAPC;
			}
		}
	}

#if WITH_EDITOR
	if ((GIsEditor == TRUE) && (CurrMaxAPC > 500))
	{
		//@todo. Added an option to the emitter to disable this warning - for
		// the RARE cases where it is really required to render that many.
		warnf(TEXT("MaxCount = %4d for Emitter %s (%s)"),
			CurrMaxAPC, *(GetName()), GetOuter() ? *(GetOuter()->GetPathName()) : TEXT("????"));
	}
#endif
	return TRUE;
}

/**
 *	Retrieve the parameters associated with this particle system.
 *
 *	@param	ParticleSysParamList	The list of FParticleSysParams used in the system
 *	@param	ParticleParameterList	The list of ParticleParameter distributions used in the system
 */
void UParticleEmitter::GetParametersUtilized(TArray<FString>& ParticleSysParamList,
											 TArray<FString>& ParticleParameterList)
{
	// Clear the lists
	ParticleSysParamList.Empty();
	ParticleParameterList.Empty();

	TArray<UParticleModule*> ProcessedModules;
	ProcessedModules.Empty();

	for (INT LODIndex = 0; LODIndex < LODLevels.Num(); LODIndex++)
	{
		UParticleLODLevel* LODLevel = LODLevels(LODIndex);
		if (LODLevel)
		{
			INT FindIndex;
			// Grab that parameters from each module...
			check(LODLevel->RequiredModule);
			if (ProcessedModules.FindItem(LODLevel->RequiredModule, FindIndex) == FALSE)
			{
				LODLevel->RequiredModule->GetParticleSysParamsUtilized(ParticleSysParamList);
				LODLevel->RequiredModule->GetParticleParametersUtilized(ParticleParameterList);
				ProcessedModules.AddUniqueItem(LODLevel->RequiredModule);
			}

			check(LODLevel->SpawnModule);
			if (ProcessedModules.FindItem(LODLevel->SpawnModule, FindIndex) == FALSE)
			{
				LODLevel->SpawnModule->GetParticleSysParamsUtilized(ParticleSysParamList);
				LODLevel->SpawnModule->GetParticleParametersUtilized(ParticleParameterList);
				ProcessedModules.AddUniqueItem(LODLevel->SpawnModule);
			}

			if (LODLevel->TypeDataModule)
			{
				if (ProcessedModules.FindItem(LODLevel->TypeDataModule, FindIndex) == FALSE)
				{
					LODLevel->TypeDataModule->GetParticleSysParamsUtilized(ParticleSysParamList);
					LODLevel->TypeDataModule->GetParticleParametersUtilized(ParticleParameterList);
					ProcessedModules.AddUniqueItem(LODLevel->TypeDataModule);
				}
			}

			for (INT ModuleIndex = 0; ModuleIndex < LODLevel->Modules.Num(); ModuleIndex++)
			{
				UParticleModule* Module = LODLevel->Modules(ModuleIndex);
				if (Module)
				{
					if (ProcessedModules.FindItem(Module, FindIndex) == FALSE)
					{
						Module->GetParticleSysParamsUtilized(ParticleSysParamList);
						Module->GetParticleParametersUtilized(ParticleParameterList);
						ProcessedModules.AddUniqueItem(Module);
					}
				}
			}
		}
	}
}

/*-----------------------------------------------------------------------------
	UParticleSpriteEmitter implementation.
-----------------------------------------------------------------------------*/
void UParticleSpriteEmitter::PostLoad()
{
	Super::PostLoad();

	if (GIsUCCMake == TRUE)
	{
		return;
	}

	// Postload the materials
	for (INT LODIndex = 0; LODIndex < LODLevels.Num(); LODIndex++)
	{
		UParticleLODLevel* LODLevel = LODLevels(LODIndex);
		if (LODLevel)
		{
			UParticleModuleRequired* RequiredModule = LODLevel->RequiredModule;
			if (RequiredModule)
			{
				if (RequiredModule->Material)
				{
					RequiredModule->Material->ConditionalPostLoad();
				}
			}
		}
	}
}

void UParticleSpriteEmitter::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
}

#if UE3_RETAIL_TD
namespace
{
	const FLOAT DegreesToTurns = 1.0f / 360.0f;

	void ConvertAngularCurve(FCurveEdInterface& Curve)
	{
		for (INT Key = 0; Key < Curve.GetNumKeys(); ++Key)
		{
			for (INT CurveIndex = 0; CurveIndex < Curve.GetNumSubCurves(); ++CurveIndex)
			{
				FLOAT ArriveTangent;
				FLOAT LeaveTangent;
				Curve.GetTangents(CurveIndex, Key, ArriveTangent, LeaveTangent);
				Curve.SetKeyOut(CurveIndex, Key, Curve.GetKeyOut(CurveIndex, Key) * DegreesToTurns);
				Curve.SetTangents(CurveIndex, Key, ArriveTangent * DegreesToTurns, LeaveTangent * DegreesToTurns);
			}
		}
	}

	void ConvertAngularDistribution(UDistributionFloat* Distribution)
	{
		if (UDistributionFloatConstant* Constant = Cast<UDistributionFloatConstant>(Distribution))
		{
			Constant->Constant *= DegreesToTurns;
		}
		else if (UDistributionFloatUniform* Uniform = Cast<UDistributionFloatUniform>(Distribution))
		{
			Uniform->Min *= DegreesToTurns;
			Uniform->Max *= DegreesToTurns;
		}
		else if (UDistributionFloatConstantCurve* Curve = Cast<UDistributionFloatConstantCurve>(Distribution))
		{
			ConvertAngularCurve(*Curve);
		}
	}

	void ConvertAngularDistribution(UDistributionVector* Distribution)
	{
		if (UDistributionVectorConstant* Constant = Cast<UDistributionVectorConstant>(Distribution))
		{
			Constant->Constant *= DegreesToTurns;
		}
		else if (UDistributionVectorUniform* Uniform = Cast<UDistributionVectorUniform>(Distribution))
		{
			Uniform->Min *= DegreesToTurns;
			Uniform->Max *= DegreesToTurns;
		}
		else if (UDistributionVectorConstantCurve* Curve = Cast<UDistributionVectorConstantCurve>(Distribution))
		{
			ConvertAngularCurve(*Curve);
		}
	}

	void ConvertLegacyParticleRotation(UParticleEmitter& Emitter)
	{
		const INT ParticleRotationInTurnsVersion = 183;
		ULinkerLoad* Linker = Emitter.GetLinker();
		if (GIsGame || Emitter.ConvertedModules || !Linker || Linker->Ver() >= ParticleRotationInTurnsVersion)
		{
			return;
		}

		for (INT Index = 0; Index < Emitter.Modules.Num(); ++Index)
		{
			UParticleModule* Module = Emitter.Modules(Index);
			if (UParticleModuleRotation* Rotation = Cast<UParticleModuleRotation>(Module))
			{
				ConvertAngularDistribution(Rotation->StartRotation.Distribution);
			}
			else if (UParticleModuleMeshRotation* Rotation = Cast<UParticleModuleMeshRotation>(Module))
			{
				ConvertAngularDistribution(Rotation->StartRotation.Distribution);
			}
			else if (UParticleModuleMeshRotationRate* Rotation = Cast<UParticleModuleMeshRotationRate>(Module))
			{
				ConvertAngularDistribution(Rotation->StartRotationRate.Distribution);
			}
			else if (UParticleModuleRotationRate* Rotation = Cast<UParticleModuleRotationRate>(Module))
			{
				ConvertAngularDistribution(Rotation->StartRotationRate.Distribution);
			}
			else if (UParticleModuleRotationOverLifetime* Rotation = Cast<UParticleModuleRotationOverLifetime>(Module))
			{
				ConvertAngularDistribution(Rotation->RotationOverLife.Distribution);
			}
		}
	}
}
#endif

FParticleEmitterInstance* UParticleSpriteEmitter::CreateInstance(UParticleSystemComponent* InComponent)
{
#if UE3_RETAIL_TD
	if (LODLevels.Num() == 0)
	{
		return NULL;
	}

	ConvertLegacyParticleRotation(*this);

	UParticleLODLevel* LOD = LODLevels(0);
	FParticleEmitterInstance* Instance = NULL;
	if (LOD->TypeDataModule)
	{
		UParticleModuleTypeDataBase* TypeData = static_cast<UParticleModuleTypeDataBase*>(LOD->TypeDataModule);
		Instance = TypeData->CreateInstance(this, InComponent);
	}
	else if (LOD->RequiredModule->InterpolationMethod != PSUVIM_None)
	{
		Instance = new FParticleSpriteSubUVEmitterInstance();
		Instance->InitParameters(this, InComponent);
	}

	if (!Instance)
	{
		Instance = new FParticleSpriteEmitterInstance();
		Instance->InitParameters(this, InComponent);
	}
#else
	// If this emitter was cooked out or has no valid LOD levels don't create an instance for it.
	if ((bCookedOut == TRUE) || (LODLevels.Num() == 0))
	{
		return NULL;
	}

	FParticleEmitterInstance* Instance = 0;

	UParticleLODLevel* LODLevel	= GetLODLevel(0);
	check(LODLevel);

	if (LODLevel->TypeDataModule)
	{
		//@todo. This will NOT work for trails/beams!
		UParticleModuleTypeDataBase* TypeData = CastChecked<UParticleModuleTypeDataBase>(LODLevel->TypeDataModule);
		if (TypeData)
		{
			Instance = TypeData->CreateInstance(this, InComponent);
		}
	}
	else
	{
		if ((EParticleSubUVInterpMethod)(LODLevel->RequiredModule->InterpolationMethod) != PSUVIM_None)
		{
			check(InComponent);
			Instance = new FParticleSpriteSubUVEmitterInstance();
			check(Instance);
			Instance->InitParameters(this, InComponent);
		}
	}

	if (Instance == NULL)
	{
		check(InComponent);
		Instance = new FParticleSpriteEmitterInstance();
		check(Instance);
		Instance->InitParameters(this, InComponent);
	}

	check(Instance);
#endif

	Instance->CurrentLODLevelIndex	= 0;
	Instance->CurrentLODLevel		= LODLevels(Instance->CurrentLODLevelIndex);

	Instance->Init();
	return Instance;
}

// Sets up this sprite emitter with sensible defaults so we can see some particles as soon as its created.
void UParticleSpriteEmitter::SetToSensibleDefaults()
{
	PreEditChange(NULL);

	UParticleLODLevel* LODLevel = LODLevels(0);

	// Spawn rate
	LODLevel->SpawnModule->LODValidity = 1;
	UDistributionFloatConstant* SpawnRateDist = Cast<UDistributionFloatConstant>(LODLevel->SpawnModule->Rate.Distribution);
	if (SpawnRateDist)
	{
		SpawnRateDist->Constant = 20.f;
	}

	// Create basic set of modules

	// Lifetime module
	UParticleModuleLifetime* LifetimeModule = ConstructObject<UParticleModuleLifetime>(UParticleModuleLifetime::StaticClass(), GetOuter());
	UDistributionFloatUniform* LifetimeDist = Cast<UDistributionFloatUniform>(LifetimeModule->Lifetime.Distribution);
	if (LifetimeDist)
	{
		LifetimeDist->Min = 1.0f;
		LifetimeDist->Max = 1.0f;
		LifetimeDist->bIsDirty = TRUE;
	}
	LifetimeModule->LODValidity = 1;
	LODLevel->Modules.AddItem(LifetimeModule);

	// Size module
	UParticleModuleSize* SizeModule = ConstructObject<UParticleModuleSize>(UParticleModuleSize::StaticClass(), GetOuter());
	UDistributionVectorUniform* SizeDist = Cast<UDistributionVectorUniform>(SizeModule->StartSize.Distribution);
	if (SizeDist)
	{
		SizeDist->Min = FVector(25.f, 25.f, 25.f);
		SizeDist->Max = FVector(25.f, 25.f, 25.f);
		SizeDist->bIsDirty = TRUE;
	}
	SizeModule->LODValidity = 1;
	LODLevel->Modules.AddItem(SizeModule);

	// Initial velocity module
	UParticleModuleVelocity* VelModule = ConstructObject<UParticleModuleVelocity>(UParticleModuleVelocity::StaticClass(), GetOuter());
	UDistributionVectorUniform* VelDist = Cast<UDistributionVectorUniform>(VelModule->StartVelocity.Distribution);
	if (VelDist)
	{
		VelDist->Min = FVector(-10.f, -10.f, 50.f);
		VelDist->Max = FVector(10.f, 10.f, 100.f);
		VelDist->bIsDirty = TRUE;
	}
	VelModule->LODValidity = 1;
	LODLevel->Modules.AddItem(VelModule);

	// Color over life module
	UParticleModuleColorOverLife* ColorModule = ConstructObject<UParticleModuleColorOverLife>(UParticleModuleColorOverLife::StaticClass(), GetOuter());
	UDistributionVectorConstantCurve* ColorCurveDist = Cast<UDistributionVectorConstantCurve>(ColorModule->ColorOverLife.Distribution);
	if (ColorCurveDist)
	{
		// Add two points, one at time 0.0f and one at 1.0f
		for (INT Key = 0; Key < 2; Key++)
		{
			INT	KeyIndex = ColorCurveDist->CreateNewKey(Key * 1.0f);
			for (INT SubIndex = 0; SubIndex < 3; SubIndex++)
			{
				ColorCurveDist->SetKeyOut(SubIndex, KeyIndex, 1.0f);
			}
		}
		ColorCurveDist->bIsDirty = TRUE;
	}
	ColorModule->AlphaOverLife.Distribution = Cast<UDistributionFloatConstantCurve>(StaticConstructObject(UDistributionFloatConstantCurve::StaticClass(), ColorModule));
	UDistributionFloatConstantCurve* AlphaCurveDist = Cast<UDistributionFloatConstantCurve>(ColorModule->AlphaOverLife.Distribution);
	if (AlphaCurveDist)
	{
		// Add two points, one at time 0.0f and one at 1.0f
		for (INT Key = 0; Key < 2; Key++)
		{
			INT	KeyIndex = AlphaCurveDist->CreateNewKey(Key * 1.0f);
			if (Key == 0)
			{
				AlphaCurveDist->SetKeyOut(0, KeyIndex, 1.0f);
			}
			else
			{
				AlphaCurveDist->SetKeyOut(0, KeyIndex, 0.0f);
			}
		}
		AlphaCurveDist->bIsDirty = TRUE;
	}
	ColorModule->LODValidity = 1;
	LODLevel->Modules.AddItem(ColorModule);

	PostEditChange();
}

#if UE3_RETAIL_TD
namespace UE3::RetailEngine
{
	UClass* StaticClassParticleEmitter()
	{
		return UParticleEmitter::StaticClass();
	}

	UClass* StaticClassParticleSpriteEmitter()
	{
		return UParticleSpriteEmitter::StaticClass();
	}
}
#endif
