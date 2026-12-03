/*=============================================================================
	ParticleEmitterPool.cpp: Particle component pool.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineParticleClasses.h"

#if UE3_RETAIL_TD && defined(UE3_RETAIL_NATIVE_LOOKUP)
#include "UnCoreNative.h"

static_assert(sizeof(FEmitterBaseInfo) == 0x20);
static_assert(sizeof(AEmitterPool) == 0x218);
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
#endif
static_assert(offsetof(AEmitterPool, PSCTemplate) == 0x1c0);
static_assert(offsetof(AEmitterPool, RelativePSCs) == 0x1e4);
static_assert(offsetof(AEmitterPool, FreeSMComponents) == 0x200);
static_assert(offsetof(AEmitterPool, FreeMatInstConsts) == 0x20c);

#if defined(__clang__)
#pragma clang diagnostic pop
#endif

namespace
{
	const Native* FindEmitterPoolNative(const TCHAR* Name)
	{
		struct FNativeEntry
		{
			const TCHAR* Name;
			Native Callback;
		};
#define EMITTER_POOL_NATIVE(Method) { TEXT("intAEmitterPoolexec" #Method), static_cast<Native>(&AEmitterPool::exec##Method) }
		static const FNativeEntry Table[] = {
			EMITTER_POOL_NATIVE(GetPooledComponent),
			EMITTER_POOL_NATIVE(GetFreeMatInstConsts),
			EMITTER_POOL_NATIVE(FreeMaterialInstanceConstants),
			EMITTER_POOL_NATIVE(GetFreeStaticMeshComponent),
			EMITTER_POOL_NATIVE(FreeStaticMeshComponents),
			EMITTER_POOL_NATIVE(ReturnToPool),
		};
#undef EMITTER_POOL_NATIVE
		for (INT Index = 0; Index < ARRAY_COUNT(Table); ++Index)
		{
			if (appStrcmp(Name, Table[Index].Name) == 0)
			{
				return &Table[Index].Callback;
			}
		}
		return NULL;
	}
}

void InitializeRetailEmitterPoolRegistrant(INT& Lookup)
{
	AEmitterPool::StaticClass();
	RegisterRetailNativeLookupProvider(Lookup, FindEmitterPoolNative);
}

#endif

void AEmitterPool::TickSpecial(FLOAT DeltaTime)
{
#if !UE3_RETAIL_TD
	Super::TickSpecial(DeltaTime);
#endif

	INT i = 0;
	while (i < RelativePSCs.Num())
	{
		FEmitterBaseInfo& RelativePSC = RelativePSCs(i);
		if (RelativePSC.PSC == NULL || RelativePSC.Base == NULL || RelativePSC.Base->bDeleteMe)
		{
			RelativePSCs.Remove(i, 1);
		}
		else
		{
			FVector NewTranslation = RelativePSC.Base->Location + RelativePSC.RelativeLocation;
			FRotator NewRotation = RelativePSC.Base->Rotation + RelativePSC.RelativeRotation;


#if UE3_RETAIL_TD
			if (RelativePSC.PSC->Translation != NewTranslation || RelativePSC.PSC->Rotation != NewRotation)
#else
			UBOOL bNeedsUpdateFromScale=FALSE;
			if (RelativePSC.bInheritBaseScale)
			{
				const FVector CurrentScale = RelativePSC.PSC->Scale * RelativePSC.PSC->Scale3D;
				const FVector NewScale = RelativePSC.Base->DrawScale * RelativePSC.Base->DrawScale3D;
				if (!CurrentScale.Equals(NewScale))
				{
					RelativePSC.PSC->Scale = RelativePSC.Base->DrawScale;
					RelativePSC.PSC->Scale3D = RelativePSC.Base->DrawScale3D;
					bNeedsUpdateFromScale=TRUE;
				}
			}

			if (RelativePSC.PSC->Translation != NewTranslation || RelativePSC.PSC->Rotation != NewRotation || bNeedsUpdateFromScale)
#endif
			{
				RelativePSC.PSC->Translation = NewTranslation;
				RelativePSC.PSC->Rotation = NewRotation;
				RelativePSC.PSC->BeginDeferredUpdateTransform();
			}
			i++;
		}
	}

	// See if the application would like to minimize the SMC and MIC pools
	if ((IdealStaticMeshComponents > 0) || (IdealMaterialInstanceConstants > 0))
	{
		// Increment the 'timer'
 		SMC_MIC_CurrentReductionTime += DeltaTime;
 
 		// Timer fired?
 		if (SMC_MIC_CurrentReductionTime > SMC_MIC_ReductionTime)
 		{
 			// Reduce the number of entries
 			if (IdealStaticMeshComponents > 0)
 			{
 				INT SCMCount = FreeSMComponents.Num();
 				if (SCMCount > IdealStaticMeshComponents)
 				{
 					INT Amount = appTrunc((SCMCount - IdealStaticMeshComponents) * 0.25f) + 1;
 					FreeSMComponents.Remove(SCMCount - Amount - 1, Amount);
 				}
 			}
 			
 			if (IdealMaterialInstanceConstants > 0)
 			{
 				INT MICCount = FreeMatInstConsts.Num();
 				if (MICCount > IdealMaterialInstanceConstants)
 				{
 					INT Amount = appTrunc((MICCount - IdealMaterialInstanceConstants) * 0.25f) + 1;
 					FreeMatInstConsts.Remove(MICCount - Amount - 1, Amount);
 				}
 			}
 
 			// Reset the timer
 			SMC_MIC_CurrentReductionTime = 0.0f;
 		}
 	}
}

