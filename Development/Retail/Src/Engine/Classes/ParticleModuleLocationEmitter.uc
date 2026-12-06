class ParticleModuleLocationEmitter extends ParticleModuleLocationBase
	native
	editinlinenew
	hidecategories(Object);

enum ELocationEmitterSelectionMethod
{
	ELESM_Random,
	ELESM_Sequential
};

var(Location) noclear export name EmitterName;
var(Location) ParticleModuleLocationEmitter.ELocationEmitterSelectionMethod SelectionMethod;
var(Location) bool InheritSourceVelocity;
var(Location) bool bInheritSourceRotation;
var(Location) float InheritSourceVelocityScale;
var(Location) float InheritSourceRotationScale;

defaultproperties
{
	InheritSourceVelocityScale=1.0000000
	InheritSourceRotationScale=1.0000000
	bSpawnModule=true
}
