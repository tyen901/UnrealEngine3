class NavigationPoint extends Actor
	native
	dependson(ReachSpec)
	hidecategories(Navigation, Lighting, LightColor, Force);

const INFINITE_PATH_COST = 10000000;

struct native NavigationOctreeObject
{
	var Box BoundingBox;
	var vector BoxCenter;
	var native transient const pointer OctreeNode{class FNavigationOctreeNode};
	var noexport const Object Owner;
	var noexport const byte OwnerType;

	structcpptext
	{
		enum ENavOctreeObjectType
		{
			NAV_NavigationPoint = 0x01,
			NAV_ReachSpec = 0x02,
		};
	private:
		UObject* Owner;
		BYTE OwnerType;
	public:
		FNavigationOctreeObject() : OctreeNode(NULL), Owner(NULL), OwnerType(0) {}
		~FNavigationOctreeObject();
		void SetOwner(UObject* InOwner);
		void SetBox(const FBox& InBoundingBox);
		UBOOL OverlapCheck(const FBox& TestBox);
		template<class T> FORCEINLINE T* GetOwner() { return Cast<T>(Owner); }
		void Serialize(FArchive& Ar);
	}
};

var transient bool bEndPoint, bTransientEndPoint, bHideEditorPaths, bCanReach;
var() bool bBlocked, bOneWayPath;
var bool bNeverUseStrafing, bAlwaysUseStrafing;
var const bool bForceNoStrafing, bAutoBuilt;
var bool bSpecialMove, bNoAutoConnect;
var const bool bNotBased, bPathsChanged;
var() bool bDestinationOnly;
var bool bSourceOnly, bSpecialForced, bMustBeReachable, bBlockable, bFlyingPreferred, bMayCausePain;
var transient bool bAlreadyVisited;
var() bool bVehicleDestination, bMakeSourceOnly;
var bool bMustTouchToReach, bCanWalkOnToReach, bBuildLongPaths;
var(VehicleUsage) bool bBlockedForVehicles, bPreferredVehiclePath;
var bool bIsSkippable, bNeedsVelocityToTrigger, bIsSpecialMove, bCanBePlayerNavigationPoint;
var const bool bHasCrossLevelPaths;
var native transient const NavigationOctreeObject NavOctreeObject;
var() editinline const editconst duplicatetransient array<ReachSpec> PathList;
var duplicatetransient array<Actor.NavReference> EditorProscribedPaths, EditorForcedPaths;
var() const editconst array<Volume> VolumeList;
var int visitedWeight;
var const int bestPathWeight;
var const NavigationPoint nextNavigationPoint, nextOrdered, prevOrdered, previousPath;
var int Cost;
var() int ExtraCost;
var transient int TransientCost, FearCost;
var native transient map{FString, INT} CostArray;
var DroppedPickup InventoryCache;
var float InventoryDist;
var const float LastDetourWeight;
var export editinline CylinderComponent CylinderComponent;
var Objective NearestObjective;
var float ObjectiveDistance;
var() const editconst Cylinder MaxPathSize;
var() const editconst duplicatetransient Guid NavGuid;
var const export editinline SpriteComponent GoodSprite, BadSprite;
var() const editconst int NetworkID;
var transient Pawn AnchoredPawn;
var transient float LastAnchoredPawnTime;
var string Abbrev;
var float IgnoreAsTaserSpotTimeStamp;
var(Visibility) array<NavigationPoint> CanSeeMePoints, VisiblePoints;
var(Visibility) int Visibility, Exposure;
var transient int UsageCount;
var transient array<Controller> Users;

native final function int Usage();
native final function Occupy(Controller NewUser);
native final function Unoccupy(Controller OldUser);
native function bool HasVisibilityTo(vector Offset, NavigationPoint Other, vector otherOffset);
native function bool CanBeSeenFrom(vector Offset, NavigationPoint Other, vector otherOffset);
native final function bool SeenFrom(const NavigationPoint Other);
native final function bool CanSee(const NavigationPoint Other);
native noexport function GetBoundingCylinder(out float CollisionRadius, out float CollisionHeight);
native final noexport function ReachSpec GetReachSpecTo(NavigationPoint Nav);
native function bool CanTeleport(Actor A);

event int SpecialCost(Pawn Seeker, ReachSpec Path);

