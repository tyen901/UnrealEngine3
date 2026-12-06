class ParticleModuleAttractorPoint extends ParticleModuleAttractorBase
	native
	editinlinenew
	hidecategories(Object);

var(Attractor) DistributionVector.RawDistributionVector Position;
var(Attractor) DistributionFloat.RawDistributionFloat Range;
var(Attractor) DistributionFloat.RawDistributionFloat Strength;
var(Attractor) bool StrengthByDistance;
var(Attractor) bool bAffectBaseVelocity;
var(Attractor) bool bOverrideVelocity;

defaultproperties
{
	begin object name="DistributionPosition" class=Engine.DistributionVectorConstant
	end object
	begin object name="DistributionRange" class=Engine.DistributionFloatConstant
	end object
	begin object name="DistributionStrength" class=Engine.DistributionFloatConstant
	end object
	Position=(Distribution=Distribution=DistributionPosition,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=3,LookupTable=(0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	Range=(Distribution=Distribution=DistributionRange,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=1,LookupTable=(0.0000000,0.0000000,0.0000000,0.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	Strength=(Distribution=Distribution=DistributionStrength,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=1,LookupTable=(0.0000000,0.0000000,0.0000000,0.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	StrengthByDistance=true
	bUpdateModule=true
	bSupported3DDrawMode=true
}
