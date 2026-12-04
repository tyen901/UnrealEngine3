/*=============================================================================
	UnForceFeedbackWaveform.cpp: Contains the platform independent forcefeedback
	code.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#include "EnginePrivate.h"

IMPLEMENT_CLASS(UForceFeedbackWaveform);
IMPLEMENT_CLASS(UForceFeedbackManager);

#if UE3_RETAIL_NATIVE_LOOKUP
#if _WINDOWS && !PLATFORM_64BITS
static_assert(sizeof(FWaveformSample) == 8);
static_assert(sizeof(UForceFeedbackWaveform) == 0x4c);
static_assert(sizeof(UForceFeedbackManager) == 0x50);
static_assert(offsetof(UForceFeedbackManager, FFWaveform) == 0x40);
static_assert(offsetof(UForceFeedbackManager, CurrentSample) == 0x44);
static_assert(offsetof(UForceFeedbackManager, ElapsedTime) == 0x48);
static_assert(offsetof(UForceFeedbackManager, ScaleAllWaveformsBy) == 0x4c);
#endif

namespace UE3::RetailEngine
{
UClass* StaticClassForceFeedbackManager()
{
	return UForceFeedbackManager::StaticClass();
}

UClass* StaticClassForceFeedbackWaveform()
{
	return UForceFeedbackWaveform::StaticClass();
}
}
#endif


void UForceFeedbackWaveform::Serialize(FArchive& Ar)
{
	Super::Serialize(Ar);
#if defined(UE3_RETAIL_TD)
	Ar << bIsLooping;
	Ar << Samples;
#else
	if (Ar.IsLoading() && Ar.Ver() < VER_FORCEFEEDBACKWAVERFORM_NOEXPORT_CHANGE)
	{
		INT Looping = 0;
		Ar << Looping;
		bIsLooping = Looping != 0;
		Ar << Samples;
	}
#endif
}

/**
 * Updates which waveform sample to use
 *
 * @param flDelta The amount of time that has elapsed
 */
void UForceFeedbackManager::UpdateWaveformData(FLOAT flDelta)
{
	// Check to see if this waveform sample has expired or not
	if (ElapsedTime + flDelta < FFWaveform->Samples(CurrentSample).Duration)
	{
		ElapsedTime += flDelta;
	}
	else
	{
		// Figure out if there is a tiny bit of time that has overlapped
		// into the next sample
		ElapsedTime = (ElapsedTime + flDelta) -
			FFWaveform->Samples(CurrentSample).Duration;
		CurrentSample++;
		// Check for a completed waveform
		if (CurrentSample == FFWaveform->Samples.Num())
		{
			// If this is a non-looping waveform zero it out
			if (FFWaveform->bIsLooping == 0)
			{
				// This waveform is done playing
				FFWaveform = NULL;
			}
			// This waveform loops until stopped (vehicles most likely)
			else
			{
				CurrentSample = 0;
				ElapsedTime = 0;
			}
		}
	}
}
