/*=============================================================================
    Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineParticleClasses.h"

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

#if !UE3_RETAIL_TD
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
#endif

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

#if !UE3_RETAIL_TD
	if (GetLinker() && (GetLinker()->Ver() < VER_NEW_PARTICLE_SORT_MODES))
	{
		if (bRequiresSorting_DEPRECATED == TRUE)
		{
			SortMode = PSORTMODE_ViewProjDepth;
		}
	}
#endif
}

#if !UE3_RETAIL_TD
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
#endif

UBOOL UParticleModuleRequired::GenerateLODModuleValues(UParticleModule* SourceModule, FLOAT Percentage, UParticleLODLevel* LODLevel)
{
	UParticleModuleRequired* RequiredSource = Cast<UParticleModuleRequired>(SourceModule);
	if (!RequiredSource)
	{
		return FALSE;
	}

	Material = RequiredSource->Material;
	ScreenAlignment = RequiredSource->ScreenAlignment;
	return TRUE;
}

#if UE3_RETAIL_TD
static_assert(sizeof(UParticleModuleRequired) == 0xb0);
static_assert(offsetof(UParticleModuleRequired, Material) == 0x54);
static_assert(offsetof(UParticleModuleRequired, ScreenAlignment) == 0x58);
static_assert(offsetof(UParticleModuleRequired, EmitterDuration) == 0x60);
static_assert(offsetof(UParticleModuleRequired, SpawnRate) == 0x6c);
static_assert(offsetof(UParticleModuleRequired, BurstList) == 0x88);
static_assert(offsetof(UParticleModuleRequired, EmitterDelay) == 0x94);
static_assert(offsetof(UParticleModuleRequired, SubImages_Horizontal) == 0x98);
static_assert(offsetof(UParticleModuleRequired, MaxDrawCount) == 0xa8);
static_assert(offsetof(UParticleModuleRequired, EmitterEditorColor) == 0xac);

namespace UE3::RetailEngine
{
UClass* StaticClassParticleModuleRequired()
{
	return UParticleModuleRequired::StaticClass();
}
}
#endif
