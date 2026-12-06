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
	SoundGroups(0)=(Properties=(Volume=1.0,Pitch=1.0,LowPass=1.0,MaxUpdateDistance=0.0,VoiceCenterChannelVolume=0.0,VoiceRadioVolume=0.0,bApplyEffects=false,bAlwaysPlay=false,bUberAlwaysPlay=false,bIsUISound=false,bIsMusic=false,bNoReverb=false),GroupName="Master",ChildGroupNames=("Music","SFX","VO"))
	SoundGroups(1)=(Properties=(Volume=1.0,Pitch=1.0,LowPass=1.0,MaxUpdateDistance=0.0,VoiceCenterChannelVolume=0.0,VoiceRadioVolume=0.0,bApplyEffects=false,bAlwaysPlay=false,bUberAlwaysPlay=false,bIsUISound=false,bIsMusic=true,bNoReverb=false),GroupName="Music",ChildGroupNames=("HudMusic","CutSceneMusic","InGameMusic","TimeTrialMusic"))
	SoundGroups(2)=(Properties=(Volume=1.0,Pitch=1.0,LowPass=1.0,MaxUpdateDistance=0.0,VoiceCenterChannelVolume=0.0,VoiceRadioVolume=0.0,bApplyEffects=false,bAlwaysPlay=false,bUberAlwaysPlay=false,bIsUISound=false,bIsMusic=false,bNoReverb=false),GroupName="SFX",ChildGroupNames=("AmbientPropSounds","HudSFX","Dead","InGameSFX","BigLooped","Weapons1p","Weapons3p","FaithBreath","FaithVocal","Helicopter","Convoy"))
	SoundGroups(3)=(Properties=(Volume=1.0,Pitch=1.0,LowPass=1.0,MaxUpdateDistance=0.0,VoiceCenterChannelVolume=0.0,VoiceRadioVolume=0.0,bApplyEffects=false,bAlwaysPlay=false,bUberAlwaysPlay=false,bIsUISound=false,bIsMusic=false,bNoReverb=false),GroupName="VO",ChildGroupNames=("VOMain","DialogueAI"))
	SoundGroups(4)=(Properties=(Volume=0.9,Pitch=1.0,LowPass=1.0,MaxUpdateDistance=0.0,VoiceCenterChannelVolume=0.0,VoiceRadioVolume=0.0,bApplyEffects=false,bAlwaysPlay=false,bUberAlwaysPlay=false,bIsUISound=false,bIsMusic=false,bNoReverb=false),GroupName="VOMain",ChildGroupNames=("DialogueRadio","DialogueFaith","DialogueOther","DialogueHUD"))
	SoundGroups(5)=(Properties=(Volume=1.0,Pitch=1.0,LowPass=1.0,MaxUpdateDistance=0.0,VoiceCenterChannelVolume=0.0,VoiceRadioVolume=0.0,bApplyEffects=false,bAlwaysPlay=false,bUberAlwaysPlay=false,bIsUISound=false,bIsMusic=false,bNoReverb=false),GroupName="AmbientPropSounds",ChildGroupNames=("StereoAmbient","IndoorAmbient","IndoorAmbientProps","OutdoorAmbient","OutdoorAmbientProps"))
	SoundGroups(6)=(Properties=(Volume=1.0,Pitch=1.0,LowPass=1.0,MaxUpdateDistance=0.0,VoiceCenterChannelVolume=1.0,VoiceRadioVolume=0.0,bApplyEffects=false,bAlwaysPlay=true,bUberAlwaysPlay=true,bIsUISound=false,bIsMusic=false,bNoReverb=true),GroupName="DialogueRadio",ChildGroupNames=())
	SoundGroups(7)=(Properties=(Volume=1.0,Pitch=1.0,LowPass=1.0,MaxUpdateDistance=0.0,VoiceCenterChannelVolume=1.0,VoiceRadioVolume=0.0,bApplyEffects=false,bAlwaysPlay=true,bUberAlwaysPlay=true,bIsUISound=false,bIsMusic=false,bNoReverb=false),GroupName="DialogueFaith",ChildGroupNames=())
	SoundGroups(8)=(Properties=(Volume=1.0,Pitch=1.0,LowPass=1.0,MaxUpdateDistance=0.0,VoiceCenterChannelVolume=1.0,VoiceRadioVolume=0.0,bApplyEffects=false,bAlwaysPlay=true,bUberAlwaysPlay=true,bIsUISound=false,bIsMusic=false,bNoReverb=false),GroupName="DialogueOther",ChildGroupNames=())
	SoundGroups(9)=(Properties=(Volume=1.4,Pitch=1.0,LowPass=1.0,MaxUpdateDistance=0.0,VoiceCenterChannelVolume=0.0,VoiceRadioVolume=0.0,bApplyEffects=false,bAlwaysPlay=false,bUberAlwaysPlay=false,bIsUISound=false,bIsMusic=false,bNoReverb=false),GroupName="DialogueAI",ChildGroupNames=())
	SoundGroups(10)=(Properties=(Volume=1.0,Pitch=1.0,LowPass=1.0,MaxUpdateDistance=0.0,VoiceCenterChannelVolume=1.0,VoiceRadioVolume=0.0,bApplyEffects=false,bAlwaysPlay=true,bUberAlwaysPlay=false,bIsUISound=true,bIsMusic=false,bNoReverb=false),GroupName="DialogueHUD",ChildGroupNames=())
	SoundGroups(11)=(Properties=(Volume=1.0,Pitch=1.0,LowPass=1.0,MaxUpdateDistance=0.0,VoiceCenterChannelVolume=0.0,VoiceRadioVolume=0.0,bApplyEffects=false,bAlwaysPlay=false,bUberAlwaysPlay=false,bIsUISound=false,bIsMusic=false,bNoReverb=false),GroupName="InGameSFX",ChildGroupNames=())
	SoundGroups(12)=(Properties=(Volume=1.0,Pitch=1.0,LowPass=1.0,MaxUpdateDistance=0.0,VoiceCenterChannelVolume=0.0,VoiceRadioVolume=0.0,bApplyEffects=false,bAlwaysPlay=false,bUberAlwaysPlay=false,bIsUISound=false,bIsMusic=false,bNoReverb=false),GroupName="Weapons1p",ChildGroupNames=())
	SoundGroups(13)=(Properties=(Volume=0.75,Pitch=1.0,LowPass=1.0,MaxUpdateDistance=0.0,VoiceCenterChannelVolume=0.0,VoiceRadioVolume=0.0,bApplyEffects=false,bAlwaysPlay=false,bUberAlwaysPlay=false,bIsUISound=false,bIsMusic=false,bNoReverb=false),GroupName="Weapons3p",ChildGroupNames=())
	SoundGroups(14)=(Properties=(Volume=1.0,Pitch=1.0,LowPass=1.0,MaxUpdateDistance=0.0,VoiceCenterChannelVolume=0.0,VoiceRadioVolume=0.0,bApplyEffects=false,bAlwaysPlay=false,bUberAlwaysPlay=false,bIsUISound=false,bIsMusic=false,bNoReverb=false),GroupName="FaithVocal",ChildGroupNames=())
	SoundGroups(15)=(Properties=(Volume=1.0,Pitch=1.0,LowPass=1.0,MaxUpdateDistance=0.0,VoiceCenterChannelVolume=0.0,VoiceRadioVolume=0.0,bApplyEffects=false,bAlwaysPlay=false,bUberAlwaysPlay=false,bIsUISound=false,bIsMusic=false,bNoReverb=false),GroupName="FaithBreath",ChildGroupNames=())
	SoundGroups(16)=(Properties=(Volume=1.0,Pitch=1.0,LowPass=1.0,MaxUpdateDistance=0.0,VoiceCenterChannelVolume=0.0,VoiceRadioVolume=0.0,bApplyEffects=false,bAlwaysPlay=false,bUberAlwaysPlay=false,bIsUISound=false,bIsMusic=false,bNoReverb=false),GroupName="Dead",ChildGroupNames=())
	SoundGroups(17)=(Properties=(Volume=0.9,Pitch=1.0,LowPass=1.0,MaxUpdateDistance=0.0,VoiceCenterChannelVolume=0.0,VoiceRadioVolume=0.0,bApplyEffects=false,bAlwaysPlay=false,bUberAlwaysPlay=false,bIsUISound=false,bIsMusic=false,bNoReverb=false),GroupName="StereoAmbient",ChildGroupNames=())
	SoundGroups(18)=(Properties=(Volume=1.0,Pitch=1.0,LowPass=1.0,MaxUpdateDistance=0.0,VoiceCenterChannelVolume=0.0,VoiceRadioVolume=0.0,bApplyEffects=false,bAlwaysPlay=true,bUberAlwaysPlay=false,bIsUISound=false,bIsMusic=false,bNoReverb=false),GroupName="BigLooped",ChildGroupNames=())
	SoundGroups(19)=(Properties=(Volume=1.2,Pitch=1.0,LowPass=1.0,MaxUpdateDistance=2000.0,VoiceCenterChannelVolume=0.0,VoiceRadioVolume=0.0,bApplyEffects=false,bAlwaysPlay=false,bUberAlwaysPlay=false,bIsUISound=false,bIsMusic=false,bNoReverb=false),GroupName="IndoorAmbientProps",ChildGroupNames=())
	SoundGroups(20)=(Properties=(Volume=1.0,Pitch=1.0,LowPass=1.0,MaxUpdateDistance=0.0,VoiceCenterChannelVolume=0.0,VoiceRadioVolume=0.0,bApplyEffects=false,bAlwaysPlay=false,bUberAlwaysPlay=false,bIsUISound=false,bIsMusic=false,bNoReverb=false),GroupName="IndoorAmbient",ChildGroupNames=())
	SoundGroups(21)=(Properties=(Volume=1.3,Pitch=1.0,LowPass=1.0,MaxUpdateDistance=3000.0,VoiceCenterChannelVolume=0.0,VoiceRadioVolume=0.0,bApplyEffects=false,bAlwaysPlay=false,bUberAlwaysPlay=false,bIsUISound=false,bIsMusic=false,bNoReverb=false),GroupName="OutdoorAmbientProps",ChildGroupNames=())
	SoundGroups(22)=(Properties=(Volume=1.0,Pitch=1.0,LowPass=1.0,MaxUpdateDistance=0.0,VoiceCenterChannelVolume=0.0,VoiceRadioVolume=0.0,bApplyEffects=false,bAlwaysPlay=false,bUberAlwaysPlay=false,bIsUISound=false,bIsMusic=false,bNoReverb=false),GroupName="OutdoorAmbient",ChildGroupNames=())
	SoundGroups(23)=(Properties=(Volume=1.0,Pitch=1.0,LowPass=1.0,MaxUpdateDistance=0.0,VoiceCenterChannelVolume=0.0,VoiceRadioVolume=0.0,bApplyEffects=false,bAlwaysPlay=true,bUberAlwaysPlay=false,bIsUISound=false,bIsMusic=false,bNoReverb=false),GroupName="Helicopter",ChildGroupNames=())
	SoundGroups(24)=(Properties=(Volume=1.0,Pitch=1.0,LowPass=1.0,MaxUpdateDistance=0.0,VoiceCenterChannelVolume=0.0,VoiceRadioVolume=0.0,bApplyEffects=false,bAlwaysPlay=true,bUberAlwaysPlay=true,bIsUISound=false,bIsMusic=false,bNoReverb=false),GroupName="Convoy",ChildGroupNames=())
	SoundGroups(25)=(Properties=(Volume=0.8,Pitch=1.0,LowPass=1.0,MaxUpdateDistance=0.0,VoiceCenterChannelVolume=0.0,VoiceRadioVolume=0.0,bApplyEffects=false,bAlwaysPlay=false,bUberAlwaysPlay=false,bIsUISound=true,bIsMusic=true,bNoReverb=false),GroupName="HudMusic",ChildGroupNames=())
	SoundGroups(26)=(Properties=(Volume=1.0,Pitch=1.0,LowPass=1.0,MaxUpdateDistance=0.0,VoiceCenterChannelVolume=0.0,VoiceRadioVolume=0.0,bApplyEffects=false,bAlwaysPlay=true,bUberAlwaysPlay=false,bIsUISound=false,bIsMusic=true,bNoReverb=false),GroupName="CutSceneMusic",ChildGroupNames=())
	SoundGroups(27)=(Properties=(Volume=1.2,Pitch=1.0,LowPass=1.0,MaxUpdateDistance=0.0,VoiceCenterChannelVolume=0.0,VoiceRadioVolume=0.0,bApplyEffects=false,bAlwaysPlay=true,bUberAlwaysPlay=false,bIsUISound=true,bIsMusic=true,bNoReverb=false),GroupName="InGameMusic",ChildGroupNames=())
	SoundGroups(28)=(Properties=(Volume=1.0,Pitch=1.0,LowPass=1.0,MaxUpdateDistance=0.0,VoiceCenterChannelVolume=0.0,VoiceRadioVolume=0.0,bApplyEffects=false,bAlwaysPlay=true,bUberAlwaysPlay=false,bIsUISound=true,bIsMusic=true,bNoReverb=false),GroupName="TimeTrialMusic",ChildGroupNames=())
	SoundGroups(29)=(Properties=(Volume=1.0,Pitch=1.0,LowPass=1.0,MaxUpdateDistance=0.0,VoiceCenterChannelVolume=0.0,VoiceRadioVolume=0.0,bApplyEffects=false,bAlwaysPlay=false,bUberAlwaysPlay=false,bIsUISound=true,bIsMusic=false,bNoReverb=false),GroupName="HudSFX",ChildGroupNames=())
	SoundGroupEffects(0)=(GroupEffect=())
	SoundGroupEffects(1)=(GroupEffect=((GroupName="Music",VolumeAdjuster=1.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="SFX",VolumeAdjuster=0.001,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="VO",VolumeAdjuster=0.001,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="HudMusic",VolumeAdjuster=1.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="CutSceneMusic",VolumeAdjuster=1.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="InGameMusic",VolumeAdjuster=0.001,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="AmbientPropSounds",VolumeAdjuster=0.001,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="HudSFX",VolumeAdjuster=1.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="InGameSFX",VolumeAdjuster=0.001,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="BigLooped",VolumeAdjuster=0.001,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="VOMain",VolumeAdjuster=0.001,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="DialogueAI",VolumeAdjuster=0.001,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="IndoorAmbient",VolumeAdjuster=0.001,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="OutdoorAmbient",VolumeAdjuster=0.001,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="DialogueRadio",VolumeAdjuster=1.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="DialogueFaith",VolumeAdjuster=1.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="DialogueOther",VolumeAdjuster=1.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="IndoorAmbientProps",VolumeAdjuster=0.001,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="OutdoorAmbientProps",VolumeAdjuster=0.001,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="Helicopter",VolumeAdjuster=0.001,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="Weapons3p",VolumeAdjuster=0.001,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="Weapons1p",VolumeAdjuster=0.001,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="FaithBreath",VolumeAdjuster=0.001,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="FaithVocal",VolumeAdjuster=0.001,PitchAdjuster=1.0,LowPassAdjuster=1.0)))
	SoundGroupEffects(2)=(GroupEffect=((GroupName="Convoy",VolumeAdjuster=1.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="DialogueAI",VolumeAdjuster=0.5,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="InGameMusic",VolumeAdjuster=0.6,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="InGameSFX",VolumeAdjuster=0.7,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="BigLooped",VolumeAdjuster=0.5,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="IndoorAmbient",VolumeAdjuster=0.7,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="OutdoorAmbient",VolumeAdjuster=0.5,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="IndoorAmbientProps",VolumeAdjuster=0.7,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="OutdoorAmbientProps",VolumeAdjuster=0.5,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="Helicopter",VolumeAdjuster=0.4,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="Weapons3p",VolumeAdjuster=0.3,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="Weapons1p",VolumeAdjuster=0.3,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="FaithBreath",VolumeAdjuster=0.1,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="FaithVocal",VolumeAdjuster=1.0,PitchAdjuster=1.0,LowPassAdjuster=1.0)))
	SoundGroupEffects(3)=(GroupEffect=((GroupName="TimeTrialMusic",VolumeAdjuster=1.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="BigLooped",VolumeAdjuster=0.3,PitchAdjuster=1.0,LowPassAdjuster=0.1),(GroupName="InGameMusic",VolumeAdjuster=0.7,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="InGameSFX",VolumeAdjuster=0.4,PitchAdjuster=1.0,LowPassAdjuster=0.7),(GroupName="VOMain",VolumeAdjuster=0.5,PitchAdjuster=1.0,LowPassAdjuster=0.1),(GroupName="AmbientPropSounds",VolumeAdjuster=0.3,PitchAdjuster=1.0,LowPassAdjuster=0.2),(GroupName="DialogueAI",VolumeAdjuster=0.3,PitchAdjuster=1.0,LowPassAdjuster=0.4),(GroupName="IndoorAmbient",VolumeAdjuster=0.3,PitchAdjuster=1.0,LowPassAdjuster=0.3),(GroupName="OutdoorAmbient",VolumeAdjuster=0.3,PitchAdjuster=1.0,LowPassAdjuster=0.3),(GroupName="IndoorAmbientProps",VolumeAdjuster=0.3,PitchAdjuster=1.0,LowPassAdjuster=0.1),(GroupName="OutdoorAmbientProps",VolumeAdjuster=0.3,PitchAdjuster=1.0,LowPassAdjuster=0.1),(GroupName="Helicopter",VolumeAdjuster=0.2,PitchAdjuster=1.0,LowPassAdjuster=0.1),(GroupName="Weapons3p",VolumeAdjuster=0.3,PitchAdjuster=1.0,LowPassAdjuster=0.1),(GroupName="FaithBreath",VolumeAdjuster=1.5,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="FaithVocal",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0)))
	SoundGroupEffects(4)=(GroupEffect=((GroupName="Music",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="SFX",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="VO",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="HudMusic",VolumeAdjuster=0.3,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="CutSceneMusic",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="InGameMusic",VolumeAdjuster=0.3,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="AmbientPropSounds",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="HudSFX",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="InGameSFX",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="BigLooped",VolumeAdjuster=0.3,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="VOMain",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="DialogueAI",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="IndoorAmbient",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="OutdoorAmbient",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="DialogueRadio",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="DialogueFaith",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="DialogueOther",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="IndoorAmbientProps",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="OutdoorAmbientProps",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="Helicopter",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="Weapons3p",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="Weapons1p",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="FaithBreath",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="FaithVocal",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0)))
	SoundGroupEffects(5)=(GroupEffect=((GroupName="Music",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="SFX",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="VO",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="HudMusic",VolumeAdjuster=1.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="CutSceneMusic",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="InGameMusic",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="AmbientPropSounds",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="HudSFX",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="InGameSFX",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="BigLooped",VolumeAdjuster=0.3,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="VOMain",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="DialogueAI",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="IndoorAmbient",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="OutdoorAmbient",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="DialogueRadio",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="DialogueFaith",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="DialogueOther",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="IndoorAmbientProps",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="OutdoorAmbientProps",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="Helicopter",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="Weapons3p",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="Weapons1p",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="FaithBreath",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="FaithVocal",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0)))
	SoundGroupEffects(6)=(GroupEffect=((GroupName="Music",VolumeAdjuster=1.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="SFX",VolumeAdjuster=1.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="VO",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="HudMusic",VolumeAdjuster=1.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="CutSceneMusic",VolumeAdjuster=1.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="InGameMusic",VolumeAdjuster=1.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="AmbientPropSounds",VolumeAdjuster=1.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="HudSFX",VolumeAdjuster=1.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="InGameSFX",VolumeAdjuster=1.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="BigLooped",VolumeAdjuster=1.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="VOMain",VolumeAdjuster=1.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="DialogueAI",VolumeAdjuster=1.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="IndoorAmbient",VolumeAdjuster=1.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="OutdoorAmbient",VolumeAdjuster=1.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="DialogueRadio",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="DialogueFaith",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="DialogueOther",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="IndoorAmbientProps",VolumeAdjuster=1.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="OutdoorAmbientProps",VolumeAdjuster=1.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="Helicopter",VolumeAdjuster=1.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="Weapons3p",VolumeAdjuster=1.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="Weapons1p",VolumeAdjuster=1.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="FaithBreath",VolumeAdjuster=1.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="FaithVocal",VolumeAdjuster=1.0,PitchAdjuster=1.0,LowPassAdjuster=1.0)))
	SoundGroupEffects(7)=(GroupEffect=((GroupName="Master",VolumeAdjuster=1.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="DialogueRadio",VolumeAdjuster=1.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="DialogueFaith",VolumeAdjuster=1.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="DialogueOther",VolumeAdjuster=1.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="BigLooped",VolumeAdjuster=0.3,PitchAdjuster=1.0,LowPassAdjuster=0.1),(GroupName="OutdoorAmbientProps",VolumeAdjuster=0.6,PitchAdjuster=1.0,LowPassAdjuster=0.6),(GroupName="Helicopter",VolumeAdjuster=0.4,PitchAdjuster=1.0,LowPassAdjuster=0.4)))
	SoundGroupEffects(8)=(GroupEffect=((GroupName="Dead",VolumeAdjuster=1.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="Music",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="SFX",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="VO",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="HudMusic",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="CutSceneMusic",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="InGameMusic",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="AmbientPropSounds",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="HudSFX",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="InGameSFX",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="BigLooped",VolumeAdjuster=0.3,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="VOMain",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="DialogueAI",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="IndoorAmbient",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="OutdoorAmbient",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="DialogueRadio",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="DialogueFaith",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="DialogueOther",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="IndoorAmbientProps",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="OutdoorAmbientProps",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="Helicopter",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="Weapons3p",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="Weapons1p",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0)))
	SoundGroupEffects(9)=(GroupEffect=((GroupName="Dead",VolumeAdjuster=1.0,PitchAdjuster=1.0,LowPassAdjuster=0.1),(GroupName="Music",VolumeAdjuster=0.001,PitchAdjuster=1.0,LowPassAdjuster=0.001),(GroupName="SFX",VolumeAdjuster=0.001,PitchAdjuster=1.0,LowPassAdjuster=0.001),(GroupName="VO",VolumeAdjuster=0.001,PitchAdjuster=1.0,LowPassAdjuster=0.001),(GroupName="HudMusic",VolumeAdjuster=0.001,PitchAdjuster=1.0,LowPassAdjuster=0.001),(GroupName="CutSceneMusic",VolumeAdjuster=0.001,PitchAdjuster=1.0,LowPassAdjuster=0.001),(GroupName="InGameMusic",VolumeAdjuster=0.001,PitchAdjuster=1.0,LowPassAdjuster=0.001),(GroupName="AmbientPropSounds",VolumeAdjuster=0.001,PitchAdjuster=1.0,LowPassAdjuster=0.001),(GroupName="HudSFX",VolumeAdjuster=0.001,PitchAdjuster=1.0,LowPassAdjuster=0.001),(GroupName="InGameSFX",VolumeAdjuster=0.001,PitchAdjuster=1.0,LowPassAdjuster=0.001),(GroupName="BigLooped",VolumeAdjuster=0.3,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="VOMain",VolumeAdjuster=0.001,PitchAdjuster=1.0,LowPassAdjuster=0.001),(GroupName="DialogueAI",VolumeAdjuster=0.001,PitchAdjuster=1.0,LowPassAdjuster=0.001),(GroupName="IndoorAmbient",VolumeAdjuster=0.001,PitchAdjuster=1.0,LowPassAdjuster=0.001),(GroupName="OutdoorAmbient",VolumeAdjuster=0.001,PitchAdjuster=1.0,LowPassAdjuster=0.001),(GroupName="DialogueRadio",VolumeAdjuster=0.001,PitchAdjuster=1.0,LowPassAdjuster=0.001),(GroupName="DialogueFaith",VolumeAdjuster=0.001,PitchAdjuster=1.0,LowPassAdjuster=0.001),(GroupName="DialogueOther",VolumeAdjuster=0.001,PitchAdjuster=1.0,LowPassAdjuster=0.001),(GroupName="IndoorAmbientProps",VolumeAdjuster=0.001,PitchAdjuster=1.0,LowPassAdjuster=0.001),(GroupName="OutdoorAmbientProps",VolumeAdjuster=0.001,PitchAdjuster=1.0,LowPassAdjuster=0.001),(GroupName="Helicopter",VolumeAdjuster=0.001,PitchAdjuster=1.0,LowPassAdjuster=0.001),(GroupName="Weapons3p",VolumeAdjuster=0.001,PitchAdjuster=1.0,LowPassAdjuster=0.001),(GroupName="Weapons1p",VolumeAdjuster=0.001,PitchAdjuster=1.0,LowPassAdjuster=0.001)))
	SoundGroupEffects(10)=(GroupEffect=((GroupName="Music",VolumeAdjuster=1.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="SFX",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="VO",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="HudMusic",VolumeAdjuster=1.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="CutSceneMusic",VolumeAdjuster=1.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="InGameMusic",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="AmbientPropSounds",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="HudSFX",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="InGameSFX",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="BigLooped",VolumeAdjuster=0.3,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="VOMain",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="DialogueAI",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="IndoorAmbient",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="OutdoorAmbient",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="DialogueRadio",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="DialogueFaith",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="DialogueOther",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="IndoorAmbientProps",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="OutdoorAmbientProps",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="Helicopter",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="Weapons3p",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="Weapons1p",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="FaithBreath",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0),(GroupName="FaithVocal",VolumeAdjuster=0.0,PitchAdjuster=1.0,LowPassAdjuster=1.0)))
	MixGroups(0)=(GroupName="Default",Volume=1.0,Pitch=1.0,LowPass=1.0,SloMo=true)
	MixGroups(1)=(GroupName="WeaponSounds",Volume=1.0,Pitch=1.0,LowPass=1.0,SloMo=true)
	MixGroups(2)=(GroupName="CharacterSounds",Volume=1.0,Pitch=1.0,LowPass=1.0,SloMo=true)
	MixGroups(3)=(GroupName="AmbientSounds",Volume=1.0,Pitch=1.0,LowPass=1.0,SloMo=true)
	MixGroups(4)=(GroupName="Reverb",Volume=1.0,Pitch=1.0,LowPass=1.0,SloMo=true)
	MixGroups(5)=(GroupName="AIVO",Volume=1.0,Pitch=1.0,LowPass=1.0,SloMo=true)
	MixGroups(6)=(GroupName="AmbientPropSounds",Volume=0.9,Pitch=1.0,LowPass=1.0,SloMo=true)
	MixGroups(7)=(GroupName="SlowMotionSounds",Volume=1.0,Pitch=1.0,LowPass=1.0,SloMo=false)
	MixGroups(8)=(GroupName="Outdoor",Volume=1.0,Pitch=1.0,LowPass=1.0,SloMo=false)
	MixGroups(9)=(GroupName="Indoor",Volume=1.0,Pitch=1.0,LowPass=1.0,SloMo=false)
	MixGroups(10)=(GroupName="Helicopter",Volume=1.0,Pitch=1.0,LowPass=1.0,SloMo=false)
	MixGroups(11)=(GroupName="Breathing",Volume=1.0,Pitch=1.0,LowPass=1.0,SloMo=true)
}
