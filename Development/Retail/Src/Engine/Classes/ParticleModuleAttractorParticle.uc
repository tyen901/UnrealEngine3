class ParticleModuleAttractorParticle extends ParticleModuleAttractorBase
	native
	editinlinenew
	hidecategories(Object);

enum EAttractorParticleSelectionMethod
{
	EAPSM_Random,
	EAPSM_Sequential
};

var(Attractor) noclear export name EmitterName;
var(Attractor) DistributionFloat.RawDistributionFloat Range;
var(Attractor) bool bStrengthByDistance;
var(Attractor) bool bAffectBaseVelocity;
var(Attractor) bool bRenewSource;
var(Attractor) bool bInheritSourceVel;
var(Attractor) DistributionFloat.RawDistributionFloat Strength;
var(Location) ParticleModuleAttractorParticle.EAttractorParticleSelectionMethod SelectionMethod;
var int LastSelIndex;

defaultproperties
{
	begin object name="DistributionRange" class=Engine.DistributionFloatConstant
	end object
	begin object name="DistributionStrength" class=Engine.DistributionFloatConstant
	end object
	Range=(Distribution=Distribution=DistributionRange,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=1,LookupTable=(0.0000000,0.0000000,0.0000000,0.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	bStrengthByDistance=true
	Strength=(Distribution=Distribution=DistributionStrength,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=1,LookupTable=(0.0000000,0.0000000,0.0000000,0.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	bSpawnModule=true
	bUpdateModule=true
}
