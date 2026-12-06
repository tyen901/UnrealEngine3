class ParticleModuleLocation extends ParticleModuleLocationBase
	native
	editinlinenew
	hidecategories(Object);

var(Location) DistributionVector.RawDistributionVector StartLocation;

defaultproperties
{
	begin object name="DistributionStartLocation" class=Engine.DistributionVectorUniform
	end object
	StartLocation=(Distribution=Distribution=DistributionStartLocation,Type=0,Op=2,LookupTableNumElements=2,LookupTableChunkSize=6,LookupTable=(0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	bSpawnModule=true
	bSupported3DDrawMode=true
}
