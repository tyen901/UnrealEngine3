class TdLOIAddOnStaticMeshActor extends TdLOIAddOnObject
	within StaticMeshActor
	config(LOI);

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
	DistanceSquared = Outer.LOIDistance * Outer.LOIDistance;
	bUse2DDistance = Outer.LOIUse2DDistance;
	CachedDirection = Outer.LOIDirection;
	CachedLocation = Outer.Location + Outer.LOIOffset;
	if (Outer.LOIAngle > 1.0)
	{
		ActivationAngle = Cos((Outer.LOIAngle / 360.0) * 3.1412957);
	}
	else
	{
		ActivationAngle = -1.0;
	}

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
	LOIMaterialInstances = Outer.StaticMeshComponent.InitLOIMtrlInstances();
}
