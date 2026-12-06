class ParticleModuleSpawnPerUnit extends ParticleModuleSpawnBase
	native
	editinlinenew
	hidecategories(Object);

var(Spawn) float UnitScalar;
var(Spawn) DistributionFloat.RawDistributionFloat SpawnPerUnit;
var(Spawn) bool bIgnoreSpawnRateWhenMoving;
var(Spawn) float MovementTolerance;

defaultproperties
{
	begin object name="RequiredDistributionSpawnPerUnit" class=Engine.DistributionFloatConstant
	end object
	UnitScalar=50.0000000
	SpawnPerUnit=(Distribution=Distribution=RequiredDistributionSpawnPerUnit,Type=0,Op=1,LookupTableNumElements=1,LookupTableChunkSize=1,LookupTable=(0.0000000,0.0000000,0.0000000,0.0000000),LookupTableTimeScale=0.0000000,LookupTableStartTime=0.0000000)
	MovementTolerance=0.1000000
	bSpawnModule=true
}
