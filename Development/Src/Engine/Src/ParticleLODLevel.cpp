/*=============================================================================
    Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineParticleClasses.h"
#include "EngineMaterialClasses.h"

IMPLEMENT_CLASS(UParticleLODLevel);

/*-----------------------------------------------------------------------------
	UParticleLODLevel implementation.
-----------------------------------------------------------------------------*/
void UParticleLODLevel::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
}

void UParticleLODLevel::PostLoad()
{
	Super::PostLoad();

#if WITH_EDITORONLY_DATA
	ULinkerLoad* LODLinkerLoad = GetLinker();
	if (LODLinkerLoad && (LODLinkerLoad->Ver() < VER_PARTICLE_SPAWN_AND_BURST_MOVE))
	{
		ConvertToSpawnModule();
	}
	
	if (LODLinkerLoad && (LODLinkerLoad->Ver() < VER_PARTICLE_LOD_DIST_FIXUP))
	{
		// Fix-up the distributions...
		if (RequiredModule->SpawnRate.Distribution)
		{
			UObject* DArchetype = RequiredModule->SpawnRate.Distribution->GetArchetype();
			while (DArchetype && (DArchetype->IsTemplate() == FALSE))
			{
				DArchetype = DArchetype->GetArchetype();
			}

			if (DArchetype)
			{
				if (DArchetype != RequiredModule->SpawnRate.Distribution->GetArchetype())
				{
					RequiredModule->SpawnRate.Distribution->SetArchetype(DArchetype);
					MarkPackageDirty();
				}
			}
			else
			{
				warnf(TEXT("Unable to find valid archetype for RequiredModule"));
			}
		}

		if (SpawnModule)
		{
			if (SpawnModule->Rate.Distribution)
			{
				UObject* DArchetype = SpawnModule->Rate.Distribution->GetArchetype();
				while (DArchetype && (DArchetype->IsTemplate() == FALSE))
				{
					DArchetype = DArchetype->GetArchetype();
				}

				if (DArchetype)
				{
					if (DArchetype != SpawnModule->Rate.Distribution->GetArchetype())
					{
						SpawnModule->Rate.Distribution->SetArchetype(DArchetype);
						MarkPackageDirty();
					}
				}
				else
				{
					warnf(TEXT("Unable to find valid archetype for SpawnModule"));
				}
			}
		}
	}

	checkf(SpawnModule, TEXT("Missing spawn module on %s (%s)"), *(GetPathName()), 
		(GetOuter() ? (GetOuter()->GetOuter() ? *(GetOuter()->GetOuter()->GetPathName()) : *(GetOuter()->GetPathName())) : TEXT("???")));
	if (LODLinkerLoad && (LODLinkerLoad->Ver() < VER_PARTICLE_BURST_LIST_ZERO))
	{
		for (INT BurstIndex = 0; BurstIndex < SpawnModule->BurstList.Num(); BurstIndex++)
		{
			if (SpawnModule->BurstList(BurstIndex).CountLow == 0)
			{
				SpawnModule->BurstList(BurstIndex).CountLow = -1;
				MarkPackageDirty();
			}
		}
	}

#if !UE3_RETAIL_TD
	if (LODLinkerLoad && (LODLinkerLoad->Ver() < VER_RIBBON_EMITTERS_SPAWNRATE))
	{
		// need to make sure existing ribbons disable processing of spawn rate
		UParticleModuleTypeDataRibbon* RibbonTypeData = Cast<UParticleModuleTypeDataRibbon>(TypeDataModule);
		if (RibbonTypeData)
		{
			// See if there are any spawn per unit modules in this LOD...
			for (INT ModuleIdx = 0; ModuleIdx < Modules.Num(); ModuleIdx++)
			{
				UParticleModuleSpawnPerUnit* SpawnPerUnitModule = Cast<UParticleModuleSpawnPerUnit>(Modules(ModuleIdx));
				if (SpawnPerUnitModule)
				{
					SpawnPerUnitModule->bProcessSpawnRate = FALSE;
					SpawnPerUnitModule->bProcessBurstList = FALSE;
				}
			}
		}
	}
#endif
#endif // WITH_EDITORONLY_DATA

#if !UE3_RETAIL_TD
	// Fix up emitters that have bEnabled flag set incorrectly
	if (RequiredModule)
	{
		RequiredModule->ConditionalPostLoad();
		if (RequiredModule->bEnabled != bEnabled)
		{
			RequiredModule->bEnabled = bEnabled;
		}
	}
#endif

}

