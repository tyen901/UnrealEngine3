class AudioComponent extends ActorComponent
	native
	noexport
	collapsecategories
	hidecategories(Object, ActorComponent)
	editinlinenew;

struct native AudioComponentParam
{
	var() name ParamName;
	var() float FloatParam;
	var() SoundNodeWave WaveParam;
};

var() SoundCue SoundCue;
var native const SoundNode CueFirstNode;
var() editinline array<AudioComponentParam> InstanceParameters;
var bool bUseOwnerLocation;
var bool bAutoPlay;
var bool bAutoDestroy;
var bool bStopWhenOwnerDestroyed;
var bool bShouldRemainActiveIfDropped;
var transient bool bWasOccluded;
var transient bool bSuppressSubtitles;
var transient bool bWasPlaying;
var native const bool bApplyEffects;
var native bool bAlwaysPlay;
var native bool bUberAlwaysPlay;
var bool bAllowSpatialization;
var bool bIsUISound;
var transient bool bIsMusic;
var transient bool bNoReverb;
var transient bool bFinished;
var transient bool bIgnoreForFlushing;

var duplicatetransient native const array<pointer> WaveInstances{struct FWaveInstance};
var duplicatetransient native const array<byte> SoundNodeData;
var duplicatetransient native const Map{USoundNode*,UINT} SoundNodeOffsetMap;
var duplicatetransient native const MultiMap_Mirror SoundNodeResetWaveMap{TMultiMap<USoundNode*,FWaveInstance*>};
var duplicatetransient native const pointer Listener{struct FListener};
var duplicatetransient native const float PlaybackTime;
var duplicatetransient native const PortalVolume PortalVolume;
var duplicatetransient native vector Location;
var duplicatetransient native const vector ComponentLocation;
var duplicatetransient native vector LocationOffset;
var bool bDebugOffset;
var native float SubtitlePriority;

var float FadeInStartTime;
var float FadeInStopTime;
var float FadeInTargetVolume;
var float FadeOutStartTime;
var float FadeOutStopTime;
var float FadeOutTargetVolume;
var float AdjustVolumeStartTime;
var float AdjustVolumeStopTime;
var float AdjustVolumeTargetVolume;
var float CurrAdjustVolumeTargetVolume;

var native const SoundNode CurrentNotifyBufferFinishedHook;
var native const vector CurrentLocation;
var native const float CurrentVolume;
var native const float CurrentPitch;
var native const float CurrentHighFrequencyGain;
var native const int CurrentUseSpatialization;
var native const int CurrentUseSeamlessLooping;
var native const float CurrentVolumeMultiplier;
var native const float CurrentPitchMultiplier;
var native const float CurrentVoiceCenterChannelVolume;
var native const float CurrentVoiceRadioVolume;
var() float VolumeMultiplier;
var() float PitchMultiplier;
var native const float CurrentHighFrequencyGainMultiplier;
var() float LowPassMultiplier;

var transient float AdjustLowPassStartTime;
var transient float AdjustLowPassStopTime;
var transient float AdjustLowPassTargetLevel;
var transient float CurrAdjustLowPassLevel;
var() float OcclusionVolumeDuckLevel;
var() float OcclusionFilterDuckLevel;
var() float OcclusionFadeTime;
var() float OcclusionCheckInterval;
var transient float LastOcclusionCheckTime;
var export editinline const DrawSoundRadiusComponent PreviewSoundRadius;

native final function Play();
native final function Stop();
native final function bool IsPlaying();
native final function FadeIn(float FadeInDuration, float FadeVolumeLevel);
native final function FadeOut(float FadeOutDuration, float FadeVolumeLevel);
native final function AdjustVolume(float AdjustVolumeDuration, float AdjustVolumeLevel);
native final function AdjustLowPassFiltering(float AdjustLowPassDuration, float AdjustLowPassLevel);
native final function SetFloatParameter(name InName, float InFloat);
native final function SetWaveParameter(name InName, SoundNodeWave InWave);
native final function ResetToDefaults();

delegate OnAudioFinished(AudioComponent AC);

event OcclusionChanged(bool bNowOccluded)
{
	if (bNowOccluded)
	{
		AdjustVolume(OcclusionFadeTime, OcclusionVolumeDuckLevel);
		AdjustLowPassFiltering(OcclusionFadeTime, OcclusionFilterDuckLevel);
	}
	else
	{
		AdjustVolume(OcclusionFadeTime, 1.0);
		AdjustLowPassFiltering(OcclusionFadeTime, 1.0);
	}
}

defaultproperties
{
	bUseOwnerLocation=True
	bAllowSpatialization=True
	FadeInStopTime=-1
	FadeInTargetVolume=1
	FadeOutStopTime=-1
	FadeOutTargetVolume=1
	AdjustVolumeStopTime=-1
	AdjustVolumeTargetVolume=1
	CurrAdjustVolumeTargetVolume=1
	VolumeMultiplier=1
	PitchMultiplier=1
	LowPassMultiplier=1
	AdjustLowPassStartTime=-1
	AdjustLowPassStopTime=-1
	AdjustLowPassTargetLevel=1
	CurrAdjustLowPassLevel=1
	OcclusionVolumeDuckLevel=0.3
	OcclusionFilterDuckLevel=0.3
	OcclusionFadeTime=1
}
