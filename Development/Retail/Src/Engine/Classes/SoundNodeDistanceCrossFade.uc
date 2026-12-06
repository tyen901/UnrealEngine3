class SoundNodeDistanceCrossFade extends SoundNode
	native
	editinlinenew
	collapsecategories
	hidecategories(Object);

struct native DistanceDatum
{
	var() DistributionFloat.RawDistributionFloat FadeInDistance;
	var() DistributionFloat.RawDistributionFloat FadeOutDistance;
	var() float Volume;

	structdefaultproperties
	{
		FadeInDistance=(Distribution=none,Type=0,Op=0,LookupTableNumElements=0,LookupTableChunkSize=0,LookupTable=none,LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
		FadeOutDistance=(Distribution=none,Type=0,Op=0,LookupTableNumElements=0,LookupTableChunkSize=0,LookupTable=none,LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
		Volume=1.0000000
	}
};

var() editfixedsize export array<export DistanceDatum> CrossFadeInput;
