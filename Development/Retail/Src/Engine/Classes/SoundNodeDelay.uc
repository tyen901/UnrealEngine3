class SoundNodeDelay extends SoundNode
	native(Sound)
	editinlinenew
	hidecategories(Object);

var() DistributionFloat.RawDistributionFloat DelayDuration;

defaultproperties
{
	Begin Object Class=DistributionFloatUniform Name=DistributionDelayDuration
	End Object
	DelayDuration=(Distribution=DistributionDelayDuration,Op=2,LookupTableNumElements=2,LookupTableChunkSize=2,LookupTable=(0,0,0,0,0,0))
}
