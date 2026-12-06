class SoundNodeAmbient extends SoundNode
	native(Sound)
	editinlinenew
	hidecategories(Object)
	dependson(SoundNodeAttenuation);

var() SoundNodeAttenuation.SoundDistanceModel DistanceModel;
var() DistributionFloat.RawDistributionFloat MinRadius;
var() DistributionFloat.RawDistributionFloat MaxRadius;
var() DistributionFloat.RawDistributionFloat LPFMinRadius;
var() DistributionFloat.RawDistributionFloat LPFMaxRadius;
var() bool bSpatialize;
var() bool bAttenuate;
var() bool bAttenuateWithLowPassFilter;
var() SoundNodeWave Wave;
var() DistributionFloat.RawDistributionFloat VolumeModulation;
var() DistributionFloat.RawDistributionFloat PitchModulation;

defaultproperties
{
	Begin Object Class=DistributionFloatUniform Name=DistributionMinRadius
		Min=400
		Max=400
	End Object

	Begin Object Class=DistributionFloatUniform Name=DistributionMaxRadius
		Min=5000
		Max=5000
	End Object

	Begin Object Class=DistributionFloatUniform Name=DistributionLPFMinRadius
		Min=1500
		Max=1500
	End Object

	Begin Object Class=DistributionFloatUniform Name=DistributionLPFMaxRadius
		Min=2500
		Max=2500
	End Object

	Begin Object Class=DistributionFloatUniform Name=DistributionVolume
		Min=1
		Max=1
	End Object

	Begin Object Class=DistributionFloatUniform Name=DistributionPitch
		Min=1
		Max=1
	End Object

	MinRadius=(Distribution=DistributionMinRadius,Type=0,Op=2,LookupTableNumElements=2,LookupTableChunkSize=2,LookupTable=(400,400,400,400,400,400),LookupTableTimeScale=0,LookupTableStartTime=0)
	MaxRadius=(Distribution=DistributionMaxRadius,Type=0,Op=2,LookupTableNumElements=2,LookupTableChunkSize=2,LookupTable=(5000,5000,5000,5000,5000,5000),LookupTableTimeScale=0,LookupTableStartTime=0)
	LPFMinRadius=(Distribution=DistributionLPFMinRadius,Type=0,Op=2,LookupTableNumElements=2,LookupTableChunkSize=2,LookupTable=(1500,1500,1500,1500,1500,1500),LookupTableTimeScale=0,LookupTableStartTime=0)
	LPFMaxRadius=(Distribution=DistributionLPFMaxRadius,Type=0,Op=2,LookupTableNumElements=2,LookupTableChunkSize=2,LookupTable=(2500,2500,2500,2500,2500,2500),LookupTableTimeScale=0,LookupTableStartTime=0)
	bSpatialize=True
	bAttenuate=True
	VolumeModulation=(Distribution=DistributionVolume,Type=0,Op=2,LookupTableNumElements=2,LookupTableChunkSize=2,LookupTable=(1,1,1,1,1,1),LookupTableTimeScale=0,LookupTableStartTime=0)
	PitchModulation=(Distribution=DistributionPitch,Type=0,Op=2,LookupTableNumElements=2,LookupTableChunkSize=2,LookupTable=(1,1,1,1,1,1),LookupTableTimeScale=0,LookupTableStartTime=0)
}
