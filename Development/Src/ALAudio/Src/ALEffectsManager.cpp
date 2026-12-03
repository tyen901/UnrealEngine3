#include "ALAudioPrivate.h"

#if _WINDOWS
#include <AL/efx.h>
#include "ALEffectsManager.h"

FALEffectsManager::FALEffectsManager( UALAudioDevice& Device, const TArray<FSoundSource*>& Sources )
:	FAudioEffectsManager( &Device ),
	MaxAuxiliarySends( 0 ),
	NumAuxiliarySlots( 0 ),
	AuxiliarySlots(),
	ReverbEffect( AL_EFFECT_NULL ),
	EqualizerEffect( AL_EFFECT_NULL )
{
	SUPPORTS_EFX = FALSE;
	Device.FindProcs( TRUE );
	if( !SUPPORTS_EFX )
	{
		return;
	}

	for( ; NumAuxiliarySlots < MaxAuxiliarySlots; ++NumAuxiliarySlots )
	{
		alGenAuxiliaryEffectSlots( 1, &AuxiliarySlots[NumAuxiliarySlots] );
		if( Device.alError( TEXT( "Init (creating aux. effect slots)" ), FALSE ) )
		{
			break;
		}
	}
	alcGetIntegerv( Device.HardwareDevice, ALC_MAX_AUXILIARY_SENDS,
		sizeof( MaxAuxiliarySends ), &MaxAuxiliarySends );

	alGenEffects( 1, &ReverbEffect );
	if( alIsEffect( ReverbEffect ) )
	{
		alEffecti( ReverbEffect, AL_EFFECT_TYPE, AL_EFFECT_REVERB );
	}
	if( NumAuxiliarySlots > 1 )
	{
		alGenEffects( 1, &EqualizerEffect );
		if( alIsEffect( EqualizerEffect ) )
		{
			alEffecti( EqualizerEffect, AL_EFFECT_TYPE, AL_EFFECT_EQUALIZER );
		}
	}

	UBOOL bFilterError = FALSE;
	for( INT Index = 0; Index < Sources.Num(); ++Index )
	{
		FALSoundSource& Source = *static_cast<FALSoundSource*>( Sources( Index ) );
		alGenFilters( 1, &Source.LowPassFilter );
		if( !alIsFilter( Source.LowPassFilter ) )
		{
			bFilterError = TRUE;
			break;
		}
		alFilteri( Source.LowPassFilter, AL_FILTER_TYPE, AL_FILTER_LOWPASS );
		alFilterf( Source.LowPassFilter, AL_LOWPASS_GAIN, 1.0f );
		alFilterf( Source.LowPassFilter, AL_LOWPASS_GAINHF, 1.0f );
	}

	alAuxiliaryEffectSloti( AuxiliarySlots[0], AL_EFFECTSLOT_EFFECT, ReverbEffect );
	alAuxiliaryEffectSloti( AuxiliarySlots[0], AL_EFFECTSLOT_AUXILIARY_SEND_AUTO, AL_TRUE );
	if( NumAuxiliarySlots > 1 )
	{
		alAuxiliaryEffectSloti( AuxiliarySlots[1], AL_EFFECTSLOT_EFFECT, EqualizerEffect );
		alAuxiliaryEffectSloti( AuxiliarySlots[1], AL_EFFECTSLOT_AUXILIARY_SEND_AUTO, AL_TRUE );
	}

	const UBOOL bOpenALError = Device.alError( TEXT( "Generating effect slots" ) );
	if( bOpenALError || bFilterError || NumAuxiliarySlots < 1 || MaxAuxiliarySends < 1 )
	{
		NumAuxiliarySlots = 0;
		MaxAuxiliarySends = 0;
	}
	else
	{
		bEffectsInitialised = TRUE;
	}
}

FALEffectsManager::~FALEffectsManager()
{
	if( bEffectsInitialised && NumAuxiliarySlots > 0 )
	{
		for( INT Index = 0; Index < NumAuxiliarySlots; ++Index )
		{
			alAuxiliaryEffectSloti( AuxiliarySlots[Index], AL_EFFECTSLOT_EFFECT, AL_EFFECT_NULL );
			alAuxiliaryEffectSloti( AuxiliarySlots[Index], AL_EFFECTSLOT_AUXILIARY_SEND_AUTO, AL_FALSE );
		}
		if( alIsEffect( ReverbEffect ) )
		{
			alDeleteEffects( 1, &ReverbEffect );
		}
		if( NumAuxiliarySlots > 1 && alIsEffect( EqualizerEffect ) )
		{
			alDeleteEffects( 1, &EqualizerEffect );
		}
		alDeleteAuxiliaryEffectSlots( NumAuxiliarySlots, AuxiliarySlots );
	}
}