void UParticleLODLevel::UpdateModuleLists()
{
	SpawningModules.Empty();
	SpawnModules.Empty();
	UpdateModules.Empty();
	OrbitModules.Empty();
#if !UE3_RETAIL_TD
	EventReceiverModules.Empty();
	EventGenerator = NULL;
#endif

	UParticleModule* Module;
	INT TypeDataModuleIndex = -1;

	for (INT i = 0; i < Modules.Num(); i++)
	{
		Module = Modules(i);
		if (!Module)
		{
			continue;
		}

		if (Module->bSpawnModule)
		{
			SpawnModules.AddItem(Module);
		}
#if UE3_RETAIL_TD
		if (Module->bUpdateModule)
#else
		if (Module->bUpdateModule || Module->bFinalUpdateModule)
#endif
		{
			UpdateModules.AddItem(Module);
		}

		if (Module->IsA(UParticleModuleTypeDataBase::StaticClass()))
		{
			TypeDataModule = Module;
			if (!Module->bSpawnModule && !Module->bUpdateModule)
			{
				// For now, remove it from the list and set it as the TypeDataModule
				TypeDataModuleIndex = i;
			}
		}
		else
		if (Module->IsA(UParticleModuleSpawnBase::StaticClass()))
		{
			UParticleModuleSpawnBase* SpawnBase = Cast<UParticleModuleSpawnBase>(Module);
			SpawningModules.AddItem(SpawnBase);
		}
		else
		if (Module->IsA(UParticleModuleOrbit::StaticClass()))
		{
			UParticleModuleOrbit* Orbit = Cast<UParticleModuleOrbit>(Module);
			OrbitModules.AddItem(Orbit);
		}
#if !UE3_RETAIL_TD
		else
		if (Module->IsA(UParticleModuleEventGenerator::StaticClass()))
		{
			EventGenerator = Cast<UParticleModuleEventGenerator>(Module);
		}
		else
		if (Module->IsA(UParticleModuleEventReceiverBase::StaticClass()))
		{
			UParticleModuleEventReceiverBase* Event = Cast<UParticleModuleEventReceiverBase>(Module);
			EventReceiverModules.AddItem(Event);
		}
#endif
	}

#if !UE3_RETAIL_TD
	if (EventGenerator)
	{
		// Force the event generator module to the top of the module stack...
		Modules.RemoveSingleItem(EventGenerator);
		Modules.InsertItem(EventGenerator, 0);
	}
#endif

	if (TypeDataModuleIndex != -1)
	{
		Modules.Remove(TypeDataModuleIndex);
	}

	if (TypeDataModule /**&& (Level == 0)**/)
	{
		UParticleModuleTypeDataMesh* MeshTD = Cast<UParticleModuleTypeDataMesh>(TypeDataModule);
		if (MeshTD)
		{
			if (MeshTD->Mesh)
			{
				if (MeshTD->Mesh->LODModels(0).Elements.Num())
				{
					UParticleSpriteEmitter* SpriteEmitter = Cast<UParticleSpriteEmitter>(GetOuter());
					if (SpriteEmitter && (MeshTD->bOverrideMaterial == FALSE))
					{
						FStaticMeshElement&	Element = MeshTD->Mesh->LODModels(0).Elements(0);
						if (Element.Material)
						{
							RequiredModule->Material = Element.Material;
						}
					}
				}
			}
		}
	}
}

/**
 */
