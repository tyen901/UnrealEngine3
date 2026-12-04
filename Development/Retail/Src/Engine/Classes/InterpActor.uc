class InterpActor extends DynamicSMActor
	native
	placeable
	hidecategories(Navigation);

struct CheckpointRecord
{
	var Vector Location;
	var Rotator Rotation;
	var bool bIsShutdown;
};

var NavigationPoint MyMarker;
var bool bMonitorMover;
var bool bMonitorZVelocity;
var() bool bDestroyProjectilesOnEncroach;
var() bool bContinueOnEncroachPhysicsObject;
var() bool bStopOnEncroach;
var() bool bIsStickyWhenAimedAt;
var(Interaction) const bool LOIUse2DDistance;
var float MaxZVelocity;
var float StayOpenTime;
var() SoundCue OpenSound;
var() SoundCue OpeningAmbientSound;
var() SoundCue OpenedSound;
var() SoundCue CloseSound;
var() SoundCue ClosingAmbientSound;
var() SoundCue ClosedSound;
var export editinline AudioComponent AmbientSoundComponent;
var(Interaction) const float LOILookAtDelay;
var(Interaction) const float LOIProximityDelay;
var(Interaction) const float LOIMinDuration;
var(Interaction) const float LOIDistance;
var(Interaction) const array<name> LOIGroups;
var TdLOIAddOnObject TdLOIAddOn;

cpptext
{
	virtual UBOOL ShouldTrace(UPrimitiveComponent* Primitive, AActor* SourceActor, DWORD TraceFlags);
	virtual void TickSpecial(FLOAT DeltaSeconds);
#if WITH_EDITOR
	virtual void CheckForErrors();
#endif
}

simulated event PostBeginPlay()
{
	if (bLOIObject && WorldInfo.IsLOIEnabled())
	{
		InitLOI();
	}
	Super.PostBeginPlay();
	if ((OpeningAmbientSound != None) || (ClosingAmbientSound != None))
	{
		AmbientSoundComponent = new(self) class'AudioComponent';
		AttachComponent(AmbientSoundComponent);
	}
}

event bool EncroachingOn(Actor Other)
{
	local int I;
	local SeqEvent_Mover MoverEvent;
	local Pawn P;
	local Vector Height;
	local Vector HitLocation;
	local Vector HitNormal;
	local bool bLandingPawn;

	if (bContinueOnEncroachPhysicsObject && (Other.Physics == PHYS_RigidBody))
	{
		return false;
	}
	if (Other.bDestroyedByInterpActor)
	{
		Other.Destroy();
		return false;
	}
	if ((Other.Base == self) || ((Normal(Velocity) dot Normal((Other.Location - Location))) >= 0.0))
	{
		P = Pawn(Other);
		if (P != None)
		{
			if ((P.Physics == PHYS_Falling) && (Velocity.Z > 0.0))
			{
				Height = (P.GetCollisionHeight() * vect(0.0, 0.0, 1.0));
				if (TraceComponent(HitLocation, HitNormal, StaticMeshComponent, (P.Location - Height), (P.Location + Height), P.GetCollisionExtent()))
				{
					if (P.Location.Z < Location.Z)
					{
						P.SetLocation((HitLocation + Height));
					}
					bLandingPawn = true;
				}
			}
			else if ((((P.Base != self) && (P.Controller != None)) && (P.Controller.PendingMover != None)) && (P.Controller.PendingMover == self))
			{
				P.Controller.UnderLift(LiftCenter(MyMarker));
			}
		}
		else if (bDestroyProjectilesOnEncroach && Other.IsA('Projectile'))
		{
			Projectile(Other).Explode(Other.Location, (-Normal(Velocity)));
			return false;
		}
		if (!bLandingPawn)
		{
			I = 0;
			while (I < GeneratedEvents.Length)
			{
				MoverEvent = SeqEvent_Mover(GeneratedEvents[I]);
				if (MoverEvent != None)
				{
					MoverEvent.NotifyEncroachingOn(Other);
				}
				I++;
			}
			return bStopOnEncroach;
		}
	}
	return false;
}

