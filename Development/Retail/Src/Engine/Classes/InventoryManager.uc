class InventoryManager extends Actor
	native;

var Inventory InventoryChain;
var Weapon PendingWeapon;
var Weapon LastAttemptedSwitchToWeapon;
var bool bMustHoldWeapon;
var array<int> PendingFire;

replication
{
	if ((!bSkipActorPropertyReplication || bNetInitial) && Role == ROLE_Authority && bNetDirty && bNetOwner)
		InventoryChain;
}

event PostBeginPlay()
{
	Super.PostBeginPlay();
	Instigator = Pawn(Owner);
}

native final iterator function InventoryActors(class<Inventory> BaseClass, out Inventory Inv);

simulated exec function DumpWeaponStats()
{
	local Weapon Weap;

	foreach InventoryActors(class'Weapon', Weap)
	{
		Weap.DumpWeaponDebugToLog();
	}
}

function SetupFor(Pawn P)
{
	Instigator = P;
	SetOwner(P);
}

event Destroyed()
{
	DiscardInventory();
}

function bool HandlePickupQuery(class<Inventory> ItemClass, Actor Pickup)
{
	local Inventory Inv;

	if (InventoryChain == None)
	{
		return true;
	}
	foreach InventoryActors(class'Inventory', Inv)
	{
		if (Inv.DenyPickupQuery(ItemClass, Pickup))
		{
			return false;
		}
	}
	return true;
}

simulated event Inventory FindInventoryType(class<Inventory> DesiredClass, optional bool bAllowSubclass)
{
	local Inventory Inv;

	foreach InventoryActors(DesiredClass, Inv)
	{
		if (bAllowSubclass || Inv.Class == DesiredClass)
		{
			return Inv;
		}
	}
	return None;
}

simulated function Inventory CreateInventory(class<Inventory> NewInventoryItemClass, optional bool bDoNotActivate)
{
	local Inventory Inv;

	if (NewInventoryItemClass != None)
	{
		Inv = Spawn(NewInventoryItemClass);
		if (Inv != None && !AddInventory(Inv, bDoNotActivate))
		{
			Inv.Destroy();
			Inv = None;
		}
	}
	return Inv;
}

simulated function bool AddInventory(Inventory NewItem, optional bool bDoNotActivate)
{
	local Inventory Item, LastItem;

	if (NewItem == None || NewItem.bDeleteMe)
	{
		return false;
	}

	if (InventoryChain == None)
	{
		InventoryChain = NewItem;
	}
	else
	{
		for (Item = InventoryChain; Item != None; Item = Item.Inventory)
		{
			if (Item == NewItem)
			{
				return false;
			}
			LastItem = Item;
		}
		LastItem.Inventory = NewItem;
	}

	NewItem.SetOwner(Instigator);
	NewItem.Instigator = Instigator;
	NewItem.InvManager = self;
	NewItem.GivenTo(Instigator, bDoNotActivate);
	Instigator.TriggerEventClass(class'SeqEvent_GetInventory', NewItem);
	return true;
}

simulated function RemoveFromInventory(Inventory ItemToRemove)
{
	local Inventory Item;
	local bool bFound;

	if (ItemToRemove == None)
	{
		return;
	}
	if (ItemToRemove == Instigator.Weapon)
	{
		Instigator.SetWeapon(None);
	}

	if (InventoryChain == ItemToRemove)
	{
		bFound = true;
		InventoryChain = ItemToRemove.Inventory;
	}
	else
	{
		for (Item = InventoryChain; Item != None; Item = Item.Inventory)
		{
			if (Item.Inventory == ItemToRemove)
			{
				bFound = true;
				Item.Inventory = ItemToRemove.Inventory;
				break;
			}
		}
	}
	if (bFound)
	{
		ItemToRemove.ItemRemovedFromInvManager();
		ItemToRemove.SetOwner(None);
		ItemToRemove.Inventory = None;
	}

	if (Instigator.Health > 0 && Instigator.Weapon == None && Instigator.Controller != None)
	{
		Instigator.Controller.ClientSwitchToBestWeapon(true);
	}
}

simulated event DiscardInventory()
{
	local Inventory Inv;
	local bool bBelowKillZ;
	local vector TossVelocity;

	bBelowKillZ = Instigator == None || Instigator.Location.Z < WorldInfo.KillZ;
	foreach InventoryActors(class'Inventory', Inv)
	{
		if (Inv.bDropOnDeath && !bBelowKillZ)
		{
			TossVelocity = vector(Instigator.GetViewRotation());
			TossVelocity = TossVelocity * ((Instigator.Velocity Dot TossVelocity) + 500)
				+ 250 * VRand() + vect(0,0,250);
			Inv.DropFrom(Instigator.Location, TossVelocity);
		}
		else
		{
			Inv.Destroy();
		}
	}
	Instigator.SetWeapon(None);
	PendingWeapon = None;
}

