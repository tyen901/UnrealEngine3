class ActorFactoryAmbientSound extends ActorFactory
	config(Editor)
	collapsecategories
	hidecategories(Object)
	native;

var() SoundCue AmbientSoundCue;

cpptext
{
	virtual AActor* CreateActor(const FVector* const Location, const FRotator* const Rotation,
		const class USeqAct_ActorFactory* const ActorFactoryData) override;
	virtual UBOOL CanCreateActor(FString& OutErrorMsg) override;
	virtual void AutoFillFields(class USelection* Selection) override;
	virtual FString GetMenuName() override;
	void SetSoundCue(class AAmbientSound* NewSound);
}

defaultproperties
{
	MenuName="Add AmbientSound"
	NewActorClass=class'AmbientSound'
}
