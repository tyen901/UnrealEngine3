class ParticleModuleLifetime extends ParticleModuleLifetimeBase
	native
	editinlinenew
	hidecategories(Object);

var(Lifetime) DistributionFloat.RawDistributionFloat Lifetime;

defaultproperties
{
	begin object name="DistributionLifetime" class=Engine.DistributionFloatUniform
	end object
	Lifetime=(Distribution=Distribution=DistributionLifetime,Type=0,Op=2,LookupTableNumElements=2,LookupTableChunkSize=2,LookupTable=(0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	bSpawnModule=true
}
