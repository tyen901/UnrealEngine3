class SoundNodeAttenuation extends SoundNode
	native
	editinlinenew
	hidecategories(Object);

enum SoundDistanceModel
{
	ATTENUATION_Linear,
	ATTENUATION_Logarithmic,
	ATTENUATION_Inverse,
	ATTENUATION_LogReverse,
	ATTENUATION_NaturalSound
};

var() SoundDistanceModel DistanceModel;
var() DistributionFloat.RawDistributionFloat MinRadius;
var() DistributionFloat.RawDistributionFloat MaxRadius;
var() float dBAttenuationAtMax;
var() DistributionFloat.RawDistributionFloat LPFMinRadius;
var() DistributionFloat.RawDistributionFloat LPFMaxRadius;
var() bool bSpatialize;
var() bool bAttenuate;
var() bool bAttenuateWithLowPassFilter;

defaultproperties
{
	Begin Object Class=DistributionFloatUniform Name=DistributionLPFMaxRadius
		Min=5000
		Max=5000
	End Object

	Begin Object Class=DistributionFloatUniform Name=DistributionLPFMinRadius
		Min=1500
		Max=1500
	End Object

	Begin Object Class=DistributionFloatUniform Name=DistributionMaxRadius
		Min=5000
		Max=5000
	End Object

	Begin Object Class=DistributionFloatUniform Name=DistributionMinRadius
		Min=400
		Max=400
	End Object

	MinRadius=(Distribution=DistributionMinRadius,Type=0,Op=2,LookupTableNumElements=2,LookupTableChunkSize=2,LookupTable=(400,400,400,400,400,400),LookupTableTimeScale=0,LookupTableStartTime=0)
	MaxRadius=(Distribution=DistributionMaxRadius,Type=0,Op=2,LookupTableNumElements=2,LookupTableChunkSize=2,LookupTable=(5000,5000,5000,5000,5000,5000),LookupTableTimeScale=0,LookupTableStartTime=0)
	dBAttenuationAtMax=-60
	LPFMinRadius=(Distribution=DistributionLPFMinRadius,Type=0,Op=2,LookupTableNumElements=2,LookupTableChunkSize=2,LookupTable=(1500,1500,1500,1500,1500,1500),LookupTableTimeScale=0,LookupTableStartTime=0)
	LPFMaxRadius=(Distribution=DistributionLPFMaxRadius,Type=0,Op=2,LookupTableNumElements=2,LookupTableChunkSize=2,LookupTable=(5000,5000,5000,5000,5000,5000),LookupTableTimeScale=0,LookupTableStartTime=0)
	bSpatialize=True
	bAttenuate=True
	bAttenuateWithLowPassFilter=True
}
