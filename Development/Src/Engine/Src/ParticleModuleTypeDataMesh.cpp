/*=============================================================================
	UnParticleModules.cpp: Mesh particle type data.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineParticleClasses.h"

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
	#if UE3_RETAIL_TD
	if (!Mesh)
	{
		Mesh = LoadObject<UStaticMesh>(NULL, TEXT("UN_SimpleMeshes.TexPropCube_Dup"), NULL, LOAD_None, NULL);
	}
#else
	if ((Mesh == NULL) && (GIsGame == FALSE))
	{
		Mesh = LoadObject<UStaticMesh>(NULL, TEXT("EngineMeshes.ParticleCube"), NULL, LOAD_None, NULL);
	}
#endif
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
#if !UE3_RETAIL_TD
				// The outer is incorrect - warn the user and handle it
				warnf(NAME_Warning, TEXT("UParticleModuleTypeDataMesh has an incorrect outer... run FixupEmitters on package %s"),
					*(OuterObj->GetOutermost()->GetPathName()));
#endif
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

#if !UE3_RETAIL_TD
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

#endif

#if UE3_RETAIL_TD && PLATFORM_32BITS
static_assert(sizeof(UParticleModuleTypeDataMesh) == 0x60);
static_assert(sizeof(FParticleMeshEmitterInstance) == 0x158);
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
#endif
static_assert(offsetof(FParticleMeshEmitterInstance, MeshTypeData) == 0x138);
static_assert(offsetof(FParticleMeshEmitterInstance, CurrentMaterials) == 0x14c);
#if defined(__clang__)
#pragma clang diagnostic pop
#endif
#endif

#if defined(UE3_RETAIL_NATIVE_LOOKUP)
namespace UE3::RetailEngine
{
UClass* StaticClassParticleModuleTypeDataMesh()
{
	return UParticleModuleTypeDataMesh::StaticClass();
}
}
#endif
