class ParticleModuleAcceleration extends ParticleModuleAccelerationBase
	native
	editinlinenew
	hidecategories(Object);

var(Acceleration) DistributionVector.RawDistributionVector Acceleration;

defaultproperties
{
	begin object name="DistributionAcceleration" class=Engine.DistributionVectorUniform
	end object
	Acceleration=(Distribution=Distribution=DistributionAcceleration,Type=0,Op=2,LookupTableNumElements=2,LookupTableChunkSize=6,LookupTable=(0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	bSpawnModule=true
	bUpdateModule=true
}
