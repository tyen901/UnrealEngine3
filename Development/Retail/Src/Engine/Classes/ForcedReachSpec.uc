class ForcedReachSpec extends ReachSpec
	native;

cpptext
{
	virtual INT CostFor(APawn* P);
	virtual UBOOL PrepareForMove(AController* C);
	virtual UBOOL IsForced() { return TRUE; }
	virtual FPlane PathColor() { return FPlane(1.f, 1.f, 0.f, 0.f); }
}

defaultproperties
{
	ForcedPathSizeName=Max
}
