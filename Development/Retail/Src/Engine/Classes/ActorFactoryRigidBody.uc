class ActorFactoryRigidBody extends ActorFactoryDynamicSM
	config(Editor)
	collapsecategories
	hidecategories(Object)
	native;

var() bool bStartAwake;
var() bool bDamageAppliesImpulse;
var() bool bLocalSpaceInitialVelocity;
var() vector InitialVelocity;
var() export editinline DistributionVector AdditionalVelocity;
var() export editinline DistributionVector InitialAngularVelocity;
var() ERBCollisionChannel RBChannel;

cpptext
{
	virtual AActor* CreateActor(const FVector* const Location, const FRotator* const Rotation,
		const class USeqAct_ActorFactory* const ActorFactoryData) override;
	virtual UBOOL CanCreateActor(FString& OutErrorMsg) override;
	virtual void PostLoad() override;
}

defaultproperties
{
	bStartAwake=true
	bDamageAppliesImpulse=true
	RBChannel=RBCC_GameplayPhysics
	bNoEncroachCheck=true
	CollisionType=COLLIDE_BlockAll
	GameplayActorClass=class'KActorSpawnable'
	MenuName="Add RigidBody"
	NewActorClass=class'KActor'
}
