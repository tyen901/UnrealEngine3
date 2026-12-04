class DefaultPhysicsVolume extends PhysicsVolume
	native
	notplaceable
	transient
	hidecategories(Navigation, Object, Movement, Display);

event Destroyed()
{
	assert(false);
}

defaultproperties
{
	BrushComponent=BrushComponent0
	bStatic=False
	bNoDelete=False
	Components(0)=BrushComponent0
	CollisionComponent=BrushComponent0
}
