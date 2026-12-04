class FloorToCeilingReachSpec extends ForcedReachSpec
	native;

cpptext
{
	virtual INT CostFor(APawn* P);
	virtual INT AdjustedCostFor(APawn* P, const FVector& StartToGoalDir, ANavigationPoint* Goal, INT Cost);
}

defaultproperties
{
	bSkipPrune=True
	ForcedPathSizeName=Common
}