function int ModifyDamage(int Damage, Controller InstigatedBy, vector HitLocation, vector Momentum, class<DamageType> DamageType)
{
	return Damage;
}

simulated function OwnerEvent(name EventName)
{
	local Inventory Inv;

	foreach InventoryActors(class'Inventory', Inv)
	{
		if (Inv.bReceiveOwnerEvents)
		{
			Inv.OwnerEvent(EventName);
		}
	}
}

simulated function DrawHUD(HUD H)
{
	local Inventory Inv;

	foreach InventoryActors(class'Inventory', Inv)
	{
		if (Inv.bRenderOverlays)
		{
			Inv.RenderOverlays(H);
		}
	}
	if (Instigator.Weapon != None)
	{
		Instigator.Weapon.ActiveRenderOverlays(H);
	}
}

simulated function StartFire(byte FireModeNum)
{
	if (Instigator.Weapon != None)
	{
		Instigator.Weapon.StartFire(FireModeNum);
	}
}

simulated function StopFire(byte FireModeNum)
{
	if (Instigator.Weapon != None)
	{
		Instigator.Weapon.StopFire(FireModeNum);
	}
}

simulated function bool IsActiveWeapon(Weapon ThisWeapon)
{
	return ThisWeapon == Instigator.Weapon;
}

simulated function float GetWeaponRatingFor(Weapon W)
{
	local float Rating;

	if (!W.HasAnyAmmo())
	{
		return -1;
	}
	if (!Instigator.IsHumanControlled())
	{
		Rating = W.AIRating;
		if (IsActiveWeapon(W) && Instigator.Controller.Enemy != None)
		{
			Rating += 0.21;
		}
	}
	else
	{
		Rating = 1;
	}
	return Rating;
}

simulated function Weapon GetBestWeapon(optional bool bForceADifferentWeapon)
{
	local Weapon W, BestWeapon;
	local float Rating, BestRating;

	foreach InventoryActors(class'Weapon', W)
	{
		if (W.HasAnyAmmo())
		{
			if (bForceADifferentWeapon && IsActiveWeapon(W))
			{
				continue;
			}

			Rating = W.GetWeaponRating();
			if (BestWeapon == None || Rating > BestRating)
			{
				BestWeapon = W;
				BestRating = Rating;
			}
		}
	}
	return BestWeapon;
}

simulated function SwitchToBestWeapon(optional bool bForceADifferentWeapon)
{
	local Weapon BestWeapon;

	if (bForceADifferentWeapon || PendingWeapon == None || AIController(Instigator.Controller) != None)
	{
		BestWeapon = GetBestWeapon(bForceADifferentWeapon);
		if (BestWeapon == None)
		{
			return;
		}
		if (BestWeapon == Instigator.Weapon)
		{
			BestWeapon = None;
			PendingWeapon = None;
			Instigator.Weapon.Activate();
		}
	}
	Instigator.Controller.StopFiring();
	SetCurrentWeapon(BestWeapon);
}

simulated function PrevWeapon()
{
	local Weapon W, StartWeapon, CandidateWeapon;

	StartWeapon = Instigator.Weapon;
	if (PendingWeapon != None)
	{
		StartWeapon = PendingWeapon;
	}
	foreach InventoryActors(class'Weapon', W)
	{
		if (W == StartWeapon)
		{
			break;
		}
		CandidateWeapon = W;
	}
	if (CandidateWeapon == None)
	{
		foreach InventoryActors(class'Weapon', W)
		{
			CandidateWeapon = W;
		}
	}
	if (CandidateWeapon != Instigator.Weapon)
	{
		SetCurrentWeapon(CandidateWeapon);
	}
}

simulated function NextWeapon()
{
	local Weapon W, StartWeapon, CandidateWeapon;
	local bool bBreakNext;

	StartWeapon = Instigator.Weapon;
	if (PendingWeapon != None)
	{
		StartWeapon = PendingWeapon;
	}
	foreach InventoryActors(class'Weapon', W)
	{
		if (bBreakNext || StartWeapon == None)
		{
			CandidateWeapon = W;
			break;
		}
		if (W == StartWeapon)
		{
			bBreakNext = true;
		}
	}
	if (CandidateWeapon == None)
	{
		foreach InventoryActors(class'Weapon', W)
		{
			CandidateWeapon = W;
			break;
		}
	}
	if (CandidateWeapon != Instigator.Weapon)
	{
		SetCurrentWeapon(CandidateWeapon);
	}
}

