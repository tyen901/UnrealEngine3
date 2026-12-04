class SwatTurnReachSpec extends ForcedReachSpec
	native;

var() editconst byte SpecDirection;

cpptext
{
	virtual INT CostFor(APawn* P);
	virtual INT defineFor(ANavigationPoint* Begin, ANavigationPoint* Dest, APawn* Scout);
	virtual FVector GetForcedPathSize(ANavigationPoint* Start, ANavigationPoint* End, class AScout* Scout);
}

defaultproperties
{
	PruneSpecList(0)=class'ReachSpec'
	ForcedPathSizeName=Common
}
