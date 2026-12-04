class Ladder extends NavigationPoint
	native
	placeable
	hidecategories(Navigation, Lighting, LightColor, Force);

cpptext
{
#if WITH_EDITOR
	virtual UBOOL CanConnectTo(ANavigationPoint* Dest, UBOOL bCheckDistance);
	void addReachSpecs(AScout* Scout, UBOOL bOnlyChanged = FALSE);
#endif
	virtual void InitForPathFinding();
	virtual void ClearPaths();
	virtual UBOOL ReachedBy(APawn* Pawn, const FVector& TestPosition, const FVector& Destination);
}

var LadderVolume MyLadder;
var Ladder LadderList;

event bool SuggestMovePreparation(Pawn Other)
{
	if (MyLadder == None)
	{
		return false;
	}
	if (!MyLadder.InUse(Other))
	{
		MyLadder.PendingClimber = Other;
		return false;
	}
	Other.Controller.bPreparingMove = true;
	Other.Acceleration = vect(0.0, 0.0, 0.0);
	return true;
}

defaultproperties
{
	Begin Object Name=Sprite
		Sprite=Texture2D'EngineResources.S_Ladder'
	End Object

	Begin Object Name=CollisionCylinder
		CollisionHeight=80
		CollisionRadius=40
	End Object

	bSpecialMove=True
	bNotBased=True
	CylinderComponent=CollisionCylinder
	GoodSprite=Sprite
	BadSprite=Sprite2
	Components(0)=Sprite
	Components(1)=Sprite2
	Components(2)=Arrow
	Components(3)=CollisionCylinder
	Components(4)=PathRenderer
	CollisionComponent=CollisionCylinder
}
