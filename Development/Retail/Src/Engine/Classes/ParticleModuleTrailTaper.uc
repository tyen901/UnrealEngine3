class ParticleModuleTrailTaper extends ParticleModuleTrailBase
	native
	editinlinenew
	collapsecategories
	hidecategories(Object);

enum ETrailTaperMethod
{
	PETTM_None,
	PETTM_Full,
	PETTM_Partial
};

var(Taper) ParticleModuleTrailTaper.ETrailTaperMethod TaperMethod;
var(Taper) DistributionFloat.RawDistributionFloat TaperFactor;

defaultproperties
{
	begin object name="DistributionTaperFactor" class=Engine.DistributionFloatConstant
		Constant=1.0000000
	end object
	TaperFactor=(Distribution=Distribution=DistributionTaperFactor,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=1,LookupTable=(1.0000000,1.0000000,1.0000000,1.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
}
