class SoundNodeModulatorContinuous extends SoundNode
	native
	editinlinenew
	collapsecategories
	hidecategories(Object);

var() DistributionFloat.RawDistributionFloat VolumeModulation;
var() DistributionFloat.RawDistributionFloat PitchModulation;

defaultproperties
{
	begin object name="DistributionVolume" class=Engine.DistributionFloatUniform
		Min=1.0000000
		Max=1.0000000
	end object
	begin object name="DistributionPitch" class=Engine.DistributionFloatUniform
		Min=1.0000000
		Max=1.0000000
	end object
	VolumeModulation=(Distribution=Distribution=DistributionVolume,Type=0,Op=2,LookupTableNumElements=2,LookupTableChunkSize=2,LookupTable=(1.0000000,1.0000000,1.0000000,1.0000000,1.0000000,1.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	PitchModulation=(Distribution=Distribution=DistributionPitch,Type=0,Op=2,LookupTableNumElements=2,LookupTableChunkSize=2,LookupTable=(1.0000000,1.0000000,1.0000000,1.0000000,1.0000000,1.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
}
