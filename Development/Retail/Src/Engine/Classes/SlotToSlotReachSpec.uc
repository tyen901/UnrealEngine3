class SlotToSlotReachSpec extends ForcedReachSpec
	native;

var() editconst byte SpecDirection;

cpptext
{
	virtual INT CostFor(APawn* P);
	virtual INT defineFor(ANavigationPoint* Begin, ANavigationPoint* Dest, APawn* Scout);
}

defaultproperties
{
	PruneSpecList(0)=class'ReachSpec'
	ForcedPathSizeName=Common
}
