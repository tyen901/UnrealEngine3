class LadderReachSpec extends ReachSpec
	native
	notplaceable;

cpptext
{
	virtual FPlane PathColor() { return FPlane(1.f, 0.5f, 1.f, 0.f); }
	virtual INT CostFor(APawn* Pawn);
}

defaultproperties
{
	bCanCutCorners=False
}
