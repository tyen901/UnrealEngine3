class PickupFactory extends NavigationPoint
	abstract
	placeable
	native
	nativereplication;

var bool bOnlyReplicateHidden;
var repnotify bool bPickupHidden;
var bool bPredictRespawns;
var bool bIsSuperItem;
var repnotify class<Inventory> InventoryType;
var float RespawnEffectTime;
var float MaxDesireability;
var transient PrimitiveComponent PickupMesh;
var PickupFactory ReplacementFactory;
var PickupFactory OriginalFactory;

cpptext
{
	virtual APickupFactory* GetAPickupFactory() { return this; }
	INT* GetOptimizedRepList(BYTE* Recent, FPropertyRetirement* Retire, INT* Ptr, UPackageMap* Map, UActorChannel* Channel);
	virtual UBOOL ReachedBy(APawn* P, const FVector& TestPosition, const FVector& Dest);
	virtual ANavigationPoint* SpecifyEndAnchor(APawn* RouteFinder);
}

replication
{
	if (bNetDirty && Role == ROLE_Authority)
		bPickupHidden;
	if (bNetInitial && Role == ROLE_Authority)
		InventoryType;
}

simulated event ReplicatedEvent(name VarName)
{
	if (VarName == 'bPickupHidden')
	{
		if (bPickupHidden)
		{
			SetPickupHidden();
		}
		else
		{
			SetPickupVisible();
		}
	}
	else if (VarName == 'InventoryType')
	{
		InitializePickup();
	}
}

simulated event PreBeginPlay()
{
	InitializePickup();
	Super.PreBeginPlay();
}

simulated function InitializePickup()
{
	if (InventoryType == None)
	{
		return;
	}

	bPredictRespawns = InventoryType.default.bPredictRespawns;
	MaxDesireability = InventoryType.default.MaxDesireability;
	SetPickupMesh();
	bIsSuperItem = InventoryType.default.bDelayedSpawn;
}

simulated event SetInitialState()
{
	bScriptInitialized = true;
	if (InventoryType == None)
	{
		GotoState('Disabled');
	}
	else if (bIsSuperItem)
	{
		GotoState('WaitingForMatch');
	}
	else
	{
		Super.SetInitialState();
	}
}

simulated function ShutDown()
{
	GotoState('Disabled');
}

simulated function SetPickupMesh()
{
	if (InventoryType.default.PickupFactoryMesh != None)
	{
		if (PickupMesh != None)
		{
			DetachComponent(PickupMesh);
			PickupMesh = None;
		}
		PickupMesh = new(self) InventoryType.default.PickupFactoryMesh.Class(InventoryType.default.PickupFactoryMesh);
		AttachComponent(PickupMesh);
		if (bPickupHidden)
		{
			SetPickupHidden();
		}
		else
		{
			SetPickupVisible();
		}
	}
}

static function StaticPrecache(WorldInfo W);

function Reset()
{
	if (bIsSuperItem)
	{
		GotoState('Sleeping');
	}
	else
	{
		GotoState('Pickup');
	}
	Super.Reset();
}

function bool CheckForErrors()
{
	local Actor HitActor;
	local vector HitLocation, HitNormal;

	HitActor = Trace(HitLocation, HitNormal, Location - vect(0,0,10), Location, false);
	if (HitActor == None)
	{
		return true;
	}
	return Super.CheckForErrors();
}

function SetRespawn()
{
	if (InventoryType.default.RespawnTime != 0 && WorldInfo.Game.ShouldRespawn(self))
	{
		StartSleeping();
	}
	else
	{
		GotoState('Disabled');
	}
}

function StartSleeping()
{
	GotoState('Sleeping');
}

event float DetourWeight(Pawn Other, float PathWeight)
{
	return ReplacementFactory != None ? ReplacementFactory.DetourWeight(Other, PathWeight) : 0;
}

function SpawnCopyFor(Pawn Recipient)
{
	local Inventory Inv;

	Inv = Spawn(InventoryType);
	if (Inv != None)
	{
		Inv.GiveTo(Recipient);
		Inv.AnnouncePickup(Recipient);
	}
}

function bool ReadyToPickup(float MaxWait)
{
	return false;
}

function GiveTo(Pawn P)
{
	SpawnCopyFor(P);
	PickedUpBy(P);
}

