class SoundNodeAmbientNonLoop extends SoundNodeAmbient
	native(Sound)
	editinlinenew
	hidecategories(Object);

struct native AmbientSoundSlot
{
	var() SoundNodeWave Wave;
	var() float PitchScale;
	var() float VolumeScale;
	var() float Weight;

	structdefaultproperties
	{
		PitchScale=1
		VolumeScale=1
		Weight=1
	}
};

var() DistributionFloat.RawDistributionFloat DelayTime;
var() array<AmbientSoundSlot> SoundSlots;

defaultproperties
{
	Begin Object Class=DistributionFloatUniform Name=DistributionDelayTime
		Min=1
		Max=1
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

	DelayTime=(Distribution=DistributionDelayTime,Type=0,Op=2,LookupTableNumElements=2,LookupTableChunkSize=2,LookupTable=(1,1,1,1,1,1),LookupTableTimeScale=0,LookupTableStartTime=0)
	MinRadius=(Distribution=DistributionMinRadius)
	MaxRadius=(Distribution=DistributionMaxRadius)
	LPFMinRadius=(Distribution=DistributionLPFMinRadius)
	LPFMaxRadius=(Distribution=DistributionLPFMaxRadius)
	VolumeModulation=(Distribution=DistributionVolume)
	PitchModulation=(Distribution=DistributionPitch)
}
