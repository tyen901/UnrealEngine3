class DroppedPickup extends Actor
	native;

var Inventory Inventory;
var repnotify class<Inventory> InventoryClass;
var NavigationPoint PickupCache;
var repnotify bool bFadeOut;

native final function AddToNavigation();
native final function RemoveFromNavigation();

replication
{
	if (Role == ROLE_Authority)
		InventoryClass, bFadeOut;
}

event Destroyed()
{
	if (Inventory != None)
	{
		Inventory.Destroy();
	}
}

simulated event ReplicatedEvent(name VarName)
{
	if (VarName == 'InventoryClass')
	{
		SetPickupMesh(InventoryClass.default.DroppedPickupMesh);
		SetPickupParticles(InventoryClass.default.DroppedPickupParticles);
	}
	else if (VarName == 'bFadeOut')
	{
		GotoState('FadeOut');
	}
	else
	{
		Super.ReplicatedEvent(VarName);
	}
}

function Reset()
{
	Destroy();
}

simulated event SetPickupMesh(PrimitiveComponent PickupMesh)
{
	local PrimitiveComponent Comp;

	if (PickupMesh != None && WorldInfo.NetMode != NM_DedicatedServer)
	{
		Comp = new(self) PickupMesh.Class(PickupMesh);
		AttachComponent(Comp);
	}
}

simulated event SetPickupParticles(ParticleSystemComponent PickupParticles)
{
	local ParticleSystemComponent Comp;

	if (PickupParticles != None && WorldInfo.NetMode != NM_DedicatedServer)
	{
		Comp = new(self) PickupParticles.Class(PickupParticles);
		AttachComponent(Comp);
		Comp.SetActive(true);
	}
}

event EncroachedBy(Actor Other)
{
	Destroy();
}

function float DetourWeight(Pawn Other, float PathWeight)
{
	return Inventory.DetourWeight(Other, PathWeight);
}

event Landed(vector HitNormal, Actor FloorActor)
{
	bForceNetUpdate = true;
	bNetDirty = true;
	NetUpdateFrequency = 3;
	AddToNavigation();
}

function GiveTo(Pawn P)
{
	if (Inventory != None)
	{
		Inventory.AnnouncePickup(P);
		Inventory.GiveTo(P);
		Inventory = None;
	}
	PickedUpBy(P);
}

function PickedUpBy(Pawn P)
{
	Destroy();
}

function RecheckValidTouch();

auto state Pickup
{
	function bool ValidTouch(Pawn Other)
	{
		if (Other == None || !Other.bCanPickupInventory ||
			(Other.DrivenVehicle == None && Other.Controller == None))
		{
			return false;
		}
		if (Physics == PHYS_Falling && Other == Instigator && Velocity.Z > 0)
		{
			return false;
		}
		if (!FastTrace(Other.Location, Location))
		{
			SetTimer(0.5, false, 'RecheckValidTouch');
			return false;
		}
		return WorldInfo.Game.PickupQuery(Other, Inventory.Class, self);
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

	event Timer()
	{
		GotoState('FadeOut');
	}

	function CheckTouching()
	{
		local Pawn P;

		foreach TouchingActors(class'Pawn', P)
		{
			Touch(P, None, Location, vect(0,0,1));
		}
	}

	event BeginState(name PreviousStateName)
	{
		AddToNavigation();
		SetTimer(LifeSpan - 1, false);
	}

	event EndState(name NextStateName)
	{
		RemoveFromNavigation();
	}

Begin:
	CheckTouching();
}

state FadeOut extends Pickup
{
	simulated event BeginState(name PreviousStateName)
	{
		bFadeOut = true;
		RotationRate.Yaw = 60000;
		SetPhysics(PHYS_Rotating);
		LifeSpan = 1;
	}
}

defaultproperties
{
	Begin Object Class=SpriteComponent Name=Sprite
		Sprite=Texture2D'EngineResources.S_Inventory'
		HiddenGame=True
		AlwaysLoadOnClient=False
		AlwaysLoadOnServer=False
	End Object
	Begin Object Class=CylinderComponent Name=CollisionCylinder
		CollisionHeight=20
		CollisionRadius=30
		CollideActors=True
	End Object
	Components.Add(Sprite)
	Components.Add(CollisionCylinder)
	CollisionComponent=CollisionCylinder

	bIgnoreRigidBodyPawns=True
	bOrientOnSlope=True
	bUpdateSimulatedPosition=True
	bOnlyDirtyReplication=True
	bShouldBaseAtStartup=True
	bCollideActors=True
	bCollideWorld=True
	RemoteRole=ROLE_SimulatedProxy
	NetUpdateFrequency=8
	NetPriority=1.4
	LifeSpan=16
	RotationRate=(Yaw=5000)
	DesiredRotation=(Yaw=30000)
}
