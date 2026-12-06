class Teleporter extends NavigationPoint
	native
	placeable
	hidecategories(Navigation, Lighting, LightColor, Force);

var() string URL;
var() name ProductRequired;
var() bool bChangesVelocity;
var() bool bChangesYaw;
var() bool bReversesX;
var() bool bReversesY;
var() bool bReversesZ;
var() bool bEnabled;
var() bool bCanTeleportVehicles;
var() Vector TargetVelocity;
var float LastFired;

replication
{
	if(int(Role) == int(ROLE_Authority))
		URL, bEnabled;

	if(bNetInitial && int(Role) == int(ROLE_Authority))
		TargetVelocity, bChangesVelocity,
		bChangesYaw, bReversesX,
		bReversesY, bReversesZ;
}

native function bool CanTeleport(Actor A);

event PostBeginPlay()
{
	if(URL ~= "")
	{
		SetCollision(false, false);
	}
	super(Actor).PostBeginPlay();
}

simulated event bool Accept(Actor Incoming, Actor Source)
{
	local Rotator NewRot, oldRot;
	local float mag;
	local Vector oldDir;
	local Controller C;

	if(Incoming == none)
	{
		return false;
	}
	Disable('Touch');
	NewRot = Incoming.Rotation;
	if(bChangesYaw)
	{
		oldRot = Incoming.Rotation;
		NewRot.Yaw = Rotation.Yaw;
		if(Source != none)
		{
			NewRot.Yaw += ((32768 + Incoming.Rotation.Yaw) - Source.Rotation.Yaw);
		}
	}
	if(Pawn(Incoming) != none)
	{
		if(int(Role) == int(ROLE_Authority))
		{
			foreach WorldInfo.AllControllers(Class'Engine.Controller', C)
			{
				if(C.Enemy == Incoming)
				{
					C.EnemyJustTeleported();
				}
			}
		}
		if(Pawn(Incoming).SetLocation(Location)!)
		{
			return false;
		}
		if((int(Role) == int(ROLE_Authority)) || (WorldInfo.TimeSeconds - LastFired) > 0.5000000)
		{
			NewRot.Roll = 0;
			Pawn(Incoming).SetRotation(NewRot);
			Pawn(Incoming).SetViewRotation(NewRot);
			Pawn(Incoming).ClientSetRotation(NewRot);
			LastFired = WorldInfo.TimeSeconds;
		}
		if(Pawn(Incoming).Controller != none)
		{
			Pawn(Incoming).Controller.MoveTimer = -1.0000000;
			Pawn(Incoming).SetAnchor(self);
			Pawn(Incoming).SetMoveTarget(self);
		}
		Incoming.PlayTeleportEffect(false, true);
	}
	else
	{
		if(Incoming.SetLocation(Location)!)
		{
			Enable('Touch');
			return false;
		}
		if(bChangesYaw)
		{
			Incoming.SetRotation(NewRot);
		}
	}
	Enable('Touch');
	if(bChangesVelocity)
	{
		Incoming.Velocity = TargetVelocity;
	}
	else
	{
		if(bChangesYaw)
		{
			if(int(Incoming.Physics) == int(1))
			{
				oldRot.Pitch = 0;
			}
			oldDir = Vector(oldRot);
			mag = Incoming.Velocity Dot oldDir;
			Incoming.Velocity = (Incoming.Velocity - (mag * oldDir)) + (mag * Vector(Incoming.Rotation));
		}
		if(bReversesX)
		{
			Incoming.Velocity.X *= -1.0000000;
		}
		if(bReversesY)
		{
			Incoming.Velocity.Y *= -1.0000000;
		}
		if(bReversesZ)
		{
			Incoming.Velocity.Z *= -1.0000000;
		}
	}
	Incoming.PostTeleport(self);
	return true;
}

event Touch(Actor Other, PrimitiveComponent OtherComp, Vector HitLocation, Vector HitNormal)
{
	if(bEnabled! || Other == none)
	{
		return;
	}
	if((CanTeleport(Other)) && Other.PreTeleport(self)!)
	{
		PendingTouch = Other.PendingTouch;
		Other.PendingTouch = self;
	}
}

simulated event PostTouch(Actor Other)
{
	local Teleporter D, Dest[16];
	local int I;

	if((InStr(URL, "/") >= 0) || InStr(URL, "#") >= 0)
	{
		if(((int(Role) == int(ROLE_Authority)) && Pawn(Other) != none) && Pawn(Other).IsHumanControlled())
		{
			WorldInfo.Game.SendPlayer(PlayerController(Pawn(Other).Controller), URL);
		}
	}
	else
	{
		foreach AllActors(Class'Engine.Teleporter', D)
		{
			if((string(D.Tag) ~= URL) && D != self)
			{
				Dest[I] = D;
				I++;
				if(I > 16)
				{
					break;
				}
			}
		}
		I = Rand(I);
		if(Dest[I] != none)
		{
			if(Other.IsA('Pawn'))
			{
				Other.PlayTeleportEffect(true, true);
			}
			Dest[I].Accept(Other, self);
		}
	}
}

event Actor SpecialHandling(Pawn Other)
{
	if(((bEnabled && Other.Controller.RouteCache.Length > 1) && Teleporter(Other.Controller.RouteCache[1]) != none) && string(Other.Controller.RouteCache[1].Tag) ~= URL)
	{
		if(IsOverlapping(Other))
		{
			PostTouch(Other);
		}
		return self;
	}
	return none;
}

defaultproperties
{
	bChangesYaw=true
	bEnabled=true
	begin object name="CollisionCylinder"
		CollisionHeight=80.0000000
		CollisionRadius=40.0000000
		CollideActors=true
	end object
	CylinderComponent=CollisionCylinder
	begin object name="Sprite"
		Sprite=Texture2D'EngineResources.S_Teleport'
	end object
	GoodSprite=Sprite
	begin object name="Sprite2"
	end object
	BadSprite=Sprite2
	bCollideActors=true
	Components(0)=Sprite
	Components(1)=Sprite2
	begin object name="Arrow"
	end object
	Components(2)=Arrow
	Components(3)=CollisionCylinder
	begin object name="PathRenderer"
	end object
	Components(4)=PathRenderer
	RemoteRole=ROLE_SimulatedProxy
	CollisionComponent=CollisionCylinder
}
