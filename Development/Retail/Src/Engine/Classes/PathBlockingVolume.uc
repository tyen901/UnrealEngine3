class PathBlockingVolume extends Volume
	native
	placeable
	hidecategories(Navigation, Object, Movement, Display);

defaultproperties
{
	Begin Object Name=BrushComponent0
		BlockActors=true
		BlockZeroExtent=true
		BlockRigidBody=true
		AlwaysLoadOnClient=false
		AlwaysLoadOnServer=false
	End Object
	BrushComponent=BrushComponent0
	bWorldGeometry=true
	bCollideActors=false
	bBlockActors=true
	Components=(BrushComponent0)
	CollisionComponent=BrushComponent0
}
