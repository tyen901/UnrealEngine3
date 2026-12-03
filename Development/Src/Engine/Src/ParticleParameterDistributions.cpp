/*=============================================================================
    Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"
#include "EngineParticleClasses.h"

IMPLEMENT_CLASS(UDistributionFloatParticleParameter);
IMPLEMENT_CLASS(UDistributionVectorParticleParameter);

/*-----------------------------------------------------------------------------
	Parameter-based distributions
-----------------------------------------------------------------------------*/

UBOOL UDistributionFloatParticleParameter::GetParamValue(UObject* Data, FName ParamName, FLOAT& OutFloat)
{
	UBOOL bFoundParam = false;

	UParticleSystemComponent* ParticleComp = Cast<UParticleSystemComponent>(Data);
	if(ParticleComp)
	{
		bFoundParam = ParticleComp->GetFloatParameter(ParameterName, OutFloat);
	}

	return bFoundParam;
}

UBOOL UDistributionVectorParticleParameter::GetParamValue(UObject* Data, FName ParamName, FVector& OutVector)
{
	UBOOL bFoundParam = false;

	UParticleSystemComponent* ParticleComp = Cast<UParticleSystemComponent>(Data);
	if(ParticleComp)
	{
		bFoundParam = ParticleComp->GetVectorParameter(ParameterName, OutVector);

#if UE3_RETAIL_TD
		if (!bFoundParam)
		{
			FLOAT Value;
			bFoundParam = ParticleComp->GetFloatParameter(ParameterName, Value);
			if (bFoundParam)
			{
				OutVector = FVector(Value);
			}
		}
#else
		// If we failed to get a Vector parameter with the given name, see if we can get a Color parameter or Float parameter
		if(!bFoundParam)
		{
			FColor OutColor;
			bFoundParam = ParticleComp->GetColorParameter(ParameterName, OutColor);
			if(bFoundParam)
			{
				OutVector = FVector(OutColor.R/255.0f, OutColor.G/255.0f, OutColor.B/255.0f);
			}
			else
			{
				FLOAT OutFloat;
				bFoundParam = ParticleComp->GetFloatParameter(ParameterName, OutFloat);
				if(bFoundParam)
				{
					OutVector = FVector(OutFloat);
				}
			}
		}
#endif
	}

	return bFoundParam;
}

#if UE3_RETAIL_TD
static_assert(sizeof(UDistributionFloatParticleParameter) == 0x70);
static_assert(sizeof(UDistributionVectorParticleParameter) == 0xa0);

namespace UE3::RetailEngine
{
UClass* StaticClassDistributionFloatParticleParameter()
{
	return UDistributionFloatParticleParameter::StaticClass();
}

UClass* StaticClassDistributionVectorParticleParameter()
{
	return UDistributionVectorParticleParameter::StaticClass();
}
}
#endif
