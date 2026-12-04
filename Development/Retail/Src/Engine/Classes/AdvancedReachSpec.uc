class AdvancedReachSpec extends ReachSpec
	native;

cpptext
{
	virtual INT CostFor(APawn* P);
	virtual FPlane PathColor() { return FPlane(1.f, 0.f, 1.f, 0.f); }
}

defaultproperties
{
	bCanCutCorners=False
}
