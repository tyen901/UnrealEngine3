class BlockingVolume extends Volume
	native
	placeable
	hidecategories(Navigation, Object, Movement, Display);

cpptext
{
	virtual UBOOL IgnoreBlockingBy(const AActor* Other) const;
}

var() bool bClampFluid;

defaultproperties
{
	Begin Object Name=BrushComponent0
		BlockActors=True
		BlockRigidBody=True
	End Object

	bClampFluid=True
	BrushComponent=BrushComponent0
	bExludeHandMoves=True
	bExludeFootMoves=True
	bWorldGeometry=True
	bBlockActors=True
	Components(0)=BrushComponent0
	CollisionComponent=BrushComponent0
}
