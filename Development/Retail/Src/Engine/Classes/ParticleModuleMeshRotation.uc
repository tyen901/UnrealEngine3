class ParticleModuleMeshRotation extends ParticleModuleRotationBase
	native
	editinlinenew
	hidecategories(Object);

var(Rotation) DistributionVector.RawDistributionVector StartRotation;
var(Rotation) bool bInheritParent;

defaultproperties
{
	begin object name="DistributionStartRotation" class=Engine.DistributionVectorUniform
		Max=(X=360.0000000,Y=360.0000000,Z=360.0000000)
	end object
	StartRotation=(Distribution=Distribution=DistributionStartRotation,Type=0,Op=2,LookupTableNumElements=2,LookupTableChunkSize=6,LookupTable=(0.0000000,360.0000000,0.0000000,0.0000000,0.0000000,360.0000000,360.0000000,360.0000000,0.0000000,0.0000000,0.0000000,360.0000000,360.0000000,360.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	bSpawnModule=true
}
