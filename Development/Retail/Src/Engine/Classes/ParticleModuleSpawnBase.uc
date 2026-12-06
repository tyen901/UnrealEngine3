class ParticleModuleSpawnBase extends ParticleModule
	abstract
	native
	editinlinenew
	hidecategories(Object);

var(Spawn) bool bProcessSpawnRate;
var(Burst) bool bProcessBurstList;

defaultproperties
{
	bProcessSpawnRate=true
	bProcessBurstList=true
}