reliable client function SetCurrentWeapon(Weapon DesiredWeapon)
{
	local Weapon PrevWeapon;

	PrevWeapon = Instigator.Weapon;
	if (PrevWeapon != None && DesiredWeapon == PrevWeapon && !PrevWeapon.IsInState('WeaponPuttingDown'))
	{
		return;
	}
	SetPendingWeapon(DesiredWeapon);
	if (PrevWeapon != None && !PrevWeapon.bDeleteMe && !PrevWeapon.IsInState('Inactive'))
	{
		PrevWeapon.TryPutDown();
	}
	else
	{
		ChangedWeapon();
	}
	if (Role < ROLE_Authority)
	{
		ServerSetCurrentWeapon(DesiredWeapon);
	}
}

simulated function SetPendingWeapon(Weapon DesiredWeapon)
{
	PendingWeapon = DesiredWeapon;
}

reliable server function ServerSetCurrentWeapon(Weapon DesiredWeapon)
{
	local Weapon PrevWeapon;

	PrevWeapon = Instigator.Weapon;
	SetPendingWeapon(DesiredWeapon);
	if (PrevWeapon != None && DesiredWeapon == PrevWeapon && !PrevWeapon.IsInState('WeaponPuttingDown'))
	{
		return;
	}
	if (PrevWeapon != None && !PrevWeapon.bDeleteMe && !PrevWeapon.IsInState('Inactive'))
	{
		PrevWeapon.TryPutDown();
	}
	else
	{
		ChangedWeapon();
	}
}

simulated function bool CancelWeaponChange()
{
	if (PendingWeapon == None)
	{
		PendingWeapon = Instigator.Weapon;
	}
	return false;
}

simulated function ChangedWeapon()
{
	local Weapon OldWeapon;

	OldWeapon = Instigator.Weapon;
	if (PendingWeapon == None && bMustHoldWeapon && OldWeapon != None)
	{
		OldWeapon.Activate();
		PendingWeapon = OldWeapon;
	}
	Instigator.SetWeapon(PendingWeapon);
	OwnerEvent('ChangedWeapon');
	Instigator.PlayWeaponSwitch(OldWeapon, PendingWeapon);
	if (PendingWeapon != None)
	{
		PendingWeapon.Instigator = Instigator;
		if (WorldInfo.Game != None)
		{
			Instigator.MakeNoise(0.1, 'ChangedWeapon');
		}
		PendingWeapon.Activate();
		PendingWeapon = None;
	}
	if (Instigator.Controller != None)
	{
		Instigator.Controller.NotifyChangedWeapon(OldWeapon, Instigator.Weapon);
	}
}

simulated function ClientWeaponSet(Weapon NewWeapon, bool bOptionalSet)
{
	local Weapon OldWeapon;

	OldWeapon = Instigator.Weapon;
	if (OldWeapon == None || OldWeapon.bDeleteMe || OldWeapon.IsInState('Inactive'))
	{
		SetCurrentWeapon(NewWeapon);
		return;
	}
	if (OldWeapon == NewWeapon)
	{
		return;
	}
	if (bOptionalSet && (OldWeapon.DenyClientWeaponSet()
		|| (Instigator.IsHumanControlled() && PlayerController(Instigator.Controller).bNeverSwitchOnPickup)))
	{
		LastAttemptedSwitchToWeapon = NewWeapon;
		return;
	}
	if ((PendingWeapon == None || !PendingWeapon.HasAnyAmmo() || PendingWeapon.GetWeaponRating() < NewWeapon.GetWeaponRating())
		&& (!Instigator.Weapon.HasAnyAmmo() || Instigator.Weapon.GetWeaponRating() < NewWeapon.GetWeaponRating()))
	{
		SetCurrentWeapon(NewWeapon);
		return;
	}
	NewWeapon.GotoState('Inactive');
}

reliable client function ClientSyncWeapon(Weapon NewWeapon)
{
	local Weapon OldWeapon;

	if (NewWeapon == Instigator.Weapon)
	{
		return;
	}
	OldWeapon = Instigator.Weapon;
	Instigator.SetWeapon(NewWeapon);
	OwnerEvent('ChangedWeapon');
	Instigator.PlayWeaponSwitch(OldWeapon, NewWeapon);
	if (NewWeapon != None)
	{
		Instigator.Weapon.Instigator = Instigator;
		if (WorldInfo.Game != None)
		{
			Instigator.MakeNoise(0.1, 'ChangedWeapon');
		}
		Instigator.Weapon.Activate();
	}
	if (Instigator.Controller != None)
	{
		Instigator.Controller.NotifyChangedWeapon(OldWeapon, Instigator.Weapon);
	}
}

defaultproperties
{
	bHidden=True
	bOnlyRelevantToOwner=True
	bReplicateInstigator=True
	bReplicateMovement=False
	bOnlyDirtyReplication=True
	RemoteRole=ROLE_SimulatedProxy
	TickGroup=TG_DuringAsyncWork
	NetPriority=1.4
}