event bool Accept(Actor Incoming, Actor Source)
{
	local bool bResult;

	bResult = Incoming.SetLocation(Location);
	if (bResult)
	{
		Incoming.Velocity = vect(0,0,0);
		Incoming.SetRotation(Rotation);
	}
	Incoming.PlayTeleportEffect(true, false);
	return bResult;
}

event float DetourWeight(Pawn Other, float PathWeight);

event bool SuggestMovePreparation(Pawn Other)
{
	if (Other.SpecialMoveTo(Other.Anchor, self, Other.Controller.MoveTarget))
	{
		return true;
	}
	return false;
}

function bool ProceedWithMove(Pawn Other)
{
	return true;
}

function bool IsAvailableTo(Actor ChkActor)
{
	return true;
}

static final function NavigationPoint GetNearestNavToActor(Actor ChkActor,
	optional class<NavigationPoint> RequiredClass, optional array<NavigationPoint> ExcludeList,
	optional float MinDist)
{
	local NavigationPoint Nav, BestNav;
	local float Dist, BestDist;

	if (ChkActor != None)
	{
		foreach ChkActor.WorldInfo.AllNavigationPoints(class'NavigationPoint', Nav)
		{
			if ((RequiredClass == None || Nav.Class == RequiredClass) &&
				Nav.IsAvailableTo(ChkActor) && ExcludeList.Find(Nav) == INDEX_NONE)
			{
				Dist = VSize(Nav.Location - ChkActor.Location);
				if (Dist > MinDist && (BestNav == None || Dist < BestDist))
				{
					BestNav = Nav;
					BestDist = Dist;
				}
			}
		}
	}
	return BestNav;
}

static final function NavigationPoint GetNearestNavToPoint(Actor ChkActor, vector ChkPoint,
	optional class<NavigationPoint> RequiredClass, optional array<NavigationPoint> ExcludeList)
{
	local NavigationPoint Nav, BestNav;
	local float Dist, BestDist;

	if (ChkActor != None)
	{
		foreach ChkActor.WorldInfo.AllNavigationPoints(class'NavigationPoint', Nav)
		{
			if ((RequiredClass == None || Nav.Class == RequiredClass) &&
				Nav.IsAvailableTo(ChkActor) && ExcludeList.Find(Nav) == INDEX_NONE)
			{
				Dist = VSize(Nav.Location - ChkPoint);
				if (BestNav == None || Dist < BestDist)
				{
					BestNav = Nav;
					BestDist = Dist;
				}
			}
		}
	}
	return BestNav;
}

native static final noexport function bool GetAllNavInRadius(Actor ChkActor, vector ChkPoint,
	float Radius, out array<NavigationPoint> out_NavList, optional bool bSkipBlocked,
	optional int inNetworkID, optional Cylinder MinSize);

function OnToggle(SeqAct_Toggle inAction)
{
	if (inAction.InputLinks[0].bHasImpulse)
	{
		bBlocked = false;
	}
	else if (inAction.InputLinks[1].bHasImpulse)
	{
		bBlocked = true;
	}
	else if (inAction.InputLinks[2].bHasImpulse)
	{
		bBlocked = !bBlocked;
	}
	WorldInfo.Game.NotifyNavigationChanged(self);
}

simulated function bool OnMatchingNetworks(NavigationPoint Nav)
{
	return Nav == None || NetworkID < 0 || Nav.NetworkID < 0 || NetworkID == Nav.NetworkID;
}