event RanInto(Actor Other)
{
	local int I;
	local SeqEvent_Mover MoverEvent;

	if (bDestroyProjectilesOnEncroach && Other.IsA('Projectile'))
	{
		Projectile(Other).Explode(Other.Location, (-Normal(Velocity)));
	}
	else if (Other.bDestroyedByInterpActor)
	{
		Other.Destroy();
	}
	else
	{
		I = 0;
		while (I < GeneratedEvents.Length)
		{
			MoverEvent = SeqEvent_Mover(GeneratedEvents[I]);
			if (MoverEvent != None)
			{
				MoverEvent.NotifyEncroachingOn(Other);
			}
			I++;
		}
	}
}

event Attach(Actor Other)
{
	local int I;
	local SeqEvent_Mover MoverEvent;

	if (!IsTimerActive('FinishedOpen'))
	{
		I = 0;
		while (I < GeneratedEvents.Length)
		{
			MoverEvent = SeqEvent_Mover(GeneratedEvents[I]);
			if (MoverEvent != None)
			{
				MoverEvent.NotifyAttached(Other);
			}
			I++;
		}
	}
}

event Detach(Actor Other)
{
	local int I;
	local SeqEvent_Mover MoverEvent;

	I = 0;
	while (I < GeneratedEvents.Length)
	{
		MoverEvent = SeqEvent_Mover(GeneratedEvents[I]);
		if (MoverEvent != None)
		{
			MoverEvent.NotifyDetached(Other);
		}
		I++;
	}
}

function Restart()
{
	local Actor A;

	foreach BasedActors(class'Actor', A)
	{
		Attach(A);
	}
}

function FinishedOpen()
{
	local int I;
	local SeqEvent_Mover MoverEvent;

	I = 0;
	while (I < GeneratedEvents.Length)
	{
		MoverEvent = SeqEvent_Mover(GeneratedEvents[I]);
		if (MoverEvent != None)
		{
			MoverEvent.NotifyFinishedOpen();
		}
		I++;
	}
}

simulated function PlayMovingSound(bool bClosing)
{
	local SoundCue SoundToPlay;
	local SoundCue AmbientToPlay;

	if (bClosing)
	{
		SoundToPlay = CloseSound;
		AmbientToPlay = OpeningAmbientSound;
	}
	else
	{
		SoundToPlay = OpenSound;
		AmbientToPlay = ClosingAmbientSound;
	}
	if (SoundToPlay != None)
	{
		PlaySound(SoundToPlay, true);
	}
	if (AmbientToPlay != None)
	{
		AmbientSoundComponent.Stop();
		AmbientSoundComponent.SoundCue = AmbientToPlay;
		AmbientSoundComponent.Play();
	}
}

simulated event InterpolationStarted(SeqAct_Interp InterpAction)
{
	ClearTimer('Restart');
	ClearTimer('FinishedOpen');
	PlayMovingSound(InterpAction.bReversePlayback);
}

simulated event InterpolationFinished(SeqAct_Interp InterpAction)
{
	local DoorMarker DoorNav;
	local Controller C;
	local SoundCue StoppedSound;

	if (AmbientSoundComponent != None)
	{
		AmbientSoundComponent.Stop();
	}
	StoppedSound = (InterpAction.bReversePlayback ? ClosedSound : OpenedSound);
	if (StoppedSound != None)
	{
		PlaySound(StoppedSound, true);
	}
	DoorNav = DoorMarker(MyMarker);
	if (InterpAction.bReversePlayback)
	{
		if (Attached.Length > 0)
		{
			SetTimer(StayOpenTime, false, 'Restart');
		}
		if (DoorNav != None)
		{
			DoorNav.MoverClosed();
		}
	}
	else
	{
		SetTimer(StayOpenTime, false, 'FinishedOpen');
		if (DoorNav != None)
		{
			DoorNav.MoverOpened();
		}
	}
	if (bMonitorMover)
	{
		foreach WorldInfo.AllControllers(class'Controller', C)
		{
			if (C.PendingMover == self)
			{
				C.MoverFinished();
			}
		}
	}
	if (InterpAction.bNoResetOnRewind && InterpAction.bRewindOnPlay)
	{
		ForceNetRelevant();
		bUpdateSimulatedPosition = true;
		bReplicateMovement = true;
	}
}

