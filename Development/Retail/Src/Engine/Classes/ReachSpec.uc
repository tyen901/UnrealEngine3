class ReachSpec extends Object
	native;

const BLOCKEDPATHCOST = 10000000;

var native transient const editconst pointer NavOctreeObject{struct FNavigationOctreeObject};
var int Distance;
var vector Direction;
var() const editconst NavigationPoint Start;
var() const editconst Actor.NavReference End;
var() const editconst int CollisionRadius;
var() const editconst int CollisionHeight;
var int reachFlags;
var int MaxLandingVelocity;
var byte bPruned;
var byte PathColorIndex;
var const editconst bool bAddToNavigationOctree;
var bool bCanCutCorners;
var bool bCheckForObstructions;
var const bool bSkipPrune;
var const array<class<ReachSpec> > PruneSpecList;
var name ForcedPathSizeName;
var Actor BlockedBy;

native final noexport function int CostFor(Pawn P);

function bool IsBlockedFor(Pawn P)
{
	return CostFor(P) >= BLOCKEDPATHCOST;
}

cpptext
{
	inline UBOOL supports(INT Radius, INT Height, INT MoveFlags, INT MaxFallVelocity)
	{
		return CollisionRadius >= Radius && CollisionHeight >= Height &&
			(reachFlags & MoveFlags) == reachFlags && MaxLandingVelocity <= MaxFallVelocity;
	}
	FVector GetDirection();
	virtual INT CostFor(APawn* P);
	virtual INT AdjustedCostFor(APawn* P, const FVector& StartToGoalDir, ANavigationPoint* Goal, INT Cost);
	virtual UBOOL PrepareForMove(AController* C);
	virtual UBOOL IsForced() { return FALSE; }
	virtual UBOOL IsProscribed() const { return FALSE; }
	virtual INT defineFor(ANavigationPoint* Begin, ANavigationPoint* Dest, APawn* Scout);
	int operator<=(const UReachSpec& Spec);
	virtual FPlane PathColor();
	virtual void AddToDebugRenderProxy(class FDebugRenderSceneProxy* DRSP);
	int findBestReachable(class AScout* Scout);
	UBOOL ShouldPruneAgainst(UReachSpec* Spec);
	void AddToNavigationOctree();
	void RemoveFromNavigationOctree();
	UBOOL NavigationOverlapCheck(const FBox& TestBox);
	UBOOL IsOnPath(const FVector& Point, FLOAT MaxDist);
	UBOOL IsBlockedFor(APawn* P);
	virtual void FinishDestroy();
	virtual FVector GetForcedPathSize(ANavigationPoint* Start, ANavigationPoint* End, class AScout* Scout);
	virtual UBOOL CanBeSkipped(APawn* P) { return TRUE; }
	FString PrintDebugInfo();
}

defaultproperties
{
	bAddToNavigationOctree=true
	bCanCutCorners=true
	bCheckForObstructions=true
	ForcedPathSizeName=Common
}
