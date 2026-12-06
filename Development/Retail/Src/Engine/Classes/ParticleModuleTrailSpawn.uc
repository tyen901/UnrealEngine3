class ParticleModuleTrailSpawn extends ParticleModuleTrailBase
	native
	editinlinenew
	hidecategories(Object);

enum ETrail2SpawnMethod
{
	PET2SM_Emitter,
	PET2SM_Velocity,
	PET2SM_Distance
};

var(Spawn) noclear export editinline DistributionFloatParticleParameter SpawnDistanceMap;
var(Spawn) float MinSpawnVelocity;

defaultproperties
{
	begin object name="DistributionSpawnDistanceMap" class=Engine.DistributionFloatParticleParameter
		MinInput=10.0000000
		MaxInput=100.0000000
		MinOutput=1.0000000
		MaxOutput=5.0000000
		Constant=1.0000000
	end object
	SpawnDistanceMap=DistributionSpawnDistanceMap
}
