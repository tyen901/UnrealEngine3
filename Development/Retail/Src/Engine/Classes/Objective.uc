class Objective extends NavigationPoint
	native
	abstract
	placeable;

defaultproperties
{
	bMustBeReachable=True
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
