class ParticleModuleColorOverLife extends ParticleModuleColorBase
	native
	editinlinenew
	hidecategories(Object);

var(Color) DistributionVector.RawDistributionVector ColorOverLife;
var(Color) DistributionFloat.RawDistributionFloat AlphaOverLife;
var(Color) bool bClampAlpha;

defaultproperties
{
	begin object name="DistributionColorOverLife" class=Engine.DistributionVectorConstantCurve
	end object
	begin object name="DistributionAlphaOverLife" class=Engine.DistributionFloatConstant
		Constant=1.0000000
	end object
	ColorOverLife=(Distribution=Distribution=DistributionColorOverLife,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=3,LookupTable=(0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	AlphaOverLife=(Distribution=Distribution=DistributionAlphaOverLife,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=1,LookupTable=(1.0000000,1.0000000,1.0000000,1.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	bClampAlpha=true
	bSpawnModule=true
	bUpdateModule=true
	bCurvesAsColor=true
}
