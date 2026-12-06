class ParticleModuleKillBox extends ParticleModuleKillBase
	native
	editinlinenew
	hidecategories(Object);

var(Kill) DistributionVector.RawDistributionVector LowerLeftCorner;
var(Kill) DistributionVector.RawDistributionVector UpperRightCorner;
var(Kill) bool bAbsolute;
var(Kill) bool bKillInside;

defaultproperties
{
	begin object name="DistributionLowerLeftCorner" class=Engine.DistributionVectorConstant
	end object
	begin object name="DistributionUpperRightCorner" class=Engine.DistributionVectorConstant
	end object
	LowerLeftCorner=(Distribution=Distribution=DistributionLowerLeftCorner,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=3,LookupTable=(0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	UpperRightCorner=(Distribution=Distribution=DistributionUpperRightCorner,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=3,LookupTable=(0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	bUpdateModule=true
	bSupported3DDrawMode=true
}