UBOOL UParticleLODLevel::GenerateFromLODLevel(UParticleLODLevel* SourceLODLevel, FLOAT Percentage, UBOOL bGenerateModuleData)
{
	// See if there are already modules in place
	if (Modules.Num() > 0)
	{
		debugf(TEXT("ERROR? - GenerateFromLODLevel - modules already present!"));
		return FALSE;
	}

	UBOOL	bResult	= TRUE;

	// Allocate slots in the array...
	Modules.InsertZeroed(0, SourceLODLevel->Modules.Num());

	// Set the enabled flag
	bEnabled = SourceLODLevel->bEnabled;

	// Set up for undo/redo!
	SetFlags(RF_Transactional);

	// Required module...
	RequiredModule = CastChecked<UParticleModuleRequired>(
		SourceLODLevel->RequiredModule->GenerateLODModule(SourceLODLevel, this, Percentage, bGenerateModuleData));

	// Spawn module...
	SpawnModule = CastChecked<UParticleModuleSpawn>(
		SourceLODLevel->SpawnModule->GenerateLODModule(SourceLODLevel, this, Percentage, bGenerateModuleData));

	// TypeData module, if present...
	if (SourceLODLevel->TypeDataModule)
	{
		TypeDataModule = SourceLODLevel->TypeDataModule->GenerateLODModule(SourceLODLevel, this, Percentage, bGenerateModuleData);
	}

	// The remaining modules...
	for (INT ModuleIndex = 0; ModuleIndex < SourceLODLevel->Modules.Num(); ModuleIndex++)
	{
		if (SourceLODLevel->Modules(ModuleIndex))
		{
			Modules(ModuleIndex) = SourceLODLevel->Modules(ModuleIndex)->GenerateLODModule(SourceLODLevel, this, Percentage, bGenerateModuleData);
		}
		else
		{
			Modules(ModuleIndex) = NULL;
		}
	}

	return bResult;
}

/**
 *	CalculateMaxActiveParticleCount
 *	Determine the maximum active particles that could occur with this emitter.
 *	This is to avoid reallocation during the life of the emitter.
 *
 *	@return		The maximum active particle count for the LOD level.
 */
INT	UParticleLODLevel::CalculateMaxActiveParticleCount()
{
	check(RequiredModule != NULL);

	// Determine the lifetime for particles coming from the emitter
	FLOAT ParticleLifetime = 0.0f;
	FLOAT MaxSpawnRate = SpawnModule->GetEstimatedSpawnRate();
	INT MaxBurstCount = SpawnModule->GetMaximumBurstCount();
	for (INT ModuleIndex = 0; ModuleIndex < Modules.Num(); ModuleIndex++)
	{
		UParticleModuleLifetimeBase* LifetimeMod = Cast<UParticleModuleLifetimeBase>(Modules(ModuleIndex));
		if (LifetimeMod != NULL)
		{
			ParticleLifetime += LifetimeMod->GetMaxLifetime();
		}

		UParticleModuleSpawnBase* SpawnMod = Cast<UParticleModuleSpawnBase>(Modules(ModuleIndex));
		if (SpawnMod != NULL)
		{
			MaxSpawnRate += SpawnMod->GetEstimatedSpawnRate();
			MaxBurstCount += SpawnMod->GetMaximumBurstCount();
		}
	}

	// Determine the maximum duration for this particle system
	FLOAT MaxDuration = 0.0f;
	FLOAT TotalDuration = 0.0f;
	INT TotalLoops = 0;
	if (RequiredModule != NULL)
	{
		// We don't care about delay wrt spawning...
		MaxDuration = Max<FLOAT>(RequiredModule->EmitterDuration, RequiredModule->EmitterDurationLow);
		TotalLoops = RequiredModule->EmitterLoops;
		TotalDuration = MaxDuration * TotalLoops;
	}

	// Determine the max
	INT MaxAPC = 0;

	if (TotalDuration != 0.0f)
	{
		if (TotalLoops == 1)
		{
			// Special case for one loop... 
			if (ParticleLifetime < MaxDuration)
			{
				MaxAPC += appCeil(ParticleLifetime * MaxSpawnRate);
			}
			else
			{
				MaxAPC += appCeil(MaxDuration * MaxSpawnRate);
			}
			// Safety zone...
			MaxAPC += 1;
			// Add in the bursts...
			MaxAPC += MaxBurstCount;
		}
		else
		{
			if (ParticleLifetime < MaxDuration)
			{
				MaxAPC += appCeil(ParticleLifetime * MaxSpawnRate);
			}
			else
			{
				MaxAPC += (appCeil(appCeil(MaxDuration * MaxSpawnRate) * ParticleLifetime));
			}
			// Safety zone...
			MaxAPC += 1;
			// Add in the bursts...
			MaxAPC += MaxBurstCount;
			if (ParticleLifetime > MaxDuration)
			{
				MaxAPC += MaxBurstCount * appCeil(ParticleLifetime - MaxDuration);
			}
		}
	}
	else
	{
		// We are infinite looping... 
		// Single loop case is all we will worry about. Safer base estimate - but not ideal.
		if (ParticleLifetime < MaxDuration)
		{
			MaxAPC += appCeil(ParticleLifetime * appCeil(MaxSpawnRate));
		}
		else
		{
			if (ParticleLifetime != 0.0f)
			{
				if (ParticleLifetime <= MaxDuration)
				{
					MaxAPC += appCeil(MaxDuration * MaxSpawnRate);
				}
				else //if (ParticleLifetime > MaxDuration)
				{
					MaxAPC += appCeil(MaxDuration * MaxSpawnRate) * ParticleLifetime;
				}
			}
			else
			{
				// No lifetime, no duration...
				MaxAPC += appCeil(MaxSpawnRate);
			}
		}
		// Safety zone...
		MaxAPC += Max<INT>(appCeil(MaxSpawnRate * 0.032f), 2);
		// Burst
		MaxAPC += MaxBurstCount;
	}

	PeakActiveParticles = MaxAPC;

	return MaxAPC;
}

