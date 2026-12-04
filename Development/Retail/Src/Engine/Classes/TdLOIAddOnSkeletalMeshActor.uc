class TdLOIAddOnSkeletalMeshActor extends TdLOIAddOnObject
	within SkeletalMeshActor
	config(LOI)
	notplaceable;

event ActivateLOI()
{
	if (Outer.LOIGroups.Length > 0)
	{
		ActivateLOIGroups(Outer.LOIGroups);
	}
	else
	{
		ActivateThisLOIObject();
	}
}

function InitLOI(Actor Player)
{
	LookAtDelay = Outer.LOILookAtDelay;
	ProximityDelay = Outer.LOIProximityDelay;
	MinDuration = float(Max(int(MinDuration), int(Outer.LOIMinDuration)));
	DistanceSquared = (Outer.LOIDistance * Outer.LOIDistance);
	bUse2DDistance = Outer.LOIUse2DDistance;
	CachedLocation = Outer.Location;
	LookAtTimer = LookAtDelay;
	ProximityTimer = ProximityDelay;
	if (Outer.LOIGroups.Length > 0)
	{
		RegisterLOIGroups(Outer.LOIGroups);
	}
	Super.InitLOI(Player);
}

function InitLOIMtrlInstances()
{
	LOIMaterialInstances = Outer.SkeletalMeshComponent.InitLOIMtrlInstances();
}