cpptext
{
	virtual void GetBoundingCylinder(FLOAT& CollisionRadius, FLOAT& CollisionHeight) const;
	UReachSpec* GetReachSpecTo(ANavigationPoint* Nav, UClass* SpecClass = NULL);
	UBOOL GetAllNavInRadius(AActor* ChkActor, FVector ChkPoint, FLOAT Radius,
		TArray<ANavigationPoint*>& out_NavList, UBOOL bSkipBlocked = FALSE,
		INT inNetworkID = -1, FCylinder MinSize = FCylinder(EC_EventParm));
	virtual UBOOL IsUsableAnchorFor(APawn* P);
	virtual UClass* GetReachSpecClass(ANavigationPoint* Nav, UClass* DefaultReachSpecClass) { return DefaultReachSpecClass; }
	virtual void ClearPaths();
	virtual void FindBase();
	virtual void PostScriptDestroyed();
protected:
	virtual void UpdateComponentsInternal(UBOOL bCollisionUpdate = FALSE);
public:
	void PostEditMove(UBOOL bFinished);
	void Spawned();
	void UpdateMaxPathSize();
	UBOOL FindAlternatePath(UReachSpec* StraightPath, INT AccumulatedDistance);
	virtual UBOOL ShouldBeBased();
	virtual void Validate();
	virtual void TogglePathRendering(UBOOL bShouldDrawPaths);
#if WITH_EDITOR
	virtual void CheckForErrors();
	virtual void SetNetworkID(INT InNetworkID);
	static void BuildNetworkIDs();
	virtual void ReviewPath(APawn* Scout);
	virtual UBOOL CheckSatisfactoryConnection(ANavigationPoint* Other);
	void CleanUpPruned();
	INT PrunePaths();
	INT AggressivePrunePaths();
	INT SecondPassAggressivePrunePaths();
	virtual UBOOL CanPrunePath(INT Index) { return TRUE; }
	virtual void AddForcedSpecs(AScout* Scout);
	virtual UBOOL ProscribePathTo(ANavigationPoint* Nav, AScout* Scout = NULL);
	void AddLongPaths(AScout* Scout, UBOOL bOnlyChanged);
	virtual void addReachSpecs(AScout* Scout, UBOOL bOnlyChanged = FALSE);
	virtual INT AddMyMarker(AActor* Actor);
	virtual void OnAddToPrefab();
#endif
	virtual UReachSpec* ForcePathTo(ANavigationPoint* Nav, AScout* Scout = NULL, UClass* ReachSpecClass = NULL);
	virtual UBOOL CanConnectTo(ANavigationPoint* Nav, UBOOL bCheckDistance);
	virtual void InitForPathFinding() {}
	virtual void ClearForPathFinding();
	UBOOL CanReach(ANavigationPoint* Dest, FLOAT Dist, UBOOL bUseFlag, UBOOL bAllowFlying);
	virtual APickupFactory* GetAPickupFactory() { return NULL; }
	virtual void SetVolumes(const TArray<AVolume*>& Volumes);
	virtual void SetVolumes();
	virtual UBOOL ReachedBy(APawn* P, const FVector& TestPosition, const FVector& Dest);
	virtual UBOOL TouchReachSucceeded(APawn* P, const FVector& TestPosition);
	virtual UBOOL GetUpDir(FVector& V) { return FALSE; }
	virtual void AddToNavigationOctree();
	virtual void RemoveFromNavigationOctree();
	virtual UBOOL PlaceScout(AScout* Scout);
	FVector GetDestination(AController* C);
	void SortPathList();
	virtual void GetActorReferences(TArray<FActorReference*>& ActorRefs, UBOOL bIsRemovingLevel);
	virtual void ClearCrossLevelReferences();
	virtual FGuid* GetGuid() { return &NavGuid; }
	virtual ANavigationPoint* SpecifyEndAnchor(APawn* RouteFinder);
	virtual void MarkComponentsAsPendingKill(UBOOL bAllowComponentOverride = FALSE);
}

defaultproperties
{
	Begin Object Class=SpriteComponent Name=Sprite
		Sprite=Texture2D'EngineResources.S_NavP'
		HiddenGame=true
		AlwaysLoadOnClient=false
		AlwaysLoadOnServer=false
	End Object

	Begin Object Class=SpriteComponent Name=Sprite2
		Sprite=Texture2D'EditorResources.Bad'
		HiddenGame=true
		HiddenEditor=true
		AlwaysLoadOnClient=false
		AlwaysLoadOnServer=false
		Scale=0.25
	End Object

	Begin Object Class=ArrowComponent Name=Arrow
		ArrowColor=(R=150,G=200,B=255,A=255)
		ArrowSize=0.5
	End Object

	Begin Object Class=CylinderComponent Name=CollisionCylinder
		CollisionHeight=50
		CollisionRadius=50
	End Object

	Begin Object Class=PathRenderingComponent Name=PathRenderer
	End Object

	bMayCausePain=true
	bMustTouchToReach=true
	bIsSkippable=true
	CylinderComponent=CollisionCylinder
	GoodSprite=Sprite
	BadSprite=Sprite2
	NetworkID=-1
	Abbrev="NP?"
	bStatic=true
	bNoDelete=true
	bCollideWhenPlacing=true
	Components(0)=Sprite
	Components(1)=Sprite2
	Components(2)=Arrow
	Components(3)=CollisionCylinder
	Components(4)=PathRenderer
	TickGroup=TG_DuringAsyncWork
	CollisionComponent=CollisionCylinder
}
