class AmbientSoundNonLoop extends AmbientSoundSimple
	native(Sound);

defaultproperties
{
	Begin Object Name=DrawSoundRadius0
		SphereColor=(B=50,G=50,R=240,A=255)
	End Object

	Begin Object Name=SoundCue0
	End Object

	Begin Object Class=SoundNodeAmbientNonLoop Name=SoundNodeAmbientNonLoop0
		Begin Object Name=DistributionDelayTime
		End Object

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

		DelayTime=(Distribution=DistributionDelayTime)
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

	SoundCueInstance=SoundCue0
	SoundNodeInstance=SoundNodeAmbientNonLoop0
	AudioComponent=AudioComponent0
	Components(0)=Sprite
	Components(1)=AudioComponent0
	Components(2)=DrawSoundRadius0
}
