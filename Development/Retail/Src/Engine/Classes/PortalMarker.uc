class PortalMarker extends NavigationPoint
	native
	notplaceable
	hidecategories(Navigation, Lighting, LightColor, Force);

var PortalTeleporter MyPortal;

native function bool CanTeleport(Actor A);

defaultproperties
{
	begin object name="CollisionCylinder"
	end object
	CylinderComponent=CollisionCylinder
	begin object name="Sprite"
	end object
	GoodSprite=Sprite
	begin object name="Sprite2"
	end object
	BadSprite=Sprite2
	bCollideWhenPlacing=false
	bHiddenEd=true
	Components(0)=Sprite
	Components(1)=Sprite2
	begin object name="Arrow"
	end object
	Components(2)=Arrow
	Components(3)=CollisionCylinder
	begin object name="PathRenderer"
	end object
	Components(4)=PathRenderer
	CollisionComponent=CollisionCylinder
}
