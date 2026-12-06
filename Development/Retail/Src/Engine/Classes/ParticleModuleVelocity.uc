class ParticleModuleVelocity extends ParticleModuleVelocityBase
	native
	editinlinenew
	hidecategories(Object);

var(Velocity) DistributionVector.RawDistributionVector StartVelocity;
var(Velocity) DistributionFloat.RawDistributionFloat StartVelocityRadial;

defaultproperties
{
	begin object name="DistributionStartVelocity" class=Engine.DistributionVectorUniform
	end object
	begin object name="DistributionStartVelocityRadial" class=Engine.DistributionFloatUniform
	end object
	StartVelocity=(Distribution=Distribution=DistributionStartVelocity,Type=0,Op=2,LookupTableNumElements=2,LookupTableChunkSize=6,LookupTable=(0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	StartVelocityRadial=(Distribution=Distribution=DistributionStartVelocityRadial,Type=0,Op=2,LookupTableNumElements=2,LookupTableChunkSize=2,LookupTable=(0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	bSpawnModule=true
}
