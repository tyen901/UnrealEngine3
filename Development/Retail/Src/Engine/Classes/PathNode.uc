class PathNode extends NavigationPoint
	native
	placeable
	hidecategories(Navigation, Lighting, LightColor, Force);

defaultproperties
{
	Begin Object Name=Sprite
		Sprite=Texture2D'EngineResources.S_Pickup'
	End Object

	bCanBePlayerNavigationPoint=true
	CylinderComponent=CollisionCylinder
	GoodSprite=Sprite
	BadSprite=Sprite2
	Abbrev="PN"
	Components(0)=Sprite
	Components(1)=Sprite2
	Components(2)=Arrow
	Components(3)=CollisionCylinder
	Components(4)=PathRenderer
	CollisionComponent=CollisionCylinder
}
