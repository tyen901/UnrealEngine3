class ActorFactory extends Object
	native
	abstract
	config(Editor)
	editinlinenew
	collapsecategories
	hidecategories(Object);

var class<Actor> GameplayActorClass;
var string MenuName;
var config int MenuPriority;
var class<Actor> NewActorClass;
var bool bPlaceable;
var(Spawning) bool bSpawnInSameLevel;
var string SpecificGameName;

cpptext
{
	virtual AActor* CreateActor(const FVector* const Location, const FRotator* const Rotation,
		const class USeqAct_ActorFactory* const ActorFactoryData);
	virtual UBOOL CanCreateActor(FString& OutErrorMsg);
	virtual void AutoFillFields(class USelection* Selection) {}
	virtual FString GetMenuName() { return MenuName; }
	virtual AActor* GetDefaultActor();

protected:
	UBOOL IsEnoughRoomToSpawnPawn(const FVector* const Location,
		const class USeqAct_ActorFactory* const ActorFactoryData) const;
}

defaultproperties
{
	MenuName="Add Actor"
	NewActorClass=class'Actor'
	bPlaceable=true
}
