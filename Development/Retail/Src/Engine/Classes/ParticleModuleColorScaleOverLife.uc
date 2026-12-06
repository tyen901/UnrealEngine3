class ParticleModuleColorScaleOverLife extends ParticleModuleColorBase
	native
	editinlinenew
	hidecategories(Object);

var(Color) DistributionVector.RawDistributionVector ColorScaleOverLife;
var(Color) DistributionFloat.RawDistributionFloat AlphaScaleOverLife;
var(Color) bool bEmitterTime;

defaultproperties
{
	begin object name="DistributionColorScaleOverLife" class=Engine.DistributionVectorConstantCurve
	end object
	begin object name="DistributionAlphaScaleOverLife" class=Engine.DistributionFloatConstant
		Constant=1.0000000
	end object
	ColorScaleOverLife=(Distribution=Distribution=DistributionColorScaleOverLife,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=3,LookupTable=(0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	AlphaScaleOverLife=(Distribution=Distribution=DistributionAlphaScaleOverLife,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=1,LookupTable=(1.0000000,1.0000000,1.0000000,1.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	bSpawnModule=true
	bUpdateModule=true
}
