class ActorFactoryAI extends ActorFactory
	native
	config(Editor);

var() class<AIController> ControllerClass;
var() class<Pawn> PawnClass;
var() string PawnName;
var() bool bGiveDefaultInventory;
var() array<class<Inventory> > InventoryList;
var() int TeamIndex;

cpptext
{
	virtual AActor* CreateActor(const FVector* const Location, const FRotator* const Rotation,
		const class USeqAct_ActorFactory* const ActorFactoryData);
}

defaultproperties
{
	ControllerClass=class'AIController'
	TeamIndex=255
	bPlaceable=false
}
