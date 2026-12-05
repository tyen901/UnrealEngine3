class SoundNodeOscillator extends SoundNode
	native(Sound)
	editinlinenew
	hidecategories(Object);

var() DistributionFloat.RawDistributionFloat Amplitude;
var() DistributionFloat.RawDistributionFloat Frequency;
var() DistributionFloat.RawDistributionFloat Offset;
var() DistributionFloat.RawDistributionFloat Center;
var() bool bModulatePitch;
var() bool bModulateVolume;

defaultproperties
{
	Begin Object Class=DistributionFloatUniform Name=DistributionAmplitude
	End Object
	Amplitude=(Distribution=DistributionAmplitude,Op=2,LookupTableNumElements=2,LookupTableChunkSize=2,LookupTable=(0,0,0,0,0,0))
	Begin Object Class=DistributionFloatUniform Name=DistributionFrequency
	End Object
	Frequency=(Distribution=DistributionFrequency,Op=2,LookupTableNumElements=2,LookupTableChunkSize=2,LookupTable=(0,0,0,0,0,0))
	Begin Object Class=DistributionFloatUniform Name=DistributionOffset
	End Object
	Offset=(Distribution=DistributionOffset,Op=2,LookupTableNumElements=2,LookupTableChunkSize=2,LookupTable=(0,0,0,0,0,0))
	Begin Object Class=DistributionFloatUniform Name=DistributionCenter
	End Object
	Center=(Distribution=DistributionCenter,Op=2,LookupTableNumElements=2,LookupTableChunkSize=2,LookupTable=(0,0,0,0,0,0))
}
