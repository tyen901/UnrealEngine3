class DynamicBlockingVolume extends BlockingVolume
	native
	placeable
	hidecategories(Navigation, Object, Display);

cpptext
{
#if WITH_EDITOR
	virtual void CheckForErrors();
#endif
}

defaultproperties
{
	BrushColor=(B=100,G=255,R=255,A=255)
	BrushComponent=BrushComponent0
	bStatic=False
	bAlwaysRelevant=True
	bOnlyDirtyReplication=True
	Components(0)=BrushComponent0
	Physics=PHYS_Interpolating
	CollisionComponent=BrushComponent0
}
