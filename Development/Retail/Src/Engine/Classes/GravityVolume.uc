class GravityVolume extends PhysicsVolume
	native
	placeable
	hidecategories(Navigation, Object, Movement, Display);

cpptext
{
	virtual FLOAT GetGravityZ() { return GravityZ; }
}

var() float GravityZ;

defaultproperties
{
	GravityZ=-520
	BrushComponent=BrushComponent0
	Components(0)=BrushComponent0
	CollisionComponent=BrushComponent0
}
