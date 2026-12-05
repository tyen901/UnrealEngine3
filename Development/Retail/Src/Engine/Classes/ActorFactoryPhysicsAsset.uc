class ActorFactoryPhysicsAsset extends ActorFactory
	config(Editor)
	collapsecategories
	hidecategories(Object)
	native;

var() PhysicsAsset PhysicsAsset;
var() SkeletalMesh SkeletalMesh;
var() bool bStartAwake;
var() bool bDamageAppliesImpulse;
var() bool bNotifyRigidBodyCollision;
var() bool bUseCompartment;
var() bool bCastDynamicShadow;
var() vector InitialVelocity;
var() vector DrawScale3D;

cpptext
{
	virtual AActor* CreateActor(const FVector* const Location, const FRotator* const Rotation,
		const class USeqAct_ActorFactory* const ActorFactoryData) override;
	virtual UBOOL CanCreateActor(FString& OutErrorMsg) override;
	virtual void AutoFillFields(class USelection* Selection) override;
	virtual FString GetMenuName() override;
	virtual void PreSave() override;
}

defaultproperties
{
	bStartAwake=true
	bDamageAppliesImpulse=true
	bCastDynamicShadow=true
	DrawScale3D=(X=1,Y=1,Z=1)
	GameplayActorClass=class'KAssetSpawnable'
	MenuName="Add PhysicsAsset"
	NewActorClass=class'KAsset'
}
