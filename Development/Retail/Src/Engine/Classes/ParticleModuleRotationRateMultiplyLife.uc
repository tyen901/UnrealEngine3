class ParticleModuleRotationRateMultiplyLife extends ParticleModuleRotationRateBase
	native
	editinlinenew
	hidecategories(Object);

var(Rotation) DistributionFloat.RawDistributionFloat LifeMultiplier;

defaultproperties
{
	begin object name="DistributionLifeMultiplier" class=Engine.DistributionFloatConstant
	end object
	LifeMultiplier=(Distribution=Distribution=DistributionLifeMultiplier,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=1,LookupTable=(0.0000000,0.0000000,0.0000000,0.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	bSpawnModule=true
	bUpdateModule=true
}
