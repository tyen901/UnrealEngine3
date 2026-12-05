class ActorFactoryDecal extends ActorFactory
	config(Editor)
	native(Decal);

var() MaterialInterface DecalMaterial;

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
	MenuName="Add Decal"
	NewActorClass=class'DecalActor'
}
