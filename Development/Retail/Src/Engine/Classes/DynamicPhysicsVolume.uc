class DynamicPhysicsVolume extends PhysicsVolume
	placeable
	hidecategories(Navigation, Object, Display);

defaultproperties
{
	BrushColor=(B=255,G=255,R=100,A=255)
	bColored=True
	BrushComponent=BrushComponent0
	bStatic=False
	Components(0)=BrushComponent0
	Physics=PHYS_Interpolating
	CollisionComponent=BrushComponent0
}
