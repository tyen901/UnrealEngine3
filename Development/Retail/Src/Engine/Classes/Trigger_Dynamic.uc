class Trigger_Dynamic extends Trigger
	placeable
	hidecategories(Navigation);

defaultproperties
{
	begin object name="CollisionCylinder"
	end object
	CylinderComponent=CollisionCylinder
	begin object name="Sprite"
	end object
	Components(0)=Sprite
	Components(1)=CollisionCylinder
	CollisionComponent=CollisionCylinder
}
