class MantleMarker extends NavigationPoint
	native
	hidecategories(Navigation, Lighting, LightColor, Force)
	dependson(CoverLink);

var(Cover) CoverLink.CoverInfo OwningSlot;

defaultproperties
{
	Begin Object Name=CollisionCylinder
		CollisionHeight=40
		CollisionRadius=40
	End Object

	bSpecialMove=True
	CylinderComponent=CollisionCylinder
	GoodSprite=Sprite
	BadSprite=Sprite2
	bCollideWhenPlacing=False
	Components(0)=CollisionCylinder
	Components(1)=PathRenderer
	CollisionComponent=CollisionCylinder
}
