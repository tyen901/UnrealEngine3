class SoundNodeLooping extends SoundNode
	native(Sound)
	editinlinenew
	hidecategories(Object);

var() bool bLoopIndefinitely;
var() DistributionFloat.RawDistributionFloat LoopCount;

defaultproperties
{
	Begin Object Class=DistributionFloatUniform Name=DistributionLoopCount
		Min=1000000
		Max=1000000
	End Object
	LoopCount=(Distribution=DistributionLoopCount,Op=2,LookupTableNumElements=2,LookupTableChunkSize=2,LookupTable=(1000000,1000000,1000000,1000000,1000000,1000000))
	bLoopIndefinitely=True
}
