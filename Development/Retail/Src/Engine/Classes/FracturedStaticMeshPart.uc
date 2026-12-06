class FracturedStaticMeshPart extends FracturedStaticMeshActor
	native
	notplaceable
	hidecategories(Navigation);

var() const editconst export editinline LightEnvironmentComponent LightEnvironment;
var() const editconst export editinline ParticleSystemComponent ParticleComponent;

event RigidBodyCollision(PrimitiveComponent HitComponent, PrimitiveComponent OtherComponent, const out CollisionImpactData RigidCollisionData, int ContactIndex)
{
	Explode();
}

event TakeDamage(int Damage, Controller EventInstigator, Vector HitLocation, Vector Momentum, Class<DamageType> DamageType, optional TraceHitInfo HitInfo, optional Actor DamageCauser)
{
	super.TakeDamage(Damage, EventInstigator, HitLocation, Momentum, DamageType, HitInfo, DamageCauser);
	FracturedStaticMeshComponent.AddImpulse(Normal(Momentum) * DamageType.default.KDamageImpulse, HitLocation);
}

defaultproperties
{
	Begin Object Class=Engine.DynamicLightEnvironmentComponent Name=MyLightEnvironment
	End Object
	Begin Object Name=FracturedStaticMeshComponent0
		bUseVisibleVertsForBounds=true
		LightEnvironment=MyLightEnvironment
		bAllowApproximateOcclusion=false
		bForceDirectLightMap=false
		RBChannel=RBCC_EffectPhysics
		RBCollideWithChannels=(Default=true,GameplayPhysics=true,EffectPhysics=true)
	End Object
	Begin Object Class=Engine.ParticleSystemComponent Name=PartComponent0
	End Object
	LightEnvironment=MyLightEnvironment
	ParticleComponent=PartComponent0
	FracturedStaticMeshComponent=FracturedStaticMeshComponent0
	bNoDelete=false
	bWorldGeometry=false
	bNetInitialRotation=true
	bMovable=true
	bBlockActors=false
	bProjTarget=true
	bNoEncroachCheck=true
	Components=(FracturedStaticMeshComponent0,MyLightEnvironment)
	Physics=PHYS_RigidBody
	TickGroup=TG_PostAsyncWork
	LifeSpan=15.0
	CollisionComponent=FracturedStaticMeshComponent0
}
