class ActorFactoryArchetype extends ActorFactory
	config(Editor)
	native;

var() Actor ArchetypeActor;

cpptext
{
	virtual AActor* CreateActor(const FVector* const Location, const FRotator* const Rotation,
		const class USeqAct_ActorFactory* const ActorFactoryData) override;
	virtual UBOOL CanCreateActor(FString& OutErrorMsg) override;
	virtual void AutoFillFields(class USelection* Selection) override;
	virtual FString GetMenuName() override;
	virtual AActor* GetDefaultActor() override;
}

defaultproperties
{
	MenuName="Add Archetype"
}
