class AmbientSoundSimpleToggleable extends AmbientSoundSimple;

var repnotify bool bCurrentlyPlaying;
var() bool bFadeOnToggle;
var() float FadeInDuration;
var() float FadeInVolumeLevel;
var() float FadeOutDuration;
var() float FadeOutVolumeLevel;

replication
{
	if (Role == ROLE_Authority)
		bCurrentlyPlaying;
}

simulated event PostBeginPlay()
{
	Super.PostBeginPlay();
	bCurrentlyPlaying = AudioComponent.bAutoPlay;
}

simulated event ReplicatedEvent(name VarName)
{
	if (VarName == 'bCurrentlyPlaying')
	{
		if (bCurrentlyPlaying)
		{
			StartPlaying();
		}
		else
		{
			StopPlaying();
		}
	}
	else
	{
		Super.ReplicatedEvent(VarName);
	}
}

simulated function StartPlaying()
{
	if (bFadeOnToggle)
	{
		AudioComponent.FadeIn(FadeInDuration, FadeInVolumeLevel);
	}
	else
	{
		AudioComponent.Play();
	}
	bCurrentlyPlaying = true;
}

simulated function StopPlaying()
{
	if (bFadeOnToggle)
	{
		AudioComponent.FadeOut(FadeOutDuration, FadeOutVolumeLevel);
	}
	else
	{
		AudioComponent.Stop();
	}
	bCurrentlyPlaying = false;
}

simulated function OnToggle(SeqAct_Toggle Action)
{
	if (Action.InputLinks[0].bHasImpulse || (Action.InputLinks[2].bHasImpulse && !AudioComponent.bWasPlaying))
	{
		StartPlaying();
	}
	else
	{
		StopPlaying();
	}
	ForceNetRelevant();
}

defaultproperties
{
	Begin Object Name=DrawSoundRadius0
	End Object

	Begin Object Name=SoundCue0
	End Object

	Begin Object Name=SoundNodeAmbient0
		Begin Object Name=DistributionLPFMaxRadius
		End Object

		Begin Object Name=DistributionLPFMinRadius
		End Object

		Begin Object Name=DistributionMaxRadius
		End Object

		Begin Object Name=DistributionMinRadius
		End Object

		Begin Object Name=DistributionPitch
		End Object

		Begin Object Name=DistributionVolume
		End Object

		MinRadius=(Distribution=DistributionMinRadius)
		MaxRadius=(Distribution=DistributionMaxRadius)
		LPFMinRadius=(Distribution=DistributionLPFMinRadius)
		LPFMaxRadius=(Distribution=DistributionLPFMaxRadius)
		VolumeModulation=(Distribution=DistributionVolume)
		PitchModulation=(Distribution=DistributionPitch)
	End Object

	Begin Object Name=Sprite
	End Object

	Begin Object Name=AudioComponent0
		PreviewSoundRadius=DrawSoundRadius0
	End Object

	FadeInDuration=1
	FadeInVolumeLevel=1
	FadeOutDuration=1
	SoundCueInstance=SoundCue0
	SoundNodeInstance=SoundNodeAmbient0
	bAutoPlay=False
	AudioComponent=AudioComponent0
	bStatic=False
	bNoDelete=True
	Components(0)=Sprite
	Components(1)=AudioComponent0
	Components(2)=DrawSoundRadius0
}
