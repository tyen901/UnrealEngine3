class StaticMeshActorBase extends Actor
	native
	abstract;

cpptext
{
	virtual void PostBeginPlay();
}

defaultproperties
{
	bStatic=True
	bWorldGeometry=True
	bRouteBeginPlayEvenIfStatic=False
	bGameRelevant=True
	bMovable=False
	bCollideActors=True
	bBlockActors=True
	bEdShouldSnap=True
}