void FALEffectsManager::SetReverbEffectParameters( const FAudioReverbEffect& Reverb )
{
	if( !bEffectsInitialised || NumAuxiliarySlots < 1 )
	{
		return;
	}

	alEffectf( ReverbEffect, AL_REVERB_DENSITY, Reverb.Density );
	alEffectf( ReverbEffect, AL_REVERB_DIFFUSION, Reverb.Diffusion );
	alEffectf( ReverbEffect, AL_REVERB_GAIN, Reverb.Gain );
	alEffectf( ReverbEffect, AL_REVERB_GAINHF, Reverb.GainHF );
	alEffectf( ReverbEffect, AL_REVERB_DECAY_TIME, Reverb.DecayTime );
	alEffectf( ReverbEffect, AL_REVERB_DECAY_HFRATIO, Reverb.DecayHFRatio );
	alEffectf( ReverbEffect, AL_REVERB_REFLECTIONS_GAIN, Reverb.ReflectionsGain );
	alEffectf( ReverbEffect, AL_REVERB_REFLECTIONS_DELAY, Reverb.ReflectionsDelay );
	alEffectf( ReverbEffect, AL_REVERB_LATE_REVERB_GAIN, Reverb.LateGain );
	alEffectf( ReverbEffect, AL_REVERB_LATE_REVERB_DELAY, Reverb.LateDelay );
	alEffectf( ReverbEffect, AL_REVERB_AIR_ABSORPTION_GAINHF, Reverb.AirAbsorptionGainHF );
	alEffectf( ReverbEffect, AL_REVERB_ROOM_ROLLOFF_FACTOR, Reverb.RoomRolloffFactor );
	alEffecti( ReverbEffect, AL_REVERB_DECAY_HFLIMIT, Reverb.DecayHFLimit );
	alAuxiliaryEffectSlotf( AuxiliarySlots[0], AL_EFFECTSLOT_GAIN, Reverb.Volume );
	alAuxiliaryEffectSloti( AuxiliarySlots[0], AL_EFFECTSLOT_EFFECT, ReverbEffect );
}

void FALEffectsManager::SetEQEffectParameters( const FAudioEQEffect& EQ )
{
	if( !bEffectsInitialised || NumAuxiliarySlots <= 1 )
	{
		return;
	}

	alEffectf( EqualizerEffect, AL_EQUALIZER_MID1_GAIN, EQ.LFGain );
	alEffectf( EqualizerEffect, AL_EQUALIZER_MID1_CENTER, EQ.LFFrequency );
	alEffectf( EqualizerEffect, AL_EQUALIZER_MID1_WIDTH, 1.0f );
	alEffectf( EqualizerEffect, AL_EQUALIZER_MID2_GAIN, EQ.MFGain );
	alEffectf( EqualizerEffect, AL_EQUALIZER_MID2_CENTER, EQ.MFCutoffFrequency );
	alEffectf( EqualizerEffect, AL_EQUALIZER_MID2_WIDTH, EQ.MFBandwidth / EQ.MFCutoffFrequency );
	alEffectf( EqualizerEffect, AL_EQUALIZER_HIGH_GAIN, EQ.HFGain );
	alEffectf( EqualizerEffect, AL_EQUALIZER_HIGH_CUTOFF, EQ.HFFrequency );
	alAuxiliaryEffectSlotf( AuxiliarySlots[1], AL_EFFECTSLOT_GAIN, 1.0f );
	alAuxiliaryEffectSloti( AuxiliarySlots[1], AL_EFFECTSLOT_EFFECT, EqualizerEffect );
}

void* FALEffectsManager::UpdateEffect( FSoundSource* SoundSource )
{
	if( !bEffectsInitialised || NumAuxiliarySlots < 1 )
	{
		return NULL;
	}

	const FALSoundSource& Source = *static_cast<FALSoundSource*>( SoundSource );
	const ALuint Filter = Source.LowPassFilter;
	ALuint DirectFilter = Filter;
	ALuint ReverbFilter = Filter;
	ALuint ReverbSlot = Source.IsReverbApplied() ? AuxiliarySlots[0] : AL_EFFECTSLOT_NULL;
	ALuint EqualizerSlot = AL_EFFECTSLOT_NULL;

	alFilterf( Filter, AL_LOWPASS_GAIN, 1.0f );
	alFilterf( Filter, AL_LOWPASS_GAINHF, Source.HighFrequencyGain );

	const auto MuteDirectFilter = [Filter]()
	{
		alFilterf( Filter, AL_LOWPASS_GAIN, 0.0f );
		alFilterf( Filter, AL_LOWPASS_GAINHF, 0.0f );
	};

	if( ( Source.bUseEqualizer || AudioDevice->bTestEQFilter ) && NumAuxiliarySlots > 1 )
	{
		EqualizerSlot = AuxiliarySlots[1];
		MuteDirectFilter();
	}

	switch( Isolation )
	{
	case EAudioEffectIsolation::None:
		break;
	case EAudioEffectIsolation::DryAudio:
		DirectFilter = AL_FILTER_NULL;
		ReverbSlot = AL_EFFECTSLOT_NULL;
		EqualizerSlot = AL_EFFECTSLOT_NULL;
		break;
	case EAudioEffectIsolation::Reverb:
		MuteDirectFilter();
		ReverbFilter = AL_FILTER_NULL;
		EqualizerSlot = AL_EFFECTSLOT_NULL;
		break;
	case EAudioEffectIsolation::Equalizer:
		MuteDirectFilter();
		ReverbSlot = AL_EFFECTSLOT_NULL;
		break;
	}

	alSourcei( Source.SourceId, AL_DIRECT_FILTER, DirectFilter );
	alSource3i( Source.SourceId, AL_AUXILIARY_SEND_FILTER, ReverbSlot, 0, ReverbFilter );
	if( NumAuxiliarySlots > 1 )
	{
		alSource3i( Source.SourceId, AL_AUXILIARY_SEND_FILTER, EqualizerSlot, 1, AL_FILTER_NULL );
	}

	return NULL;
}
#endif
