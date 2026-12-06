class ParticleModuleLocationPrimitiveSphere extends ParticleModuleLocationPrimitiveBase
	native
	editinlinenew
	hidecategories(Object);

var(Location) DistributionFloat.RawDistributionFloat StartRadius;

defaultproperties
{
	begin object name="DistributionStartRadius" class=Engine.DistributionFloatConstant
		Constant=50.0000000
	end object
	begin object name="DistributionVelocityScale"
	end object
	begin object name="DistributionStartLocation"
	end object
	StartRadius=(Distribution=Distribution=DistributionStartRadius,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=1,LookupTable=(50.0000000,50.0000000,50.0000000,50.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	VelocityScale=(Distribution=Distribution=DistributionVelocityScale)
	StartLocation=(Distribution=Distribution=DistributionStartLocation)
	bSupported3DDrawMode=true
}
