class VolumePathNode extends PathNode
	native
	placeable
	hidecategories(Navigation, Lighting, LightColor, Force);

var() float StartingRadius;
var() float StartingHeight;

defaultproperties
{
	StartingRadius=2000.0000000
	StartingHeight=2000.0000000
	bNoAutoConnect=true
	bNotBased=true
	bFlyingPreferred=true
	bVehicleDestination=true
	bCanBePlayerNavigationPoint=false
	begin object name="CollisionCylinder"
	end object
	CylinderComponent=CollisionCylinder
	begin object name="Sprite"
		Sprite=Texture2D'EngineResources.VolumePath'
	end object
	GoodSprite=Sprite
	begin object name="Sprite2"
	end object
	BadSprite=Sprite2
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
