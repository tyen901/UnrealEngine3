class MusicTrackDataStructures extends Object
	native;

struct native MusicTrackParamStruct
{
	var() float FadeInTime;
	var() float FadeInVolumeLevel;
	var() float DelayBetweenOldAndNewTrack;
	var() float FadeOutTime;
	var() float FadeOutVolumeLevel;

	structdefaultproperties
	{
		FadeInTime=5.0
		FadeInVolumeLevel=1.0
		FadeOutTime=5.0
	}
};

struct native MusicTrackStruct
{
	var() MusicTrackParamStruct Params;
	var() name TrackType;
	var() SoundCue TheSoundCue;
	var() bool bAutoPlay;
};
