class AmbientSoundSimple extends AmbientSound
	native(Sound)
	hidecategories(Audio);

var() editconst editinline SoundNodeAmbient AmbientProperties;
var const export editinline SoundCue SoundCueInstance;
var const export editinline SoundNodeAmbient SoundNodeInstance;

defaultproperties
{
	Begin Object Name=Sprite
	End Object

	Begin Object Class=DrawSoundRadiusComponent Name=DrawSoundRadius0
	End Object

	Begin Object Class=SoundCue Name=SoundCue0
		SoundGroup=Ambient
	End Object

	Begin Object Class=SoundNodeAmbient Name=SoundNodeAmbient0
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

	Begin Object Name=AudioComponent0
		PreviewSoundRadius=DrawSoundRadius0
	End Object

	SoundCueInstance=SoundCue0
	SoundNodeInstance=SoundNodeAmbient0
	AudioComponent=AudioComponent0
	Components(0)=Sprite
	Components(1)=AudioComponent0
	Components(2)=DrawSoundRadius0
}
