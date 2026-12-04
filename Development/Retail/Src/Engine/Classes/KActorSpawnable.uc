class KActorSpawnable extends KActor
	native
	notplaceable;

simulated function Initialize()
{
	SetHidden(false);
	StaticMeshComponent.SetHidden(false);
	SetPhysics(PHYS_RigidBody);
	SetCollision(true, false);
}

simulated function Recycle()
{
	SetHidden(true);
	StaticMeshComponent.SetHidden(true);
	SetPhysics(PHYS_None);
	SetCollision(false, false);
	ClearTimer('Recycle');
}

native function ResetComponents();

cpptext
{
	virtual void ResetComponents();
}

defaultproperties
{
	Begin Object Name=StaticMeshComponent0
		LightEnvironment=MyLightEnvironment
	End Object

	StaticMeshComponent=StaticMeshComponent0
	LightEnvironment=MyLightEnvironment
	bNoDelete=False
	Components(0)=MyLightEnvironment
	Components(1)=StaticMeshComponent0
	CollisionComponent=StaticMeshComponent0
}
