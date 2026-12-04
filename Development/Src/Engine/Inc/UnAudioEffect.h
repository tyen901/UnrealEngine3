/*=============================================================================
	UnAudioEffect.h: Unreal base audio.
	Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
=============================================================================*/

#ifndef __UNAUDIOEFFECT_H__
#define __UNAUDIOEFFECT_H__

#if UE3_RETAIL_TD && _WINDOWS
#pragma pack(push,4)
#endif
class FAudioReverbEffect
{
public:
	/** Sets the default values for a reverb effect */
	FAudioReverbEffect( void );
#if UE3_RETAIL_TD
	virtual ~FAudioReverbEffect() = default;
#endif
	/** Sets the platform agnostic parameters */
	FAudioReverbEffect( FLOAT InRoom, 
						FLOAT InRoomHF, 
						FLOAT InRoomRolloffFactor, 
						FLOAT InDecayTime, 
						FLOAT InDecayHFRatio, 
						FLOAT InReflections, 
						FLOAT InReflectionsDelay, 
						FLOAT InReverb, 
						FLOAT InReverbDelay, 
						FLOAT InDiffusion, 
						FLOAT InDensity, 
						FLOAT InAirAbsorption );

	/** Interpolates between Start and End reverb effect settings */
	void Interpolate( FLOAT InterpValue, const FAudioReverbEffect& Start, const FAudioReverbEffect& End );

	/** Time when this reverb was initiated or completed faded in */
	DOUBLE		Time;

	/** Overall volume of effect */
	FLOAT		Volume;					// 0.0 to 1.0

	/** Platform agnostic parameters that define a reverb effect. Min < Default < Max */
	FLOAT		Density;				// 0.0 < 1.0 < 1.0
	FLOAT		Diffusion;				// 0.0 < 1.0 < 1.0
	FLOAT		Gain;					// 0.0 < 0.32 < 1.0 
	FLOAT		GainHF;					// 0.0 < 0.89 < 1.0
	FLOAT		DecayTime;				// 0.1 < 1.49 < 20.0	Seconds
	FLOAT		DecayHFRatio;			// 0.1 < 0.83 < 2.0
	FLOAT		ReflectionsGain;		// 0.0 < 0.05 < 3.16
	FLOAT		ReflectionsDelay;		// 0.0 < 0.007 < 0.3	Seconds
	FLOAT		LateGain;				// 0.0 < 1.26 < 10.0
	FLOAT		LateDelay;				// 0.0 < 0.011 < 0.1	Seconds
	FLOAT		AirAbsorptionGainHF;	// 0.892 < 0.994 < 1.0
#if UE3_RETAIL_TD
	FLOAT		RoomRolloffFactor;
	UBOOL		DecayHFLimit = TRUE;
	UBOOL		bReachedDestination = FALSE;
#else
	UBOOL		DecayHFLimit = TRUE;
	FLOAT		RoomRolloffFactor;		// 0.0 < 0.0 < 10.0
#endif
};
#if UE3_RETAIL_TD && _WINDOWS
#pragma pack(pop)
static_assert(sizeof(FAudioReverbEffect) == 0x48, "Unexpected retail FAudioReverbEffect size");
#endif

/**
 * Used to store and manipulate parameters related to a radio effect. 
 */
class FAudioRadioEffect
{
public:
	/**
	 * Constructor (default).
	 */
	FAudioRadioEffect( void )
	{
	}
};

/** 
 * Manager class to handle the interface to various audio effects
 */
enum class EAudioEffectIsolation : BYTE
{
	None,
	DryAudio,
	Reverb,
	Equalizer
};

class FAudioEffectsManager
{
public:
	FAudioEffectsManager( UAudioDevice* Device );

	void SetIsolation( EAudioEffectIsolation InIsolation )
	{
		Isolation = InIsolation;
	}

	virtual ~FAudioEffectsManager( void ) 
	{
	}

	/** 
	 * Feed in new settings to the audio effect system
	 */
	void Update( void );

	/** 
	 * Engine hook to handle setting and fading in of reverb effects
	 */
	void SetReverbSettings( const FReverbSettings& ReverbSettings );

	/** 
	 * Engine hook to handle setting and fading in of EQ effects and group ducking
	 */
#if UE3_RETAIL_TD
	void SetModeSettings( ESoundMode Mode, FLOAT FadeTime );
#else
	void SetModeSettings( USoundMode* Mode );
#endif

	/** 
	 * Calls the platform specific code to set the parameters that define reverb
	 */
	virtual void SetReverbEffectParameters( const FAudioReverbEffect& ReverbEffectParameters )
	{
	}

	/** 
	 * Calls the platform specific code to set the parameters that define EQ
	 */
	virtual void SetEQEffectParameters( const FAudioEQEffect& EQEffectParameters ) 
	{
	}

	/** 
	 * Calls the platform-specific code to set the parameters that define a radio effect.
	 * 
	 * @param	RadioEffectParameters	The new parameters for the radio distortion effect. 
	 */
	virtual void SetRadioEffectParameters( const FAudioRadioEffect& RadioEffectParameters ) 
	{
	}

	/** 
	 * Platform dependent call to init effect data on a sound source
	 */
	virtual void* InitEffect( FSoundSource* Source )
	{
		return( NULL ); 
	}

	/** 
	 * Platform dependent call to update the sound output with new parameters
	 */
	virtual void* UpdateEffect( class FSoundSource* Source ) 
	{ 
		return( NULL ); 
	}

	/** 
	 * Platform dependent call to destroy any effect related data
	 */
	void DestroyEffect( FSoundSource* Source )
	{
	}

	/**
	 * Converts and volume (0.0f to 1.0f) to a deciBel value
	 */
	LONG VolumeToDeciBels( FLOAT Volume );

	/**
	 * Converts and volume (0.0f to 1.0f) to a MilliBel value (a Hundredth of a deciBel)
	 */
	LONG VolumeToMilliBels( FLOAT Volume, INT MaxMilliBels );

	/** 
	 * Resets all interpolating values to defaults.
	 */
	void ResetInterpolation( void );

protected:

	/** 
	 * Sets up default reverb and eq settings
	 */
	void InitAudioEffects( void );

	/** 
	 * Helper function to interpolate between different effects
	 */
#if UE3_RETAIL_TD
	UBOOL Interpolate( FAudioReverbEffect& Current, const FAudioReverbEffect& Start, const FAudioReverbEffect& End );
#else
	void Interpolate( FAudioReverbEffect& Current, const FAudioReverbEffect& Start, const FAudioReverbEffect& End );
#endif
	void Interpolate( FAudioEQEffect& Current, const FAudioEQEffect& Start, const FAudioEQEffect& End );

	EAudioEffectIsolation Isolation = EAudioEffectIsolation::None;
	UAudioDevice*			AudioDevice;
	UBOOL					bEffectsInitialised;

	ReverbPreset			CurrentReverbType;

	FAudioReverbEffect		SourceReverbEffect;
	FAudioReverbEffect		CurrentReverbEffect;
	FAudioReverbEffect		DestinationReverbEffect;

#if UE3_RETAIL_TD
	ESoundMode				CurrentMode;
#else
	USoundMode*				CurrentMode;
#endif

	FAudioEQEffect			SourceEQEffect;
	FAudioEQEffect			CurrentEQEffect;
	FAudioEQEffect			DestinationEQEffect;

	/** The parameters that define the reverb presets */
	static	FAudioReverbEffect ReverbPresets[REVERB_MAX];
};

// end 
#endif
