class ParticleModuleAccelerationOverLifetime extends ParticleModuleAccelerationBase
	native
	editinlinenew
	hidecategories(Object);

var(Acceleration) DistributionVector.RawDistributionVector AccelOverLife;

defaultproperties
{
	begin object name="DistributionAccelOverLife" class=Engine.DistributionVectorConstantCurve
	end object
	AccelOverLife=(Distribution=Distribution=DistributionAccelOverLife,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=3,LookupTable=(0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	bUpdateModule=true
}
