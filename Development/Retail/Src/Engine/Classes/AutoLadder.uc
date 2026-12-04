class AutoLadder extends Ladder
	native
	notplaceable
	hidecategories(Navigation, Lighting, LightColor, Force);

defaultproperties
{
	CylinderComponent=CollisionCylinder
	GoodSprite=Sprite
	BadSprite=Sprite2
	bCollideWhenPlacing=False
	Components(0)=Sprite
	Components(1)=Sprite2
	Components(2)=Arrow
	Components(3)=CollisionCylinder
	Components(4)=PathRenderer
	CollisionComponent=CollisionCylinder
}
