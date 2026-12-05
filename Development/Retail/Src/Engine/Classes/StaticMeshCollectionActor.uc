class StaticMeshCollectionActor extends StaticMeshActorBase
	native
	config(Engine);

var const export editinline array<StaticMeshComponent> StaticMeshComponents;
var config int MaxStaticMeshComponents;

cpptext
{
	virtual void Serialize(FArchive& Ar);
protected:
	virtual void UpdateComponentsInternal(UBOOL bCollisionUpdate = FALSE);
}

defaultproperties
{
	MaxStaticMeshComponents=1000
}
