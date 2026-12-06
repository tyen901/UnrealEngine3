class ParticleModuleVelocityOverLifetime extends ParticleModuleVelocityBase
	native
	editinlinenew
	hidecategories(Object);

var(Velocity) DistributionVector.RawDistributionVector VelOverLife;
var(Velocity) export bool Absolute;

defaultproperties
{
	begin object name="DistributionVelOverLife" class=Engine.DistributionVectorConstantCurve
	end object
	VelOverLife=(Distribution=Distribution=DistributionVelOverLife,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=3,LookupTable=(0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000,0.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	bSpawnModule=true
	bUpdateModule=true
}