/**
 *	Update to the new SpawnModule method
 */
void UParticleLODLevel::ConvertToSpawnModule()
{
	// Move the required module SpawnRate and Burst information to a new SpawnModule.
	if (SpawnModule)
	{
//		warnf(TEXT("LOD Level already has a spawn module!"));
		return;
	}

	UParticleEmitter* EmitterOuter = CastChecked<UParticleEmitter>(GetOuter());
	SpawnModule = ConstructObject<UParticleModuleSpawn>(UParticleModuleSpawn::StaticClass(), EmitterOuter->GetOuter());
	check(SpawnModule);

	// First the SpawnRate...
	SpawnModule->Rate = RequiredModule->SpawnRate;

	UDistributionFloat* SourceDist = RequiredModule->SpawnRate.Distribution;
	if (SourceDist)
	{
		SpawnModule->Rate.Distribution = Cast<UDistributionFloat>(UObject::StaticDuplicateObject(SourceDist, SourceDist, SpawnModule, TEXT("None")));
		SpawnModule->Rate.Distribution->bIsDirty = TRUE;
	}

	// Now the burst list.
	INT BurstCount = RequiredModule->BurstList.Num();
	if (BurstCount > 0)
	{
		SpawnModule->BurstList.AddZeroed(BurstCount);
		for (INT BurstIndex = 0; BurstIndex < BurstCount; BurstIndex++)
		{
			SpawnModule->BurstList(BurstIndex).Count = RequiredModule->BurstList(BurstIndex).Count;
			SpawnModule->BurstList(BurstIndex).CountLow = RequiredModule->BurstList(BurstIndex).CountLow;
			SpawnModule->BurstList(BurstIndex).Time = RequiredModule->BurstList(BurstIndex).Time;
		}
	}

	MarkPackageDirty();
}

/**
 *	Return the index of the given module if it is contained in the LOD level
 */
