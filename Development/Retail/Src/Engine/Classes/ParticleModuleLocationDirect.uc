class ParticleModuleLocationDirect extends ParticleModuleLocationBase
	native
	editinlinenew
	hidecategories(Object);

var(Location) DistributionVector.RawDistributionVector Location;
var(Location) DistributionVector.RawDistributionVector LocationOffset;
var(Location) DistributionVector.RawDistributionVector ScaleFactor;
var(Location) DistributionVector.RawDistributionVector Direction;

defaultproperties
{
	begin object name="DistributionLocation" class=Engine.DistributionVectorUniform
	end object
	begin object name="DistributionLocationOffset" class=Engine.DistributionVectorConstant
	end object
	begin object name="DistributionScaleFactor" class=Engine.DistributionVectorConstant
		Constant=(X=1.0000000,Y=1.0000000,Z=1.0000000)
	end object
	begin object name="DistributionDirection" class=Engine.DistributionVectorUniform
	end object
	Location=(Distribution=Distribution=DistributionLocation,Type=0,Op=2,LookupTableNumElements=2,LookupTableChunkSize=6,LookupTable=(0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	LocationOffset=(Distribution=Distribution=DistributionLocationOffset,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=3,LookupTable=(0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	ScaleFactor=(Distribution=Distribution=DistributionScaleFactor,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=3,LookupTable=(1.0000000,1.0000000,1.0000000,1.0000000,1.0000000,1.0000000,1.0000000,1.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	Direction=(Distribution=Distribution=DistributionDirection,Type=0,Op=2,LookupTableNumElements=2,LookupTableChunkSize=6,LookupTable=(0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	bSpawnModule=true
	bUpdateModule=true
}
