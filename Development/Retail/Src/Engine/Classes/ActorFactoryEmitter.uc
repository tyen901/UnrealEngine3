class ActorFactoryEmitter extends ActorFactory
	config(Editor)
	collapsecategories
	hidecategories(Object)
	native;

var() ParticleSystem ParticleSystem;
var() export editinline ParticleSystemComponent ParticleSystemPhysX;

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
	GameplayActorClass=class'EmitterSpawnable'
	MenuName="Add Emitter"
	NewActorClass=class'Emitter'
}
