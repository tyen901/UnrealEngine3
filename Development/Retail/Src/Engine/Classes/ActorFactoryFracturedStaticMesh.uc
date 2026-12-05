class ActorFactoryFracturedStaticMesh extends ActorFactory
	config(Editor)
	native;

var() FracturedStaticMesh FracturedStaticMesh;
var() vector DrawScale3D;

cpptext
{
	virtual AActor* CreateActor(const FVector* const Location, const FRotator* const Rotation,
		const class USeqAct_ActorFactory* const ActorFactoryData) override;
	virtual UBOOL CanCreateActor(FString& OutErrorMsg) override;
	virtual void AutoFillFields(class USelection* Selection) override;
	virtual FString GetMenuName() override;
}

defaultproperties
{
	DrawScale3D=(X=1,Y=1,Z=1)
	MenuName="Add FracturedStaticMesh"
	NewActorClass=class'FracturedStaticMeshActor'
}