INT UParticleLODLevel::GetModuleIndex(UParticleModule* InModule)
{
	if (InModule)
	{
		if (InModule == RequiredModule)
		{
			return INDEX_REQUIREDMODULE;
		}
		else if (InModule == SpawnModule)
		{
			return INDEX_SPAWNMODULE;
		}
		else if (InModule == TypeDataModule)
		{
			return INDEX_TYPEDATAMODULE;
		}
		else
		{
			for (INT ModuleIndex = 0; ModuleIndex < Modules.Num(); ModuleIndex++)
			{
				if (InModule == Modules(ModuleIndex))
				{
					return ModuleIndex;
				}
			}
		}
	}

	return INDEX_NONE;
}

/**
 *	Return the module at the given index if it is contained in the LOD level
 */
UParticleModule* UParticleLODLevel::GetModuleAtIndex(INT InIndex)
{
	// 'Normal' modules
	if (InIndex > INDEX_NONE)
	{
		if (InIndex < Modules.Num())
		{
			return Modules(InIndex);
		}

		return NULL;
	}

	switch (InIndex)
	{
	case INDEX_REQUIREDMODULE:		return RequiredModule;
	case INDEX_SPAWNMODULE:			return SpawnModule;
	case INDEX_TYPEDATAMODULE:		return TypeDataModule;
	}

	return NULL;
}

/**
 *	Sets the LOD 'Level' to the given value, properly updating the modules LOD validity settings.
 *	This function assumes that any error-checking of values was done by the caller!
 *	It also assumes that when inserting an LOD level, indices will be shifted from lowest to highest...
 *	When removing one, the will go from highest to lowest.
 */
void UParticleLODLevel::SetLevelIndex(INT InLevelIndex)
{
	// Remove the 'current' index from the validity flags and set the new one.
	RequiredModule->LODValidity &= ~(1 << Level);
	RequiredModule->LODValidity |= (1 << InLevelIndex);
	SpawnModule->LODValidity &= ~(1 << Level);
	SpawnModule->LODValidity |= (1 << InLevelIndex);
	if (TypeDataModule)
	{
		TypeDataModule->LODValidity &= ~(1 << Level);
		TypeDataModule->LODValidity |= (1 << InLevelIndex);
	}
	for (INT ModuleIndex = 0; ModuleIndex < Modules.Num(); ModuleIndex++)
	{
		UParticleModule* CheckModule = Modules(ModuleIndex);
		if (CheckModule)
		{
			CheckModule->LODValidity &= ~(1 << Level);
			CheckModule->LODValidity |= (1 << InLevelIndex);
		}
	}

	Level = InLevelIndex;
}

/**
 *	Return TRUE if the given module is editable for this LOD level.
 *	
 *	@param	InModule	The module of interest.
 *	@return	TRUE		If it is editable for this LOD level.
 *			FALSE		If it is not.
 */
UBOOL UParticleLODLevel::IsModuleEditable(UParticleModule* InModule)
{
	// If the module validity flag is not set for this level, it is not editable.
	if ((InModule->LODValidity & (1 << Level)) == 0)
	{
		return FALSE;
	}

	// If the module is shared w/ higher LOD levels, then it is not editable...
	INT Validity = 0;
	if (Level > 0)
	{
		INT Check = Level - 1;
		while (Check >= 0)
		{
			Validity |= (1 << Check);
			Check--;
		}

		if ((Validity & InModule->LODValidity) != 0)
		{
			return FALSE;
		}
	}

	return TRUE;
}

#if UE3_RETAIL_TD
static_assert(sizeof(UParticleLODLevel) == 0x94);
static_assert(offsetof(UParticleLODLevel, RequiredModule) == 0x48);
static_assert(offsetof(UParticleLODLevel, Modules) == 0x4c);
static_assert(offsetof(UParticleLODLevel, TypeDataModule) == 0x58);
static_assert(offsetof(UParticleLODLevel, SpawningModules) == 0x60);
static_assert(offsetof(UParticleLODLevel, SpawnModules) == 0x6c);
static_assert(offsetof(UParticleLODLevel, UpdateModules) == 0x78);

namespace UE3::RetailEngine
{
UClass* StaticClassParticleLODLevel()
{
	return UParticleLODLevel::StaticClass();
}
}
#endif