function PickedUpBy(Pawn P)
{
	SetRespawn();
	TriggerEventClass(class'SeqEvent_PickupStatusChange', P, 1);
	if (P.Controller != None && P.Controller.MoveTarget == self)
	{
		P.SetAnchor(self);
		P.Controller.MoveTimer = -1;
	}
}

function RecheckValidTouch();

auto state Pickup
{
	event float DetourWeight(Pawn Other, float PathWeight)
	{
		return InventoryType.static.DetourWeight(Other, PathWeight);
	}

	function bool ReadyToPickup(float MaxWait)
	{
		return true;
	}

	function bool ValidTouch(Pawn Other)
	{
		if (Other == None || !Other.bCanPickupInventory)
		{
			return false;
		}
		if (Other.Controller == None)
		{
			SetTimer(0.2, false, 'RecheckValidTouch');
			return false;
		}
		if (!FastTrace(Other.Location, Location))
		{
			SetTimer(0.5, false, 'RecheckValidTouch');
			return false;
		}
		return WorldInfo.Game.PickupQuery(Other, InventoryType, self);
	}

	function RecheckValidTouch()
	{
		CheckTouching();
	}

	event Touch(Actor Other, PrimitiveComponent OtherComp, vector HitLocation, vector HitNormal)
	{
		local Pawn P;

		P = Pawn(Other);
		if (P != None && ValidTouch(P))
		{
			GiveTo(P);
		}
	}

	function CheckTouching()
	{
		local Pawn P;

		foreach TouchingActors(class'Pawn', P)
		{
			Touch(P, None, Location, Normal(Location - P.Location));
		}
	}

	event BeginState(name PreviousStateName)
	{
		TriggerEventClass(class'SeqEvent_PickupStatusChange', None, 0);
	}

Begin:
	CheckTouching();
}

function float GetRespawnTime()
{
	return InventoryType.default.RespawnTime;
}

function RespawnEffect();

simulated function SetPickupHidden()
{
	bForceNetUpdate = true;
	bPickupHidden = true;
	if (PickupMesh != None)
	{
		PickupMesh.SetHidden(true);
	}
}

simulated function SetPickupVisible()
{
	bForceNetUpdate = true;
	bPickupHidden = false;
	if (PickupMesh != None)
	{
		PickupMesh.SetHidden(false);
	}
}

event Destroyed()
{
	if (OriginalFactory != None)
	{
		OriginalFactory.ReplacementFactory = ReplacementFactory;
	}
	if (ReplacementFactory != None)
	{
		ReplacementFactory.OriginalFactory = OriginalFactory;
	}
}

state WaitingForMatch
{
	ignores Touch;

	function MatchStarting()
	{
		GotoState('Sleeping');
	}

	event BeginState(name PreviousStateName)
	{
		SetPickupHidden();
	}
}

function bool ShouldRespawn()
{
	return true;
}

state Sleeping
{
	ignores Touch;

	function bool ReadyToPickup(float MaxWait)
	{
		return bPredictRespawns && LatentFloat <= MaxWait && LatentFloat > 0;
	}

	function StartSleeping() {}

	event BeginState(name PreviousStateName)
	{
		SetPickupHidden();
	}

	event EndState(name NextStateName)
	{
		SetPickupVisible();
	}

Begin:
	Sleep(GetRespawnTime() - RespawnEffectTime);
	RespawnEffect();
	Sleep(RespawnEffectTime);
	if (ShouldRespawn())
	{
		GotoState('Pickup');
	}
	else
	{
		goto 'Begin';
	}
}

state Disabled
{
	function bool ReadyToPickup(float MaxWait)
	{
		return false;
	}

	function Reset() {}
	function StartSleeping() {}

	simulated event SetInitialState()
	{
		bScriptInitialized = true;
	}

	simulated event BeginState(name PreviousStateName)
	{
		SetHidden(true);
		SetCollision(false, false);
	}
}

defaultproperties
{
	Begin Object Name=CollisionCylinder
		CollisionHeight=80
		CollisionRadius=40
		CollideActors=True
	End Object
	CylinderComponent=CollisionCylinder
	CollisionComponent=CollisionCylinder

	bOnlyReplicateHidden=True
	bStatic=False
	bIgnoreEncroachers=True
	bAlwaysRelevant=True
	bCollideWhenPlacing=False
	bCollideActors=True
	RemoteRole=ROLE_SimulatedProxy
	NetUpdateFrequency=1
	SupportedEvents.Add(class'SeqEvent_PickupStatusChange')
}
