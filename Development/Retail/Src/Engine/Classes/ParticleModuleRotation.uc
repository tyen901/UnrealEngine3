class ParticleModuleRotation extends ParticleModuleRotationBase
	native
	editinlinenew
	hidecategories(Object);

var(Rotation) DistributionFloat.RawDistributionFloat StartRotation;

defaultproperties
{
	begin object name="DistributionStartRotation" class=Engine.DistributionFloatUniform
		Max=1.0000000
	end object
	StartRotation=(Distribution=Distribution=DistributionStartRotation,Type=0,Op=2,LookupTableNumElements=2,LookupTableChunkSize=2,LookupTable=(0.0000000,1.0000000,0.0000000,1.0000000,0.0000000,1.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	bSpawnModule=true
}
