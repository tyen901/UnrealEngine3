class ProscribedReachSpec extends ReachSpec
	native;

cpptext
{
	virtual INT CostFor(APawn* P);
	virtual UBOOL IsProscribed() const { return TRUE; }
	virtual FPlane PathColor() { return FPlane(1.f, 0.f, 0.f, 0.f); }
}

defaultproperties
{
	bAddToNavigationOctree=False
	bCanCutCorners=False
}
