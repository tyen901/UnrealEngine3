class ParticleModuleColor extends ParticleModuleColorBase
	native
	editinlinenew
	hidecategories(Object);

var(Color) DistributionVector.RawDistributionVector StartColor;
var(Color) DistributionFloat.RawDistributionFloat StartAlpha;
var(Color) bool bClampAlpha;

defaultproperties
{
	begin object name="DistributionStartColor" class=Engine.DistributionVectorConstant
	end object
	begin object name="DistributionStartAlpha" class=Engine.DistributionFloatConstant
		Constant=1.0000000
	end object
	StartColor=(Distribution=Distribution=DistributionStartColor,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=3,LookupTable=(0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	StartAlpha=(Distribution=Distribution=DistributionStartAlpha,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=1,LookupTable=(1.0000000,1.0000000,1.0000000,1.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	bClampAlpha=true
	bSpawnModule=true
	bCurvesAsColor=true
}
