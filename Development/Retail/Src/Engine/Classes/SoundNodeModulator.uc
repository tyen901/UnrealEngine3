class SoundNodeModulator extends SoundNode
	native(Sound)
	editinlinenew
	hidecategories(Object);

var() DistributionFloat.RawDistributionFloat VolumeModulation;
var() DistributionFloat.RawDistributionFloat PitchModulation;

defaultproperties
{
	Begin Object Class=DistributionFloatUniform Name=DistributionVolume
		Min=0.9
		Max=1.1
	End Object
	VolumeModulation=(Distribution=DistributionVolume,Op=2,LookupTableNumElements=2,LookupTableChunkSize=2,LookupTable=(0.9,1.1,0.9,1.1,0.9,1.1))
	Begin Object Class=DistributionFloatUniform Name=DistributionPitch
		Min=0.9
		Max=1.1
	End Object
	PitchModulation=(Distribution=DistributionPitch,Op=2,LookupTableNumElements=2,LookupTableChunkSize=2,LookupTable=(0.9,1.1,0.9,1.1,0.9,1.1))
}
