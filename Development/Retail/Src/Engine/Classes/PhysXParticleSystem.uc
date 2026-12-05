class PhysXParticleSystem extends Object
	native(Particle)
	hidecategories(Object);

enum ESimulationMethod
{
	ESM_SPH,
	ESM_NO_PARTICLE_INTERACTION,
	ESM_MIXED_MODE
};

enum EPacketSizeMultiplier
{
	EPSM_4,
	EPSM_8,
	EPSM_16,
	EPSM_32,
	EPSM_64,
	EPSM_128
};

var(Buffer) int MaxParticles;
var(Collision) float CollisionDistance;
var(Collision) float RestitutionWithStaticShapes;
var(Collision) float RestitutionWithDynamicShapes;
var(Collision) float FrictionWithStaticShapes;
var(Collision) float FrictionWithDynamicShapes;
var(Collision) bool bDynamicCollision;
var(Dynamics) bool bDisableGravity;
var(SdkExpert) bool bStaticCollision;
var(SdkExpert) bool bTwoWayCollision;
var transient bool bDestroy;
var transient bool bSyncFailed;
var transient bool bIsInGame;
var(Dynamics) float MaxMotionDistance;
var(Dynamics) float Damping;
var(Dynamics) vector ExternalAcceleration;
var(SdkExpert) ESimulationMethod SimulationMethod;
var(SdkExpert) EPacketSizeMultiplier PacketSizeMultiplier;
var(SdkExpert) float RestParticleDistance;
var(SdkExpert) float RestDensity;
var(SdkExpert) float KernelRadiusMultiplier;
var(SdkExpert) float Stiffness;
var(SdkExpert) float Viscosity;
var(SdkExpert) float CollisionResponseCoefficient;
var(SdkExpert) int ParticleReserve;
var native pointer CascadeScene {class FRBPhysScene};
var native pointer PSys {class FPhysXParticleSystem};

defaultproperties
{
	MaxParticles=32767
	CollisionDistance=10.0
	RestitutionWithStaticShapes=0.5
	RestitutionWithDynamicShapes=0.5
	FrictionWithStaticShapes=0.05
	FrictionWithDynamicShapes=0.5
	bDynamicCollision=true
	bStaticCollision=true
	MaxMotionDistance=64.0
	SimulationMethod=ESM_NO_PARTICLE_INTERACTION
	PacketSizeMultiplier=EPSM_16
	RestParticleDistance=64.0
	RestDensity=1000.0
	KernelRadiusMultiplier=2.0
	Stiffness=20.0
	Viscosity=6.0
	CollisionResponseCoefficient=0.2
}
