class ParticleModuleTrailSource extends ParticleModuleTrailBase
	native
	editinlinenew
	hidecategories(Object);

enum ETrail2SourceMethod
{
	PET2SRCM_Default,
	PET2SRCM_Particle,
	PET2SRCM_Actor
};

var(Source) ParticleModuleTrailSource.ETrail2SourceMethod SourceMethod;
var(Source) ParticleModule.EParticleSourceSelectionMethod SelectionMethod;
var(Source) name SourceName;
var(Source) DistributionFloat.RawDistributionFloat SourceStrength;
var(Source) bool bLockSourceStength;
var(Source) bool bInheritRotation;
var(Source) int SourceOffsetCount;
var(Source) editfixedsize array<Vector> SourceOffsetDefaults;

defaultproperties
{
	begin object name="DistributionSourceStrength" class=Engine.DistributionFloatConstant
		Constant=100.0000000
	end object
	SelectionMethod=EPSSM_Sequential
	SourceStrength=(Distribution=Distribution=DistributionSourceStrength,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=1,LookupTable=(100.0000000,100.0000000,100.0000000,100.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
}
