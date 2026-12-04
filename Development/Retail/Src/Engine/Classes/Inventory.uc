class Inventory extends Actor
	abstract
	native
	nativereplication;

enum EInventorySlot
{
	EISlot_None,
	EISlot_LightWeapon,
	EISlot_HeavyWeapon
};

var Inventory Inventory;
var InventoryManager InvManager;
var localized string ItemName;
var bool bRenderOverlays;
var bool bReceiveOwnerEvents;
var bool bDropOnDeath;
var bool bDelayedSpawn;
var bool bPredictRespawns;
var transient EInventorySlot InventorySlot;
var const EInventorySlot DefaultInventorySlot;
var() float RespawnTime;
var float MaxDesireability;
var() localized string PickupMessage;
var() SoundCue PickupSound;
var() string PickupForce;
var class<DroppedPickup> DroppedPickupClass;
var PrimitiveComponent DroppedPickupMesh;
var PrimitiveComponent PickupFactoryMesh;
var ParticleSystemComponent DroppedPickupParticles;

cpptext
{
	INT* GetOptimizedRepList(BYTE* Recent, FPropertyRetirement* Retire, INT* Ptr, UPackageMap* Map, UActorChannel* Channel);
}

replication
{
	if (Role == ROLE_Authority && bNetDirty && bNetOwner)
		Inventory, InvManager;
	if (Role == ROLE_Authority && bNetDirty && bNetOwner)
		InventorySlot;
}

function AssignToSlot(EInventorySlot Slot)
{
	if (Slot != EISlot_None && InventorySlot != Slot)
	{
		InventorySlot = Slot;
		SetNetUpdateTime(WorldInfo.TimeSeconds - 1);
	}
}

simulated function RenderOverlays(HUD H);
simulated function ActiveRenderOverlays(HUD H);

simulated function string GetHumanReadableName()
{
	return default.ItemName;
}

event Destroyed()
{
	if (Pawn(Owner) != None && Pawn(Owner).InvManager != None)
	{
		Pawn(Owner).InvManager.RemoveFromInventory(self);
	}
}

static function float BotDesireability(Actor PickupHolder, Pawn P, Controller C)
{
	local Inventory AlreadyHas;
	local float Desire;

	Desire = default.MaxDesireability;
	if (default.RespawnTime < 10)
	{
		AlreadyHas = P.FindInventoryType(default.class);
		if (AlreadyHas != None)
		{
			return -1;
		}
	}
	return Desire;
}

static function float DetourWeight(Pawn Other, float PathWeight)
{
	return 0;
}

final function GiveTo(Pawn Other)
{
	if (Other != None && Other.InvManager != None)
	{
		Other.InvManager.AddInventory(self);
	}
}

function AnnouncePickup(Pawn Other)
{
	Other.HandlePickup(self);
	if (PickupSound != None)
	{
		Other.PlaySound(PickupSound);
	}
}

function GivenTo(Pawn ThisPawn, optional bool bDoNotActivate)
{
	Instigator = ThisPawn;
	ClientGivenTo(ThisPawn, bDoNotActivate);
}

reliable client function ClientGivenTo(Pawn NewOwner, bool bDoNotActivate)
{
	SetOwner(NewOwner);
	Instigator = NewOwner;
	if (NewOwner != None && NewOwner.Controller != None)
	{
		NewOwner.Controller.NotifyAddInventory(self);
	}
}

function ItemRemovedFromInvManager();

function bool DenyPickupQuery(class<Inventory> ItemClass, Actor Pickup)
{
	return ItemClass == class;
}

function DropFrom(vector StartLocation, vector StartVelocity)
{
	local DroppedPickup Pickup;

	if (Instigator != None && Instigator.InvManager != None)
	{
		Instigator.InvManager.RemoveFromInventory(self);
	}
	if (DroppedPickupClass == None || DroppedPickupMesh == None)
	{
		Destroy();
		return;
	}

	Pickup = Spawn(DroppedPickupClass,,, StartLocation);
	if (Pickup == None)
	{
		Destroy();
		return;
	}

	Pickup.SetPhysics(PHYS_Falling);
	Pickup.Inventory = self;
	Pickup.InventoryClass = class;
	Pickup.Velocity = StartVelocity;
	Pickup.Instigator = Instigator;
	Pickup.SetPickupMesh(DroppedPickupMesh);
	Pickup.SetPickupParticles(DroppedPickupParticles);
	Instigator = None;
	GotoState('');
}

static function string GetLocalString(optional int Switch, optional PlayerReplicationInfo RelatedPRI_1, optional PlayerReplicationInfo RelatedPRI_2)
{
	return default.PickupMessage;
}

function OwnerEvent(name EventName);

defaultproperties
{
	Begin Object Class=SpriteComponent Name=Sprite
		HiddenGame=True
		AlwaysLoadOnClient=False
		AlwaysLoadOnServer=False
	End Object
	Components.Add(Sprite)

	MaxDesireability=0.1
	DroppedPickupClass=class'DroppedPickup'
	bHidden=True
	bOnlyRelevantToOwner=True
	bReplicateMovement=False
	bOnlyDirtyReplication=True
	RemoteRole=ROLE_SimulatedProxy
	NetPriority=1.4
}
