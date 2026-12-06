class ParticleModuleSubUVDirect extends ParticleModuleSubUVBase
	native
	editinlinenew
	hidecategories(Object);

var(SubUV) DistributionVector.RawDistributionVector SubUVPosition;
var(SubUV) DistributionVector.RawDistributionVector SubUVSize;

defaultproperties
{
	begin object name="DistributionSubImagePosition" class=Engine.DistributionVectorConstant
	end object
	begin object name="DistributionSubImageSize" class=Engine.DistributionVectorConstant
	end object
	SubUVPosition=(Distribution=Distribution=DistributionSubImagePosition,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=3,LookupTable=(0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	SubUVSize=(Distribution=Distribution=DistributionSubImageSize,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=3,LookupTable=(0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	bUpdateModule=true
}
