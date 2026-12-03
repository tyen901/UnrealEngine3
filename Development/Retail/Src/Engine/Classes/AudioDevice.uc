/**
 * Copyright 1998-2013 Epic Games, Inc. All Rights Reserved.
 */
 
class AudioDevice extends Subsystem
	config( engine )
	native( AudioDevice )
	transient;

enum ESoundMode
{
	SOUNDMODE_NORMAL,
	SOUNDMODE_INGAME_CUTSCENES,
	SOUNDMODE_INGAME_VO,
	SOUNDMODE_REACTION_TIME,
	SOUNDMODE_PAUSE,
	SOUNDMODE_ALL_OFF,
	SOUNDMODE_FALLING_TO_DEATH,
	SOUNDMODE_CUSTOM_TRACK_INGAME_CUTSCENES,
	SOUNDMODE_DEATH_BY_FALLING,
	SOUNDMODE_GENERIC_DEATH,
	SOUNDMODE_END_CREDIT,
};

struct native ModeSettings
{
	var ESoundMode Mode;
	var float FadeTime;
	structdefaultproperties
	{
		Mode=SOUNDMODE_NORMAL
		FadeTime=0.1
	}
};

struct native SoundGroupProperties
{
	var() float Volume;
	var() float Pitch;
	var() float LowPass;
	var() float MaxUpdateDistance;
	var() float VoiceCenterChannelVolume;
	var() float VoiceRadioVolume;
	var() bool bApplyEffects;
	var() bool bAlwaysPlay;
	var() bool bUberAlwaysPlay;
	var() bool bIsUISound;
	var() bool bIsMusic;
	var() bool bNoReverb;
	structdefaultproperties
	{
		Volume=1
		Pitch=1
		LowPass=1
	}
};

struct native SoundGroup
{
	var() SoundGroupProperties Properties;
	var() name GroupName;
	var() array<name> ChildGroupNames;
};

struct native SoundGroupAdjuster
{
	var name GroupName;
	var float VolumeAdjuster;
	var float PitchAdjuster;
	var float LowPassAdjuster;
	structdefaultproperties
	{
		GroupName=Master
		VolumeAdjuster=1
		PitchAdjuster=1
		LowPassAdjuster=1
	}
};

struct native SoundGroupEffect
{
	var array<SoundGroupAdjuster> GroupEffect;
};

struct native MixGroupInfo
{
	var() name GroupName;
	var() float Volume;
	var() float Pitch;
	var() float LowPass;
	var() bool SloMo;
	structdefaultproperties
	{
		GroupName=Default
		Volume=1
		Pitch=1
		LowPass=1
		SloMo=true
	}
};

/** 
 * Debug state of the audio system
 */
enum EDebugState
{
	// No debug sounds
	DEBUGSTATE_None,
	// No reverb sounds
	DEBUGSTATE_IsolateDryAudio,
	// Only reverb sounds
	DEBUGSTATE_IsolateReverb,
	// Force LPF on all sources
	DEBUGSTATE_TestLPF,
	// Bleed stereo sounds fully to the rear speakers
	DEBUGSTATE_TestStereoBleed,
	// Bleed all sounds to the LFE speaker
	DEBUGSTATE_TestLFEBleed,
	// Disable any LPF filter effects
	DEBUGSTATE_DisableLPF,
	// Disable any radio filter effects
	DEBUGSTATE_DisableRadio,
};

/**
 * The different voices available for TTS
 */
enum ETTSSpeaker
{
	TTSSPEAKER_Paul,
	TTSSPEAKER_Harry,
	TTSSPEAKER_Frank,
	TTSSPEAKER_Dennis,
	TTSSPEAKER_Kit,
	TTSSPEAKER_Betty,
	TTSSPEAKER_Ursula,
	TTSSPEAKER_Rita,
	TTSSPEAKER_Wendy,
};

/** 
 * Defines the properties of the listener
 */
struct native Listener
{
	var const PortalVolume PortalVolume;
	var vector Location;
	var vector Up;
	var vector Right;
	var vector Front;
	var vector Velocity;
};

/** 
 * Structure for collating info about sound classes
 */
struct native AudioClassInfo 
{
	var const int NumResident;
	var const int SizeResident;
	var const int NumRealTime;
	var const int SizeRealTime;
};

/** The maximum number of concurrent audible sounds */
var		config const	int								MaxChannels;
var		config const	bool							UseEffectsProcessing;
var		native const	bool							bGameWasTicking;
var		native const	bool							bTestLowPassFilter;
var		native const	bool							bTestEQFilter;

var		transient const	array<AudioComponent>			AudioComponents;
var		native const	array<pointer>					Sources{FSoundSource};
var		native const	array<pointer>					FreeSources{FSoundSource};
var		native const	Map{FWaveInstance*, FSoundSource*}	WaveInstanceSourceMap;

var		native const	array<Listener>					Listeners;
var		native const	QWORD							CurrentTick;

var native const Map{FName, INT} NameToSoundGroupIndexMap;
var native const array<SoundGroup> SourceSoundGroups;
var native const array<SoundGroup> CurrentSoundGroups;
var native const array<SoundGroup> DestinationSoundGroups;
var() config array<SoundGroup> SoundGroups;
var() config array<SoundGroupEffect> SoundGroupEffects;
var() config array<MixGroupInfo> MixGroups;
var native const pointer Effects{class FAudioEffectsManager};
var native const ESoundMode CurrentMode;
var native const double SoundModeStartTime;
var native const double SoundModeEndTime;
var native const pointer TextToSpeech{class FTextToSpeech};
var transient float TransientMasterVolume;

defaultproperties
{
	TransientMasterVolume=1
}