simulated event InterpolationChanged(SeqAct_Interp InterpAction)
{
	PlayMovingSound(InterpAction.bReversePlayback);
}

function CreateCheckpointRecord(out CheckpointRecord Record)
{
	Record.Location = Location;
	Record.Rotation = Rotation;
	Record.bIsShutdown = ((Physics == PHYS_Interpolating) && bHidden);
}

function ApplyCheckpointRecord(const out CheckpointRecord Record)
{
	if (Record.bIsShutdown)
	{
		ShutDown();
	}
	else
	{
		LatentActions.Length = 0;
		SetHidden(false);
		bStasis = false;
		SetCollision(true, true, bIgnoreEncroachers);
		SetLocation(Record.Location);
		SetRotation(Record.Rotation);
	}
}

function AssignPlayerToLOI(Actor Player)
{
	if (TdLOIAddOn == None)
	{
		TdLOIAddOn = new(self) class'TdLOIAddOnInterpActor';
	}
	TdLOIAddOn.InitLOI(Player);
}

event ActivateLOI()
{
	if (TdLOIAddOn == None)
	{
		InitLOI();
	}
	TdLOIAddOn.LookAtActivationAttempt();
}

function OnDeactivateLOI(SeqAct_DeactivateLOI Sender)
{
	if ((!bLOIObject) || (!WorldInfo.IsLOIEnabled()))
	{
		return;
	}
	if (TdLOIAddOn != None)
	{
		TdLOIAddOn.OnDeactivateLOI(Sender);
	}
}

function OnActivateLOI(SeqAct_ActivateLOI Sender)
{
	if ((!bLOIObject) || (!WorldInfo.IsLOIEnabled()))
	{
		return;
	}
	if (TdLOIAddOn == None)
	{
		InitLOI();
	}
	if (TdLOIAddOn != None)
	{
		TdLOIAddOn.OnActivateLOI(Sender);
	}
}

defaultproperties
{
	Begin Object Name=StaticMeshComponent0
		WireframeColor=(B=255,G=0,R=255,A=255)
		LightEnvironment=MyLightEnvironment
		RBCollideWithChannels=(Default=True)
	End Object

	bDestroyProjectilesOnEncroach=True
	bContinueOnEncroachPhysicsObject=True
	bStopOnEncroach=True
	LOILookAtDelay=-1
	LOIMinDuration=1.5
	LOIDistance=1500
	StaticMeshComponent=StaticMeshComponent0
	LightEnvironment=MyLightEnvironment
	bNoDelete=True
	bAlwaysRelevant=True
	bOnlyDirtyReplication=True
	bBlocksTeleport=True
	Components(0)=MyLightEnvironment
	Components(1)=StaticMeshComponent0
	Physics=PHYS_Interpolating
	RemoteRole=ROLE_None
	NetUpdateFrequency=1
	NetPriority=2.7
	CollisionComponent=StaticMeshComponent0
	SupportedEvents(0)=class'SeqEvent_Touch'
	SupportedEvents(1)=class'SeqEvent_Destroyed'
	SupportedEvents(2)=class'SeqEvent_TakeDamage'
	SupportedEvents(3)=class'SeqEvent_Mover'
	SupportedEvents(4)=class'SeqEvent_TakeDamage'
}
