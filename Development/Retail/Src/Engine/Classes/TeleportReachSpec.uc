class TeleportReachSpec extends ReachSpec
	native;

cpptext
{
	virtual INT CostFor(APawn* P);
}

defaultproperties
{
	Distance=100
	bAddToNavigationOctree=False
	bCheckForObstructions=False
}
