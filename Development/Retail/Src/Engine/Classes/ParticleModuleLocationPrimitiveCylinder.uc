class ParticleModuleLocationPrimitiveCylinder extends ParticleModuleLocationPrimitiveBase
	native
	editinlinenew
	hidecategories(Object);

enum CylinderHeightAxis
{
	PMLPC_HEIGHTAXIS_X,
	PMLPC_HEIGHTAXIS_Y,
	PMLPC_HEIGHTAXIS_Z
};

var(Location) bool RadialVelocity;
var(Location) DistributionFloat.RawDistributionFloat StartRadius;
var(Location) DistributionFloat.RawDistributionFloat StartHeight;
var(Location) ParticleModuleLocationPrimitiveCylinder.CylinderHeightAxis HeightAxis;

defaultproperties
{
	begin object name="DistributionStartRadius" class=Engine.DistributionFloatConstant
		Constant=50.0000000
	end object
	begin object name="DistributionStartHeight" class=Engine.DistributionFloatConstant
		Constant=50.0000000
	end object
	begin object name="DistributionVelocityScale"
	end object
	begin object name="DistributionStartLocation"
	end object
	RadialVelocity=true
	StartRadius=(Distribution=Distribution=DistributionStartRadius,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=1,LookupTable=(50.0000000,50.0000000,50.0000000,50.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	StartHeight=(Distribution=Distribution=DistributionStartHeight,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=1,LookupTable=(50.0000000,50.0000000,50.0000000,50.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	HeightAxis=PMLPC_HEIGHTAXIS_Z
	VelocityScale=(Distribution=Distribution=DistributionVelocityScale)
	StartLocation=(Distribution=Distribution=DistributionStartLocation)
	bSupported3DDrawMode=true
}
