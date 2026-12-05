class ActorFactoryAmbientSoundSimple extends ActorFactory
	config(Editor)
	collapsecategories
	hidecategories(Object)
	native;

var() SoundNodeWave SoundNodeWave;

cpptext
{
	virtual AActor* CreateActor(const FVector* const Location, const FRotator* const Rotation,
		const class USeqAct_ActorFactory* const ActorFactoryData) override;
	virtual UBOOL CanCreateActor(FString& OutErrorMsg) override;
	virtual void AutoFillFields(class USelection* Selection) override;
	virtual FString GetMenuName() override;
	void SetSoundSlot(class AAmbientSoundSimple* NewSound);
}

defaultproperties
{
	MenuName="Add AmbientSoundSimple"
	NewActorClass=class'AmbientSoundSimple'
}
