class Checkpoint extends NavigationPoint
	native
	abstract
	hidecategories(Navigation, Lighting, LightColor, Force);

cpptext
{
	virtual void Serialize(FArchive& Ar);
}

var const export editinline RequestedTextureResources CheckpointTextureResources;

defaultproperties
{
	Begin Object Name=Arrow
	End Object

	Begin Object Name=CollisionCylinder
	End Object

	Begin Object Name=PathRenderer
	End Object

	Begin Object Class=RequestedTextureResources Name=CheckpointTextureResourcesObject
	End Object

	Begin Object Name=Sprite
	End Object

	Begin Object Name=Sprite2
	End Object

	CheckpointTextureResources=CheckpointTextureResourcesObject
	CylinderComponent=CollisionCylinder
	GoodSprite=Sprite
	BadSprite=Sprite2
	Components(0)=Sprite
	Components(1)=Sprite2
	Components(2)=Arrow
	Components(3)=CollisionCylinder
	Components(4)=PathRenderer
	CollisionComponent=CollisionCylinder
}
