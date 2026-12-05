class ActorFactoryDynamicSM extends ActorFactory
	config(Editor)
	abstract
	native;

var() StaticMesh StaticMesh;
var() vector DrawScale3D;
var() bool bNoEncroachCheck;
var() bool bNotifyRigidBodyCollision;
var() bool bUseCompartment;
var() bool bCastDynamicShadow;
var() ECollisionType CollisionType;

cpptext
{
	virtual AActor* CreateActor(const FVector* const Location, const FRotator* const Rotation,
		const class USeqAct_ActorFactory* const ActorFactoryData) override;
	virtual UBOOL CanCreateActor(FString& OutErrorMsg) override;
	virtual void AutoFillFields(class USelection* Selection) override;
	virtual FString GetMenuName() override;
	virtual void PostLoad() override;
}

defaultproperties
{
	DrawScale3D=(X=1,Y=1,Z=1)
	bCastDynamicShadow=true
	CollisionType=COLLIDE_NoCollision
}
