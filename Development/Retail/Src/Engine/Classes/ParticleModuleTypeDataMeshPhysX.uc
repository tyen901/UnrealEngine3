class ParticleModuleTypeDataMeshPhysX extends ParticleModuleTypeDataMesh
	native
	editinlinenew
	collapsecategories
	hidecategories(Object)
	dependson(ParticleModuleTypeDataPhysX);

enum EPhysXMeshRotationMethod
{
	PMRM_Disabled,
	PMRM_Spherical,
	PMRM_Box,
	PMRM_LongBox,
	PMRM_FlatBox,
	PMRM_Velocity
};

var(PhysXEmitter) PhysXParticleSystem PhysXParSys;
var(PhysXEmitter) ParticleModuleTypeDataMeshPhysX.EPhysXMeshRotationMethod PhysXRotationMethod;
var(PhysXEmitter) float FluidRotationCoefficient;
var native Pointer RenderInstance;
var(PhysXEmitter) ParticleModuleTypeDataPhysX.PhysXEmitterVerticalLodProperties VerticalLod;

defaultproperties
{
	PhysXRotationMethod=PMRM_Spherical
	FluidRotationCoefficient=5.0000000
	VerticalLod=(WeightForFifo=1.0000000,WeightForSpawnLod=1.0000000,SpawnLodRateVsLifeBias=1.0000000,RelativeFadeoutTime=0.0000000)
}
