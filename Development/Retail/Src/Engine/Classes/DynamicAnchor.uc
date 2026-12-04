class DynamicAnchor extends NavigationPoint
	native;

var Controller CurrentUser;

cpptext
{
	void Initialize(AController* InUser, ANavigationPoint* Point1, ANavigationPoint* Point2, UReachSpec* SpecTemplate);
	void InitHelper(ANavigationPoint* Start, ANavigationPoint* End, INT NewHeight, INT NewRadius, UReachSpec* SpecTemplate);
	virtual void TickSpecial(FLOAT DeltaSeconds);
}

defaultproperties
{
	bStatic=false
	bNoDelete=false
	bCollideWhenPlacing=false
}
